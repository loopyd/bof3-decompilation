"""Read current source membership and profiles or check complete native consumers."""

from __future__ import annotations

from harness.common.paths import COMPILER_FLAGS_RELATIVE, target_manifest_relative

from pathlib import Path
import sqlite3

from harness.build.compiler import (
    build_compiler_arguments,
    resolve_compiler_settings,
    parse_compiler_configuration,
)
from harness.common.files import read_file
from harness.familiars.consumers import SourceScan
from harness.domain.ids import normalize_target_id, parse_function_id
from harness.domain.inspection import InspectionScope
from harness.domain.layout import parse_splat_layout
from harness.domain.manifests import load_target_manifests
from harness.domain.registry import resolve_function
from .families import InvocationFamilies
from .opportunities import relationship_rows


def _target(root: Path, target: str) -> str:
    target = normalize_target_id(target).value
    if target not in load_target_manifests(root):
        raise ValueError(f"unknown target: {target}")
    return target


def _profiles(root: Path, records: list[dict]) -> tuple[dict, list[dict]]:
    profiles, findings = {}, []
    try:
        configuration = read_file(root, COMPILER_FLAGS_RELATIVE, missing_ok=True)
        text = configuration.decode("utf-8") if configuration is not None else ""
        flags, compilers = parse_compiler_configuration(text, max_bytes=None)
    except (OSError, UnicodeError, ValueError) as error:
        return {}, [
            {"status": "unavailable", "code": "configuration", "message": str(error)}
        ]
    for source in sorted({row["source"] for row in records}):
        try:
            settings = resolve_compiler_settings(
                source, (root / source).read_text(encoding="utf-8"), flags, compilers
            )
            profiles[source] = {
                "compiler_id": settings.compiler_id or "gcc-2.7.2-psx",
                "arguments": build_compiler_arguments(root, settings.flags),
            }
        except (OSError, UnicodeError, ValueError) as error:
            findings.append(
                {
                    "status": "failed",
                    "code": "profile",
                    "source": source,
                    "message": str(error),
                }
            )
    return profiles, findings


def list_report(root: Path, target: str, *, limit: int | None = None) -> dict:
    root = root.resolve()
    target = _target(root, target)
    if limit is not None and limit < 1:
        raise ValueError("listing requires a positive limit")
    from harness.decomp import metadata

    result = metadata.report(root, target, check=False, measurement_limit=limit)
    result["operation"] = "combiner"
    profiles, findings = _profiles(root, result["records"])
    families = InvocationFamilies(root, target)
    try:
        facts = relationship_rows(root, target)
        manifest = load_target_manifests(root)[target]
        layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
        boundaries = {row.virtual_start: row for row in layout.boundaries}
        for row in result["records"]:
            row["kind"] = "source_member"
            row["profile"] = profiles.get(row["source"])
            address = int(row["address"], 16) if row["address"] else None
            row["relationships"] = facts.get(address)
            boundary = boundaries.get(address)
            row["reviewed_size"] = boundary.virtual_size if boundary else None
            families.add(row, boundary)
            if address is not None and address not in facts:
                findings.append(
                    {
                        "status": "unavailable",
                        "code": "index_member",
                        "source": row["source"],
                        "message": "authored function is absent from the current index",
                    }
                )
    except (OSError, UnicodeError, RuntimeError, ValueError, sqlite3.Error) as error:
        findings.append(
            {"status": "unavailable", "code": "relationships", "message": str(error)}
        )
    groups = families.rows()
    result["family_total"] = len(groups)
    result["invocation_families"] = groups[:limit]
    result["families_truncated"] = len(groups[:limit]) != len(groups)
    result["records"] = (
        result["records"] if limit is None else result["records"][:limit]
    )
    result["truncated"] = limit is not None and result["total"] > limit
    result["findings"].extend(findings)
    result["incomplete"] = any(
        row["status"] == "unavailable" for row in result["findings"]
    )
    result["passed"] = not result["findings"]
    return result


def packet_report(
    root: Path,
    target: str,
    selectors: tuple[str, ...],
    *,
    definition: str | None = None,
    verify: bool = False,
) -> dict:
    root = root.resolve()
    target = _target(root, target)
    anchors = InspectionScope(target=target).select(selectors)
    if not anchors:
        raise ValueError("packet requires at least one anchor selector")
    listing = list_report(root, target)
    if (
        not listing["passed"]
        or listing["incomplete"]
        or listing["truncated"]
        or listing["families_truncated"]
    ):
        raise ValueError(f"incomplete combiner listing: {listing['findings'][:1]}")
    matches = [
        family
        for family in listing["invocation_families"]
        if (definition is None or family["definition_id"] == definition)
        and anchors <= {parse_function_id(row["selector"]) for row in family["members"]}
    ]
    if len(matches) != 1:
        raise ValueError(
            "anchors must resolve to exactly one compatible invocation family"
        )
    family = matches[0]
    members = [
        {
            key: row[key]
            for key in ("selector", "source", "claim", "reviewed_size", "profile")
        }
        for row in listing["records"]
        if row["source"] in family["source_members"]
    ]
    if not members or any(not row["selector"] for row in members):
        raise ValueError("missing authored source member selector")
    indexed = {
        (source, parse_function_id(selector))
        for source, identities in family["source_members"].items()
        for selector in identities
    }
    authored = {(row["source"], parse_function_id(row["selector"])) for row in members}
    if indexed != authored or len(authored) != len(members):
        raise ValueError("indexed and authored source membership disagree")
    profiles = []
    lines = {row["selector"]: row["line"] for row in family["members"]}
    selectors = []
    compact = []
    for row in members:
        if not row["profile"] or not row["reviewed_size"] or not row["claim"]:
            raise ValueError("incomplete source member evidence")
        if row["profile"] not in profiles:
            profiles.append(row["profile"])
        selectors.append(str(parse_function_id(row["selector"])))
        compact.append(
            [
                family["sources"].index(row["source"]),
                profiles.index(row["profile"]),
                row["reviewed_size"],
                row["claim"]["status"],
                lines.get(row["selector"]),
            ]
        )
    if verify:
        from harness.context.base import render_context

        checked = check_report(root, target, tuple(selectors))
        measured = {
            str(parse_function_id(row["selector"])): row.get("measurement") or {}
            for row in checked["records"]
            if row.get("selector")
        }
        exact = {
            ref
            for ref, row in measured.items()
            if row.get("state") == "live"
            and row.get("status") == "exact"
            and row.get("original_size")
            and row["original_size"] == row.get("current_size")
        }
        complete = (
            checked["passed"]
            and not checked["incomplete"]
            and not checked["truncated"]
            and set(selectors) <= exact
            and len(exact) == len(checked["records"])
        )
        return dict(
            operation="combiner",
            action="packet",
            target=target,
            definition=family["definition_id"],
            prefill=render_context(root, "bof3-cleaner"),
            family_size=len(lines),
            source_members=len(selectors),
            source_count=len(family["sources"]),
            already_grouped=family["already_grouped"],
            profile_count=len(profiles),
            selectors=selectors,
            native_exact=len(exact),
            checked=len(checked["records"]),
            findings=checked["findings"][:3],
            passed=complete,
        )
    return {
        "operation": "combiner",
        "action": "packet",
        "scope": {"target": target, "selectors": sorted(map(str, anchors))},
        "definition": family["definition_id"],
        "already_grouped": family["already_grouped"],
        "family_size": len(lines),
        "profiles": profiles,
        "columns": [
            "source_index",
            "profile_index",
            "reviewed_size",
            "status",
            "invocation_line_or_null",
        ],
        "order": "validation_request.args.selectors; zero-based source and profile indexes",
        "source_members": compact,
        "paths": {
            "sources": family["sources"],
            "manifest": target_manifest_relative(target),
            "splat": load_target_manifests(root)[target].splat,
            "compiler_flags": COMPILER_FLAGS_RELATIVE,
        },
        "validation_request": {
            "action": "combiner",
            "args": {
                "command": "check",
                "target": target,
                "selectors": selectors,
            },
        },
        "findings": [],
        "incomplete": False,
        "passed": True,
    }


def check_report(root: Path, target: str, selectors: tuple[str, ...] = ()) -> dict:
    root = root.resolve()
    target = _target(root, target)
    selected = InspectionScope(target=target).select(selectors)
    from harness.decomp import metadata

    scope = metadata.report(
        root, target, check=False, selectors=selectors, measurement_limit=0
    )
    consumers = set(selectors)
    findings = []
    if selected:
        try:
            names = set()
            manifests = load_target_manifests(root)
            for row in scope["records"]:
                if row["selector"]:
                    resolved = resolve_function(
                        root, row["selector"], manifests=manifests
                    )
                    if resolved.compiled_symbol is None:
                        raise ValueError(
                            f"unresolved compiled symbol: {row['selector']}"
                        )
                    names.add(resolved.compiled_symbol)
            discovered, coverage = SourceScan(root, manifests=manifests).consumers(
                target, names
            )
            consumers.update(discovered)
            findings.extend(coverage)
        except (OSError, UnicodeError, RuntimeError, ValueError) as error:
            findings.append(
                {"status": "unavailable", "code": "consumers", "message": str(error)}
            )
    # Native evidence is requested per selector: without one there is no bounded
    # member set to verify, and the alternative - comparing every record in the
    # target, one build each - cost minutes for a purely mechanical answer.
    result = (
        metadata.report(root, target, check=True, selectors=tuple(sorted(consumers)))
        if selected
        else {
            "operation": "metadata",
            "action": "check",
            "scope": {"target": target, "selectors": [], "whole_target": True},
            "consumers": [],
            "total": 0,
            "truncated": False,
            "records": [],
            "findings": [],
            "incomplete": False,
            "passed": True,
            "live": 'not measured here; pass the members as selectors or use `bof3_harness({"action":"lift gate","args":{"selectors":["TARGET@ADDRESS"]}})`',
        }
    )
    result["operation"] = "combiner"
    profiles, profile_findings = _profiles(root, result["records"])
    result["profiles"] = profiles
    result["findings"].extend([*findings, *profile_findings])
    result["scope"]["selectors"] = sorted(str(value) for value in selected)
    result["scope"]["whole_target"] = not bool(selected)
    result["incomplete"] = any(
        row["status"] == "unavailable" for row in result["findings"]
    )
    result["passed"] = not result["findings"]
    return result
