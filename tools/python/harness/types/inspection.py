"""Read-only declaration, use, storage and representation checks."""

from __future__ import annotations

import sqlite3
from collections import defaultdict
from contextlib import closing
from pathlib import Path

from harness.analysis.index import connect
from harness.analysis.refresh import connect_fresh
from harness.domain.coordination import coordinated_target
from harness.common.lexicon import c_identifiers
from harness.domain.ids import normalize_target_id, parse_function_id
from harness.domain.inspection import InspectionScope, ListingScope
from harness.domain.manifests import load_target_manifests
from .queries import types_payload, type_usages_payload, type_candidates_payload

KINDS = ("declarations", "uses", "storage", "all")


def _target(root: Path, target: str) -> str:
    target = normalize_target_id(target).value
    if target not in load_target_manifests(root):
        raise ValueError(f"unknown target: {target}")
    return target


class DeclarationGraph:
    """Target-local closure over aliases, named references and their consumers."""

    def __init__(self, declarations: list[dict]) -> None:
        self.rows = declarations
        self.by_id = {row["id"]: row for row in declarations}
        self.by_name = defaultdict(set)
        self.by_representation = defaultdict(set)
        self.references = {}
        self.consumers = defaultdict(set)
        for row in declarations:
            key = row["id"]
            self.by_name[row["name"]].add(key)
            self.by_representation[row["representation_id"]].add(key)
            self.references[key] = c_identifiers(row["canonical"])
            for name in self.references[key]:
                self.consumers[name].add(key)

    def closure(self, names: set[str]) -> list[dict]:
        pending = {
            row["id"]
            for row in self.rows
            if row["diagnostic"]
            or row["name"] in names
            or f"{row['kind']} {row['name']}" in names
        }
        visited = set()
        while pending:
            key = pending.pop()
            visited.add(key)
            row = self.by_id[key]
            adjacent = (
                self.by_representation[row["representation_id"]]
                | self.consumers[row["name"]]
            )
            for name in self.references[key]:
                adjacent.update(self.by_name.get(name, ()))
            pending.update(adjacent - visited)
        return [row for row in self.rows if row["id"] in visited]


class TypeInspection:
    """Read only the requested projections from one validated repository."""

    def __init__(self, connection, target: str) -> None:
        self.connection = connection
        self.target = target

    def declarations(self) -> list[dict]:
        return types_payload(
            self.connection, target=self.target, pattern=None, untyped=False, limit=0
        )

    def uses(self) -> list[dict]:
        return type_usages_payload(
            self.connection, target=self.target, pattern=None, limit=0
        )

    def storage(self) -> list[dict]:
        return type_candidates_payload(
            self.connection, target=self.target, status=None, limit=0
        )

    def affected(self, selected, consumers: set[str]) -> tuple[list[dict], set[str]]:
        declarations = self.declarations()
        if selected:
            uses = self.uses()
            names = {
                row["type_name"]
                for row in uses
                if row["function_id"]
                and parse_function_id(row["function_id"]) in selected
            }
            declarations = DeclarationGraph(declarations).closure(names)
            names.update(row["name"] for row in declarations)
            names.update(f"{row['kind']} {row['name']}" for row in declarations)
            consumers.update(
                row["function_id"]
                for row in uses
                if row["function_id"] and row["type_name"] in names
            )
        foreign = self.connection.foreign_declaration_targets(self.target, declarations)
        return declarations, foreign


@coordinated_target
def list_report(
    root: Path, target: str, *, kind: str = "declarations", limit: int | None = None
) -> dict:
    root = root.resolve()
    target = normalize_target_id(target).value
    if kind not in KINDS or limit is not None and limit < 1:
        raise ValueError("listing requires a supported kind and a positive limit")
    scope = ListingScope(operation="types", target=target, kind=kind, limit=limit)
    rows, findings = [], []
    try:
        with closing(connect_fresh(root, opener=connect)) as connection:
            if not connection.known_target(target):
                raise ValueError(f"unknown target: {target}")
            inspection = TypeInspection(connection, target)
            declarations = (
                inspection.declarations() if kind in {"declarations", "all"} else []
            )
            uses = inspection.uses() if kind in {"uses", "all"} else []
            storage = inspection.storage() if kind in {"storage", "all"} else []
        if kind in {"declarations", "all"}:
            rows.extend({"record_kind": "declaration", **row} for row in declarations)
        if kind in {"uses", "all"}:
            rows.extend({"record_kind": "use", **row} for row in uses)
        if kind in {"storage", "all"}:
            rows.extend(
                {
                    "record_kind": "storage_lead",
                    **{
                        key: value
                        for key, value in row.items()
                        if key
                        not in {"status", "representation_status", "semantic_status"}
                    },
                }
                for row in storage
            )
    except (OSError, RuntimeError, ValueError, sqlite3.Error) as error:
        findings.append({"status": "unavailable", "message": str(error)})
    rows.sort(
        key=lambda row: (
            row["record_kind"],
            row.get("source_path", ""),
            row.get("name", row.get("subject", row.get("id", ""))),
        )
    )
    return scope.report(rows, findings)


@coordinated_target
def check_report(root: Path, target: str, selectors: tuple[str, ...] = ()) -> dict:
    root = root.resolve()
    target = _target(root, target)
    selected = InspectionScope(target=target).select(selectors)
    findings, declarations = [], []
    consumers = {str(value) for value in selected}
    try:
        with closing(connect_fresh(root, opener=connect)) as connection:
            declarations, foreign = TypeInspection(connection, target).affected(
                selected, consumers
            )
        for row in declarations:
            if row["diagnostic"]:
                findings.append(
                    {
                        "status": "unavailable",
                        "code": "declaration",
                        "source": row["source_path"],
                        "message": row["diagnostic"],
                    }
                )
            if (
                row["complete"]
                and row["kind"] in {"struct", "union"}
                and row["byte_size"] is None
            ):
                findings.append(
                    {
                        "status": "unavailable",
                        "code": "layout",
                        "source": row["source_path"],
                        "message": f"unknown layout for {row['name']}",
                    }
                )
            findings.extend(
                {
                    "status": "failed",
                    "code": "representation_conflict",
                    "source": conflict["source_path"],
                    "message": f"{row['name']}: {conflict['conflict_kind']}: {conflict['left_value']} != {conflict['right_value']}",
                }
                for conflict in row["conflicts"]
            )
        if foreign:
            findings.append(
                {
                    "status": "unavailable",
                    "code": "shared_consumers",
                    "targets": sorted(foreign),
                    "message": f"shared declaration consumers require explicit checks of {len(foreign)} other targets",
                }
            )
    except (OSError, RuntimeError, ValueError, sqlite3.Error) as error:
        findings.append(
            {"status": "unavailable", "code": "type_inputs", "message": str(error)}
        )
    from harness.decomp import metadata

    result = metadata.report(
        root, target, check=True, selectors=tuple(sorted(consumers)) if selected else ()
    )
    try:
        with closing(connect(root)):
            pass
    except (OSError, RuntimeError, ValueError, sqlite3.Error) as error:
        findings.append(
            {"status": "unavailable", "code": "freshness", "message": str(error)}
        )
    result["operation"] = "types"
    result["scope"]["selectors"] = sorted(str(value) for value in selected)
    result["scope"]["whole_target"] = not bool(selected)
    result["declarations"] = declarations
    result["findings"].extend(findings)
    result["incomplete"] = any(
        row["status"] == "unavailable" for row in result["findings"]
    )
    result["passed"] = not result["findings"]
    return result
