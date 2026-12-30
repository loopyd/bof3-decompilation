"""Repository owning reverse-index SQLite storage and queries."""

from __future__ import annotations

import os
import sqlite3
import tempfile
from pathlib import Path
from typing import Any, Iterable, Mapping, Sequence

from sqlalchemy import and_, bindparam, delete, func, select, update
from sqlalchemy.dialects.sqlite import insert as sqlite_insert

from harness.repository.core import SqliteRepository
from harness.repository.macro_store import MacroRepositoryMixin
from harness.repository.type_store import TypeRepositoryMixin
from harness.repository.models import (
    Call,
    CrossTargetCall,
    DataReference,
    DuplicateGroup,
    DuplicateMember,
    Function,
    FunctionCandidate,
    RelocationFingerprint,
    MetadataRow,
    SelectedMapFingerprint,
    SourceFingerprint,
    Symbol,
    Target,
    TypeInputFingerprint,
    UnconfirmedCandidate,
    UnresolvedCall,
    Xref,
)
from harness.repository.schema import create_schema
from harness.repository.sqlite_reader import open_reader
from harness.repository.paths import REVERSE_INDEX_RELATIVE, reverse_index_path


def create_temporary_index(
    output: Path, *, root: Path
) -> tuple["ReverseIndexRepository", Path]:
    """Create an unpublished temporary reverse-index database for atomic builds."""
    output.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary = tempfile.mkstemp(
        dir=output.parent, prefix=".reverse.", suffix=".sqlite"
    )
    os.close(descriptor)
    temporary_path = Path(temporary)
    try:
        repository = ReverseIndexRepository.create(temporary_path, root=root)
    except BaseException:
        temporary_path.unlink(missing_ok=True)
        raise
    return repository, temporary_path


class ReverseIndexRepository(
    TypeRepositoryMixin, MacroRepositoryMixin, SqliteRepository
):
    """SQLAlchemy repository for out/index/reverse.sqlite."""

    macro_layout = None

    # Lifecycle ---------------------------------------------------------

    @classmethod
    def create(
        cls, path: Path, *, root: Path | None = None
    ) -> "ReverseIndexRepository":
        if not isinstance(path, Path):
            raise TypeError("reverse index path must be a pathlib.Path")
        if path.exists() and path.is_dir():
            raise ValueError("reverse index path must not be a directory")
        path.parent.mkdir(parents=True, exist_ok=True)
        connection = sqlite3.connect(path)
        try:
            create_schema(connection, atomic=True)
            return cls(connection, root=root, owned=True)
        except BaseException:
            connection.close()
            raise

    def set_metadata(self, key: str, value: str) -> None:
        self.write_model(MetadataRow, {"key": key, "value": value})

    def metadata_value(self, key: str) -> str | None:
        records = self.records(MetadataRow, MetadataRow.key == key)
        return None if not records else records[0].value

    # Targets and inputs -------------------------------------------------

    def target_ids(self) -> list[str]:
        return [record.id for record in self.records(Target)]

    def target_locators(self) -> list[dict[str, Any]]:
        fields = {
            "id",
            "binary",
            "binary_sha256",
            "snapshot",
            "snapshot_sha256",
        }
        return [record.model_dump(include=fields) for record in self.records(Target)]

    def insert_target(
        self,
        *,
        target: str,
        binary: str,
        binary_sha256: str,
        load_address: int,
        engine: str,
        engine_version: str,
        snapshot: str,
        snapshot_sha256: str,
    ) -> None:
        self.write_model(
            Target,
            {
                "id": target,
                "binary": binary,
                "binary_sha256": binary_sha256,
                "load_address": load_address,
                "engine": engine,
                "engine_version": engine_version,
                "snapshot": snapshot,
                "snapshot_sha256": snapshot_sha256,
            },
        )

    def insert_type_input_fingerprint(
        self, target: str, source_path: str, sha256: str, input_kind: str
    ) -> None:
        self.write_model(
            TypeInputFingerprint,
            {
                "target_id": target,
                "source_path": source_path,
                "sha256": sha256,
                "input_kind": input_kind,
            },
        )

    def insert_selected_map_fingerprints(self, rows: Iterable[tuple]) -> None:
        values = [
            {"target_id": target, "source_path": path, "sha256": digest}
            for target, path, digest in rows
        ]
        if values:
            self.write_models(SelectedMapFingerprint, values)

    def insert_source_fingerprints(self, rows: Iterable[tuple]) -> None:
        values = [
            {"target_id": target, "source_path": path, "sha256": digest}
            for target, path, digest in rows
        ]
        if values:
            self.write_models(SourceFingerprint, values)

    # Functions, calls, references --------------------------------------

    def insert_function_candidate(
        self,
        target: str,
        address: int,
        end: int | None,
        name: str | None,
        provenance: str,
        confidence: str,
        payload_contained: int,
    ) -> None:
        self.insert_function_candidates(
            [
                {
                    "target_id": target,
                    "address": address,
                    "end": end,
                    "name": name,
                    "provenance": provenance,
                    "confidence": confidence,
                    "payload_contained": payload_contained,
                }
            ]
        )

    def insert_function_candidates(self, rows: Iterable[Mapping[str, Any]]) -> None:
        materialized = list(rows)
        if not materialized:
            return
        validated = self.validated_many(FunctionCandidate, materialized)
        statement = sqlite_insert(FunctionCandidate).on_conflict_do_nothing()
        self.write(statement, [row.model_dump() for row in validated])

    def insert_function(self, values: Mapping[str, Any]) -> None:
        self.insert_functions([values])

    def insert_functions(self, rows: Iterable[Mapping[str, Any]]) -> None:
        self.write_models(Function, rows)

    def insert_relocations(self, rows):
        if rows:
            self.execute_many(sqlite_insert(RelocationFingerprint.__table__), rows)

    def insert_symbol(self, target: str, address: int, name: str, kind: str) -> None:
        self.insert_symbols([(target, address, name, kind)])

    def insert_symbols(self, rows: Iterable[tuple[str, int, str, str]]) -> None:
        values = [
            {"target_id": target, "address": address, "name": name, "kind": kind}
            for target, address, name, kind in rows
        ]
        if values:
            self.write_models(Symbol, values)

    def insert_data_reference(
        self,
        target: str,
        function_id: str | None,
        source: int,
        address: int,
        symbol: str | None,
        access_kind: str,
        opcode: str,
    ) -> None:
        self.insert_data_references(
            [
                (
                    target,
                    function_id,
                    source,
                    address,
                    symbol,
                    access_kind,
                    opcode,
                )
            ]
        )

    def insert_data_references(self, rows: Iterable[tuple[Any, ...]]) -> None:
        values = [
            {
                "target_id": target,
                "function_id": function_id,
                "source": source,
                "address": address,
                "symbol": symbol,
                "access_kind": access_kind,
                "opcode": opcode,
            }
            for (
                target,
                function_id,
                source,
                address,
                symbol,
                access_kind,
                opcode,
            ) in rows
        ]
        if not values:
            return
        validated = self.validated_many(DataReference, values)
        statement = sqlite_insert(DataReference).on_conflict_do_nothing()
        self.write(statement, [row.model_dump() for row in validated])

    def insert_call(self, caller: str, callee: str, callsite: int) -> None:
        self.insert_calls([(caller, callee, callsite)])

    def insert_calls(self, rows: Iterable[tuple[str, str, int]]) -> None:
        self.write_models(
            Call,
            (
                {"caller": caller, "callee": callee, "callsite": callsite}
                for caller, callee, callsite in rows
            ),
        )

    def insert_unresolved_call(
        self, caller: str, target_address: int, callsite: int, kind: str
    ) -> None:
        self.insert_unresolved_calls([(caller, target_address, callsite, kind)])

    def insert_unresolved_calls(
        self, rows: Iterable[tuple[str, int, int, str]]
    ) -> None:
        self.write_models(
            UnresolvedCall,
            (
                {
                    "caller": caller,
                    "target_address": target_address,
                    "callsite": callsite,
                    "kind": kind,
                }
                for caller, target_address, callsite, kind in rows
            ),
        )

    def insert_cross_target_calls(
        self, rows: Iterable[tuple[str, str, int, str]]
    ) -> None:
        self.write_models(
            CrossTargetCall,
            (
                {
                    "caller": caller,
                    "callee": callee,
                    "callsite": callsite,
                    "basis": basis,
                }
                for caller, callee, callsite, basis in rows
            ),
        )

    def delete_resolved_unresolved_calls(
        self, rows: Iterable[tuple[str, int, int, str]]
    ) -> None:
        table = UnresolvedCall.__table__
        self.bulk(
            delete(table).where(
                and_(
                    table.c.caller == bindparam("b_caller"),
                    table.c.target_address == bindparam("b_target_address"),
                    table.c.callsite == bindparam("b_callsite"),
                    table.c.kind == bindparam("b_kind"),
                )
            ),
            [
                {
                    "b_caller": caller,
                    "b_target_address": target_address,
                    "b_callsite": callsite,
                    "b_kind": kind,
                }
                for caller, target_address, callsite, kind in rows
            ],
        )

    def apply_call_dispositions(
        self, rows: Iterable[tuple[str, int, int, str, str, str]]
    ) -> None:
        table = UnresolvedCall.__table__
        self.bulk(
            update(table)
            .where(
                and_(
                    table.c.caller == bindparam("b_caller"),
                    table.c.target_address == bindparam("b_target_address"),
                    table.c.callsite == bindparam("b_callsite"),
                    table.c.kind == bindparam("b_kind"),
                )
            )
            .values(
                disposition=bindparam("b_disposition"),
                reason=bindparam("b_reason"),
            ),
            [
                {
                    "b_caller": caller,
                    "b_target_address": target_address,
                    "b_callsite": callsite,
                    "b_kind": kind,
                    "b_disposition": disposition,
                    "b_reason": reason,
                }
                for caller, target_address, callsite, kind, disposition, reason in rows
            ],
        )

    def insert_xref_ignore(
        self, target: str, source: int, destination: int, kind: str
    ) -> None:
        self.insert_xrefs_ignore([(target, source, destination, kind)])

    def insert_xrefs_ignore(self, rows: Iterable[tuple[str, int, int, str]]) -> None:
        values = [
            {
                "target_id": target,
                "source": source,
                "destination": destination,
                "kind": kind,
            }
            for target, source, destination, kind in rows
        ]
        if not values:
            return
        validated = self.validated_many(Xref, values)
        statement = sqlite_insert(Xref).on_conflict_do_nothing()
        self.write(statement, [row.model_dump() for row in validated])

    # Shared lookups -----------------------------------------------------

    def known_target(self, target: str) -> bool:
        found = self.query(select(Target.id).where(Target.id == target))
        return bool(found)

    def symbol_at(self, target: str, address: int) -> tuple[str, str] | None:
        rows = self.query(
            select(Symbol.name, Symbol.kind).where(
                Symbol.target_id == target, Symbol.address == address
            )
        )
        if not rows:
            return None
        row = rows[0]
        return (row["name"], row["kind"])

    def header_global_subjects(self, target: str) -> set[str]:
        return {
            row["subject"]
            for row in self.rows(
                "SELECT subject FROM type_usages WHERE target_id = ? "
                "AND use_kind = 'global' AND provenance = 'header_claim'",
                (target,),
            )
        }

    def symbol_conflict(self, target: str, address: int, name: str) -> bool:
        found = self.rows(
            "SELECT 1 FROM function_candidates WHERE target_id = ? AND address = ? "
            "UNION ALL SELECT 1 FROM type_usages WHERE target_id = ? "
            "AND subject = ? AND use_kind = 'prototype' LIMIT 1",
            (target, address, target, name),
        )
        return bool(found)

    def data_reference_opcodes(self, target: str, address: int) -> list[str]:
        return [
            str(row["opcode"])
            for row in self.rows(
                "SELECT DISTINCT opcode FROM data_references "
                "WHERE target_id = ? AND address = ?",
                (target, address),
            )
        ]

    def unlabeled_addresses(self, function_id: str) -> list[int]:
        return [
            int(row["address"])
            for row in self.rows(
                "SELECT address FROM data_references "
                "WHERE function_id = ? AND symbol IS NULL ORDER BY address",
                (function_id,),
            )
        ]

    def hot_unlabeled_gaps(
        self, target: str, *, limit: int = 8
    ) -> list[tuple[int, int]]:
        return [
            (int(row["address"]), int(row["refs"]))
            for row in self.rows(
                "SELECT address, COUNT(*) AS refs FROM data_references "
                "WHERE target_id = ? AND symbol IS NULL "
                "GROUP BY address ORDER BY 2 DESC LIMIT ?",
                (target, limit),
            )
        ]

    # Graph and mission --------------------------------------------------

    def function_metrics_rows(self, target: str | None) -> list[dict[str, Any]]:
        clause = "WHERE f.target_id = ?" if target else ""
        params = (target,) if target else ()
        return self.rows(
            f"""
            WITH incoming AS (
                SELECT callee AS id, COUNT(*) AS callsites,
                       COUNT(DISTINCT caller) AS unique_callers
                FROM calls GROUP BY callee
            ), outgoing AS (
                SELECT caller AS id, COUNT(*) AS callsites,
                       COUNT(DISTINCT callee) AS unique_callees
                FROM calls GROUP BY caller
            ), unresolved AS (
                SELECT caller AS id, COUNT(*) AS calls
                FROM unresolved_calls GROUP BY caller
            ), duplicates AS (
                SELECT dm.function_id AS id, dg.members,
                       SUM(CASE WHEN f2.lifted = 0 THEN 1 ELSE 0 END) AS unlifted_members,
                       COUNT(DISTINCT f2.target_id) AS targets
                FROM duplicate_members dm
                JOIN duplicate_groups dg
                  ON dg.reviewed_sha256 = dm.reviewed_sha256
                 AND dg.reviewed_size = dm.reviewed_size
                JOIN duplicate_members dm2
                  ON dm2.reviewed_sha256 = dm.reviewed_sha256
                 AND dm2.reviewed_size = dm.reviewed_size
                JOIN functions f2 ON f2.id = dm2.function_id
                GROUP BY dm.function_id, dg.members
            )
            SELECT f.id, f.target_id AS target, printf('0x%08X', f.address) AS address,
                   f.size, f.instruction_count, f.basic_blocks, f.cfg_edges,
                   f.cyclomatic_complexity, f.loops, f.stack_frame,
                   f.local_count, f.argument_count,
                   f.trivial_kind,
                   COALESCE(i.callsites, 0) AS caller_callsites,
                   COALESCE(i.unique_callers, 0) AS unique_callers,
                   COALESCE(o.callsites, 0) AS callee_callsites,
                   COALESCE(o.unique_callees, 0) AS unique_callees,
                   COALESCE(u.calls, 0) AS unresolved_calls,
                   CAST(f.reviewed AS INTEGER) AS reviewed,
                   CAST(f.lifted AS INTEGER) AS lifted,
                   f.analyzer_sha256 AS exact_sha256,
                   COALESCE(d.members, 1) AS duplicate_members,
                   COALESCE(d.unlifted_members, CASE WHEN f.lifted = 0 THEN 1 ELSE 0 END)
                       AS unlifted_duplicate_members,
                   COALESCE(d.targets, 1) AS duplicate_targets
            FROM functions f
            LEFT JOIN incoming i ON i.id = f.id
            LEFT JOIN outgoing o ON o.id = f.id
            LEFT JOIN unresolved u ON u.id = f.id
            LEFT JOIN duplicates d ON d.id = f.id
            {clause}
            ORDER BY f.id
            """,
            params,
        )

    def call_graph_edges(self) -> list[tuple[str, str]]:
        return [
            (str(row["caller"]), str(row["callee"]))
            for row in self.rows(
                "SELECT caller, callee FROM calls ORDER BY caller, callee"
            )
        ]

    def callers_of(self, function_id: str) -> list[dict[str, Any]]:
        return self.rows(
            "SELECT caller, printf('0x%08X', callsite) AS callsite "
            "FROM calls WHERE callee = ? ORDER BY caller, callsite",
            (function_id,),
        )

    def callees_of(self, function_id: str) -> list[dict[str, Any]]:
        return self.rows(
            "SELECT callee, printf('0x%08X', callsite) AS callsite "
            "FROM calls WHERE caller = ? ORDER BY callsite",
            (function_id,),
        )

    def unresolved_calls_of(self, function_id: str) -> list[dict[str, Any]]:
        return self.rows(
            "SELECT printf('0x%08X', target_address) AS target_address, "
            "printf('0x%08X', callsite) AS callsite, kind "
            "FROM unresolved_calls WHERE caller = ? ORDER BY callsite",
            (function_id,),
        )

    def duplicate_member_function_ids(self, function_id: str) -> list[str]:
        return [
            str(row["function_id"])
            for row in self.rows(
                "SELECT member.function_id FROM duplicate_members selected "
                "JOIN duplicate_members member "
                "ON member.reviewed_sha256 = selected.reviewed_sha256 "
                "AND member.reviewed_size = selected.reviewed_size "
                "WHERE selected.function_id = ? ORDER BY member.function_id",
                (function_id,),
            )
        ]

    # rev-query payload rows --------------------------------------------

    def payload_data_references(
        self, target: str, address: int, sql_limit: int
    ) -> list[dict[str, Any]]:
        return self.rows(
            "SELECT printf('0x%08X', source) source, function_id, access_kind, opcode "
            "FROM data_references WHERE target_id = ? AND address = ? "
            "ORDER BY source LIMIT ?",
            (target, address, sql_limit),
        )

    def payload_xrefs(
        self, target: str, address: int, sql_limit: int
    ) -> list[dict[str, Any]]:
        call_rows = self.rows(
            """SELECT x.target_id,
                      printf('0x%08X', x.source) AS source,
                      printf('0x%08X', x.destination) AS destination,
                      x.kind,
                      f.id AS function_id,
                      NULL AS opcode
                 FROM xrefs x
                 LEFT JOIN functions f
                   ON f.target_id = x.target_id
                  AND x.source >= f.address
                  AND x.source < f.address + f.size
                WHERE x.target_id = ? AND x.destination = ?
                ORDER BY x.source LIMIT ?""",
            (target, address, sql_limit),
        )
        data_rows = self.rows(
            """SELECT target_id,
                      printf('0x%08X', source) AS source,
                      printf('0x%08X', address) AS destination,
                      access_kind AS kind,
                      function_id,
                      opcode
                 FROM data_references
                WHERE target_id = ? AND address = ?
                ORDER BY source LIMIT ?""",
            (target, address, sql_limit),
        )
        return call_rows + data_rows

    def payload_owner(self, target: str, address: int) -> list[dict[str, Any]]:
        return self.rows(
            """SELECT target_id,
                      printf('0x%08X', address) AS function_address,
                      CASE WHEN end IS NULL THEN NULL ELSE printf('0x%08X', end) END AS function_end,
                      name,
                      CASE WHEN end IS NULL THEN NULL ELSE end - address END AS size,
                      CASE WHEN address = ? THEN 'entry' ELSE 'contains' END AS match,
                      provenance,
                      confidence,
                      payload_contained
                 FROM function_candidates
                WHERE target_id = ?
                  AND ((end IS NOT NULL AND ? >= address AND ? < end)
                       OR (end IS NULL AND ? = address))
                ORDER BY CASE WHEN address = ? THEN 0 ELSE 1 END,
                         CASE provenance
                           WHEN 'reviewed_range' THEN 0
                           WHEN 'analyzer_range' THEN 1
                           ELSE 2
                         END,
                         address""",
            (address, target, address, address, address, address),
        )

    def payload_owners(
        self, target: str, address: int, sql_limit: int
    ) -> list[dict[str, Any]]:
        return self.rows(
            """SELECT target_id,
                      printf('0x%08X', address) AS function_address,
                      CASE WHEN end IS NULL THEN NULL ELSE printf('0x%08X', end) END AS function_end,
                      name,
                      CASE WHEN end IS NULL THEN NULL ELSE end - address END AS size,
                      CASE WHEN address = ? THEN 'entry' ELSE 'contains' END AS match,
                      provenance,
                      confidence,
                      payload_contained
                 FROM function_candidates
                WHERE target_id != ?
                  AND ((end IS NOT NULL AND ? >= address AND ? < end)
                       OR (end IS NULL AND ? = address))
                ORDER BY CASE WHEN address = ? THEN 0 ELSE 1 END,
                         CASE provenance
                           WHEN 'reviewed_range' THEN 0
                           WHEN 'analyzer_range' THEN 1
                           ELSE 2
                         END,
                         CASE WHEN target_id LIKE 'exe/%' THEN 0 ELSE 1 END,
                         target_id, address
                LIMIT ?""",
            (address, target, address, address, address, address, sql_limit),
        )

    def payload_symbols(
        self, pattern: str | None, sql_limit: int
    ) -> list[dict[str, Any]]:
        pattern = f"%{pattern}%" if pattern else "%"
        return self.rows(
            "SELECT target_id, printf('0x%08X', address) AS address, name, kind "
            "FROM symbols WHERE name LIKE ? ORDER BY target_id, address, name LIMIT ?",
            (pattern, sql_limit),
        )

    def payload_variables(
        self, pattern: str | None, sql_limit: int
    ) -> list[dict[str, Any]]:
        pattern = f"%{pattern}%" if pattern else "%"
        return self.rows(
            "SELECT target_id, printf('0x%08X', address) AS address, name "
            "FROM symbols WHERE kind = 'data' AND name LIKE ? "
            "ORDER BY target_id, address LIMIT ?",
            (pattern, sql_limit),
        )

    def outgoing_call_rows(self, functions: list[str]):
        for start in range(0, len(functions), 450):
            batch = functions[start : start + 450]
            marks = ",".join("?" for _ in batch)
            yield from self.rows(
                "SELECT caller, callee, callsite, NULL AS target_address, 'snapshot' AS kind "
                f"FROM calls WHERE caller IN ({marks}) UNION ALL "
                "SELECT caller, NULL, callsite, target_address, kind FROM unresolved_calls "
                f"WHERE caller IN ({marks}) ORDER BY caller, callsite, callee, target_address, kind",
                (*batch, *batch),
            )

    def call_edges_for(self, selector: str, *, incoming: bool) -> list[tuple]:
        where = "caller = ? OR callee = ?" if incoming else "caller = ?"
        operands = (selector, selector) if incoming else (selector,)
        rows = self.rows(
            f"SELECT caller, callee, callsite FROM calls WHERE {where}", operands
        )
        return [(row["caller"], row["callee"], row["callsite"]) for row in rows]

    def unresolved_edges_for(self, selector: str) -> list[tuple]:
        rows = self.rows(
            "SELECT target_address, callsite, kind FROM unresolved_calls "
            "WHERE caller = ?",
            (selector,),
        )
        return [(row["target_address"], row["callsite"], row["kind"]) for row in rows]

    def cross_target_call_rows(self, functions: Sequence[str]) -> list[tuple]:
        found: list[tuple] = []
        for start in range(0, len(functions), 450):
            batch = list(functions[start : start + 450])
            found.extend(
                (row["caller"], row["callee"], row["callsite"])
                for row in self.query(
                    select(
                        CrossTargetCall.caller,
                        CrossTargetCall.callee,
                        CrossTargetCall.callsite,
                    ).where(CrossTargetCall.caller.in_(batch))
                )
            )
        return found

    def cross_target_edges_for(self, selector: str, *, incoming: bool) -> list[tuple]:
        criteria = CrossTargetCall.caller == selector
        if incoming:
            criteria = criteria | (CrossTargetCall.callee == selector)
        return [
            (row["caller"], row["callee"], row["callsite"])
            for row in self.query(
                select(
                    CrossTargetCall.caller,
                    CrossTargetCall.callee,
                    CrossTargetCall.callsite,
                ).where(criteria)
            )
        ]

    def payload_status(self) -> list[dict[str, Any]]:
        return self.rows(
            "WITH counts AS (SELECT target_id, COUNT(*) AS n FROM functions GROUP BY target_id), "
            "addresses AS (SELECT target_id, COUNT(DISTINCT address) AS n FROM symbols GROUP BY target_id) "
            "SELECT t.id, t.engine, COALESCE(f.n, 0) AS functions, COALESCE(s.n, 0) AS symbols "
            "FROM targets t LEFT JOIN counts f ON f.target_id = t.id "
            "LEFT JOIN addresses s ON s.target_id = t.id ORDER BY t.id",
        )

    def payload_duplicates(
        self,
        *,
        target: str | None,
        function: str | None,
        unlifted: bool,
        include_trivial: bool,
    ) -> list[dict[str, Any]]:
        clauses, params = [], []
        if target:
            clauses.append("f.target_id = ?")
            params.append(target)
        if function:
            clauses.append("f.id = ?")
            params.append(function)
        if unlifted:
            clauses.append("dg.unlifted_members > 0")
        if not include_trivial:
            clauses.append("dg.trivial_group = 0")
        where = "WHERE " + " AND ".join(clauses) if clauses else ""
        return self.rows(
            f"""
            SELECT dg.reviewed_sha256 AS hash, dg.reviewed_size AS size,
                   dg.members, dg.unlifted_members, dg.targets,
                   dg.representative, dg.representative_kind,
                   dg.effort_saved_instructions AS remaining_effort_instructions,
                   dg.promotion_blockers,
                   json_group_array(json_object(
                       'id', dm.function_id,
                       'lift_status', dm.lift_status,
                       'source', dm.source_path,
                       'compiled_symbol', dm.compiled_symbol,
                       'agrees_with_analyzer', json(dm.agrees_with_analyzer)
                   )) AS functions,
                   json_group_array(
                       CASE WHEN dm.compiled_symbol IS NOT NULL
                            THEN json_object('id', dm.function_id,
                                            'compiled', dm.compiled_symbol)
                       END
                   ) FILTER (WHERE dm.compiled_symbol IS NOT NULL)
                       AS compiled
            FROM duplicate_groups dg
            JOIN duplicate_members dm
              ON dm.reviewed_sha256 = dg.reviewed_sha256
             AND dm.reviewed_size = dg.reviewed_size
            JOIN functions f ON f.id = dm.function_id
            {where}
            GROUP BY dg.reviewed_sha256, dg.reviewed_size
            ORDER BY remaining_effort_instructions DESC, dg.members DESC,
                     dg.reviewed_sha256
            """,
            params,
        )

    def payload_analyzer_candidates(
        self,
        *,
        target: str | None,
        function: str | None,
        unlifted: bool,
    ) -> list[dict[str, Any]]:
        clauses, params = [], []
        if target:
            clauses.append("f.target_id = ?")
            params.append(target)
        if function:
            clauses.append("f.id = ?")
            params.append(function)
        if unlifted:
            clauses.append("f.lifted = 0")
        where = "WHERE " + " AND ".join(clauses) if clauses else ""
        return self.rows(
            f"""
            SELECT uc.analyzer_sha256 AS hash, uc.size,
                   uc.members, uc.function_ids AS functions,
                   COALESCE(json_group_array(
                       CASE WHEN f.compiled_symbol IS NOT NULL
                            THEN json_object('id', f.id,
                                            'compiled', f.compiled_symbol)
                       END
                   ) FILTER (WHERE f.compiled_symbol IS NOT NULL), '[]')
                       AS compiled
            FROM unconfirmed_candidates uc
            JOIN functions f
              ON f.analyzer_sha256 = uc.analyzer_sha256
             AND f.size = uc.size
            {where}
            GROUP BY uc.analyzer_sha256, uc.size
            ORDER BY uc.members DESC, uc.analyzer_sha256
            """,
            params,
        )

    # Data clustering ----------------------------------------------------

    def unlabeled_reference_counts(self, *, lifted_only: bool) -> list[tuple[Any, ...]]:
        rows = self.rows(
            "SELECT d.target_id, d.address, COUNT(*) AS refs FROM data_references d "
            + (
                "JOIN functions f ON f.id = d.function_id AND f.lifted "
                if lifted_only
                else ""
            )
            + "WHERE d.symbol IS NULL GROUP BY d.target_id, d.address"
        )
        return [(row["target_id"], row["address"], row["refs"]) for row in rows]

    def symbol_address_rows(self) -> list[tuple[Any, ...]]:
        return [
            (row["target_id"], row["address"])
            for row in self.rows("SELECT target_id, address FROM symbols")
        ]

    def function_range_rows(self) -> list[tuple[Any, ...]]:
        return [
            (row["target_id"], row["address"], row["size"])
            for row in self.rows("SELECT target_id, address, size FROM functions")
        ]

    def type_candidate_summary_rows(self) -> list[tuple[Any, ...]]:
        rows = self.rows(
            "SELECT target_id, address, kind, evidence_class, status, width, blocker "
            "FROM type_candidates ORDER BY target_id, address, kind"
        )
        return [
            (
                row["target_id"],
                row["address"],
                row["kind"],
                row["evidence_class"],
                row["status"],
                row["width"],
                row["blocker"],
            )
            for row in rows
        ]

    # Index groups -------------------------------------------------------

    def reviewed_identity_rows(self) -> list[tuple[Any, ...]]:
        rows = self.rows(
            """SELECT reviewed_sha256, reviewed_size, id, target_id,
                      lift_status, source, analyzer_sha256, size, trivial_kind,
                      compiled_symbol
               FROM functions WHERE reviewed_sha256 IS NOT NULL
               ORDER BY reviewed_sha256, reviewed_size, id"""
        )
        return [
            (
                row["reviewed_sha256"],
                row["reviewed_size"],
                row["id"],
                row["target_id"],
                row["lift_status"],
                row["source"],
                row["analyzer_sha256"],
                row["size"],
                row["trivial_kind"],
                row["compiled_symbol"],
            )
            for row in rows
        ]

    def insert_duplicate_group(self, values: tuple[Any, ...]) -> None:
        (
            digest,
            size,
            members,
            unlifted,
            targets,
            representative,
            representative_kind,
            effort,
            blockers,
            trivial,
        ) = values
        self.write_model(
            DuplicateGroup,
            {
                "reviewed_sha256": digest,
                "reviewed_size": size,
                "members": members,
                "unlifted_members": unlifted,
                "targets": targets,
                "representative": representative,
                "representative_kind": representative_kind,
                "effort_saved_instructions": effort,
                "promotion_blockers": blockers,
                "trivial_group": trivial,
            },
        )

    def insert_duplicate_members(self, rows: Iterable[tuple[Any, ...]]) -> None:
        values = [
            {
                "reviewed_sha256": digest,
                "reviewed_size": size,
                "function_id": function_id,
                "lift_status": lift_status,
                "source_path": source_path,
                "compiled_symbol": compiled_symbol,
                "agrees_with_analyzer": agrees,
            }
            for (
                digest,
                size,
                function_id,
                lift_status,
                source_path,
                compiled_symbol,
                agrees,
            ) in rows
        ]
        if values:
            self.write_models(DuplicateMember, values)

    def unreviewed_function_rows(self) -> list[tuple[Any, ...]]:
        return [
            (row["analyzer_sha256"], row["size"], row["id"])
            for row in self.rows(
                """SELECT analyzer_sha256, size, id FROM functions
                   WHERE reviewed_sha256 IS NULL
                   ORDER BY id"""
            )
        ]

    def insert_unconfirmed_candidate(
        self, digest: str, size: int, members: int, function_ids: str
    ) -> None:
        self.write_model(
            UnconfirmedCandidate,
            {
                "analyzer_sha256": digest,
                "size": size,
                "members": members,
                "function_ids": function_ids,
            },
        )

    # Decomp status and coverage ----------------------------------------

    def function_coverage(
        self, targets: Iterable[str]
    ) -> tuple[dict[str, int], dict[str, list[tuple[int, str]]]]:
        counts = dict.fromkeys(targets, 0)
        flagged: dict[str, list[tuple[int, str]]] = {target: [] for target in counts}
        ordered = list(counts)
        for start in range(0, len(ordered), 500):
            scope = Function.target_id.in_(ordered[start : start + 500])
            for row in self.query(
                select(Function.target_id, func.count().label("total"))
                .where(scope)
                .group_by(Function.target_id)
            ):
                counts[row["target_id"]] = row["total"]
            for row in self.query(
                select(Function.target_id, Function.address, Function.name).where(
                    scope, Function.contains_data != 0
                )
            ):
                flagged[row["target_id"]].append(
                    (int(row["address"]), str(row["name"]))
                )
        return counts, flagged

    def coverage_target_locators(self) -> list[tuple[str, str]]:
        return [
            (row["binary"], row["snapshot"])
            for row in self.rows("SELECT binary, snapshot FROM targets")
        ]

    def coverage_functions(self, target: str) -> list[dict[str, Any]]:
        return self.rows(
            "SELECT target_id, address, size, analyzer_sha256, reviewed_sha256, "
            "reviewed_size, reviewed, lifted, source, contains_data FROM functions "
            "WHERE target_id=? ORDER BY address, id",
            (target,),
        )

    def coverage_candidates(self, target: str) -> list[dict[str, Any]]:
        return self.rows(
            "SELECT * FROM function_candidates WHERE target_id=? "
            "ORDER BY address, provenance",
            (target,),
        )

    # Export / combiner / readiness -------------------------------------

    def export_targets(self) -> list[tuple[str, str, int]]:
        return [
            (row["id"], row["binary"], row["load_address"])
            for row in self.rows(
                "SELECT id, binary, load_address FROM targets ORDER BY id"
            )
        ]

    def export_lift_status_counts(self) -> list[tuple[str, str, int]]:
        return [
            (row["target_id"], row["lift_status"], row["count"])
            for row in self.rows(
                "SELECT target_id, lift_status, COUNT(*) AS count FROM functions "
                "GROUP BY target_id, lift_status"
            )
        ]

    def export_symbols(self) -> list[tuple[str, int, str]]:
        return [
            (row["target_id"], row["address"], row["name"])
            for row in self.rows("SELECT target_id, address, name FROM symbols")
        ]

    def export_api_functions(self) -> list[dict[str, Any]]:
        return self.rows(
            "SELECT f.target_id AS target, f.address, "
            "COALESCE(f.compiled_symbol, s.name, f.name) AS name, "
            "COALESCE(f.reviewed_size, f.size) AS size, f.lift_status AS status, "
            "f.reviewed, f.instruction_count AS instructions "
            "FROM functions f LEFT JOIN symbols s "
            "ON s.target_id = f.target_id AND s.address = f.address "
            "ORDER BY f.target_id, f.address"
        )

    def export_call_edges(self) -> list[dict[str, Any]]:
        return self.rows(
            "SELECT caller, callee, callsite FROM calls ORDER BY caller, callsite"
        )

    def export_unresolved_calls(self) -> list[dict[str, Any]]:
        return self.rows(
            "SELECT caller, target_address, callsite, kind FROM unresolved_calls "
            "ORDER BY caller, callsite"
        )

    def export_cross_target_calls(self) -> list[dict[str, Any]]:
        return self.query(
            select(
                CrossTargetCall.caller,
                CrossTargetCall.callee,
                CrossTargetCall.callsite,
            ).order_by(CrossTargetCall.caller, CrossTargetCall.callsite)
        )

    def disposition_counts(self) -> list[dict[str, Any]]:
        return self.query(
            select(
                UnresolvedCall.disposition.label("disposition"),
                func.count().label("n"),
            )
            .group_by(UnresolvedCall.disposition)
            .order_by(UnresolvedCall.disposition)
        )

    def unresolved_call_records(self) -> list[tuple[str, int, int, str]]:
        return [
            (row["caller"], row["target_address"], row["callsite"], row["kind"])
            for row in self.query(
                select(
                    UnresolvedCall.caller,
                    UnresolvedCall.target_address,
                    UnresolvedCall.callsite,
                    UnresolvedCall.kind,
                )
            )
        ]

    def function_call_facts(self) -> list[dict[str, Any]]:
        return self.query(
            select(
                Function.id,
                Function.target_id,
                Function.address,
                func.coalesce(Function.reviewed_size, Function.size).label("size"),
            )
        )

    def function_symbol_evidence(self) -> list[tuple[str, int]]:
        return [
            (row["target_id"], row["address"])
            for row in self.query(
                select(Symbol.target_id, Symbol.address).where(
                    Symbol.kind == "function"
                )
            )
        ]

    def undispositioned_unresolved_count(self) -> int:
        found = self.query(
            select(func.count().label("n"))
            .select_from(UnresolvedCall)
            .where(UnresolvedCall.disposition.is_(None))
        )
        return found[0]["n"] if found else 0

    def export_function_address_ranges(self) -> list[tuple[str, int, int]]:
        """Per-target min/max indexed function address, used to attribute
        unresolved call sites to the target whose payload range contains them."""
        return [
            (row["target_id"], row["lo"], row["hi"])
            for row in self.rows(
                "SELECT target_id, MIN(address) AS lo, MAX(address) AS hi "
                "FROM functions GROUP BY target_id"
            )
        ]

    def export_function_spans(self, target: str) -> list[tuple[Any, ...]]:
        rows = self.rows(
            "SELECT address, size, reviewed_size, lift_status, source FROM functions "
            "WHERE target_id = ?",
            (target,),
        )
        return [
            (
                row["address"],
                row["size"],
                row["reviewed_size"],
                row["lift_status"],
                row["source"],
            )
            for row in rows
        ]

    def target_functions_identity(self, target: str) -> list[tuple[str, int, Any]]:
        return [
            (row["id"], row["address"], row["source"])
            for row in self.rows(
                "SELECT id,address,source FROM functions WHERE target_id=? "
                "ORDER BY address",
                (target,),
            )
        ]

    def target_call_rows(self, target: str) -> list[tuple[str, str, int]]:
        return [
            (row["caller"], row["callee"], row["callsite"])
            for row in self.rows(
                "WITH owned AS (SELECT id FROM functions WHERE target_id = ?) "
                "SELECT caller,callee,callsite FROM calls "
                "WHERE caller IN owned OR callee IN owned ORDER BY caller,callee,callsite",
                (target,),
            )
        ]

    def target_data_reference_rows(self, target: str) -> list[tuple]:
        rows = self.rows(
            "SELECT function_id,source,address,symbol,access_kind,opcode "
            "FROM data_references WHERE target_id=? ORDER BY function_id,source,address",
            (target,),
        )
        return [
            (
                row["function_id"],
                row["source"],
                row["address"],
                row["symbol"],
                row["access_kind"],
                row["opcode"],
            )
            for row in rows
        ]

    def table_count(
        self,
        table: str,
        *,
        target: str | None = None,
        target_column: str = "target_id",
        include_shared_owner: bool = False,
    ) -> int:
        allowed = {
            "type_declarations",
            "type_fields",
            "type_usages",
            "type_conflicts",
            "macro_definitions",
            "macro_uses",
            "macro_templates",
        }
        if table not in allowed:
            raise ValueError(f"unsupported repository table: {table}")
        if include_shared_owner:
            column = "owner_target"
            clause = (
                f" WHERE {column} IN (?, '__shared__')" if target is not None else ""
            )
            params: tuple[object, ...] = (target,) if target is not None else ()
        else:
            column = target_column
            clause = f" WHERE {column} = ?" if target is not None else ""
            params = (target,) if target is not None else ()
        return int(self.scalar(f"SELECT COUNT(*) FROM {table}{clause}", params, 0))

    def diagnostic_type_declaration_count(self, target: str | None) -> int:
        clause = " AND target_id = ?" if target else ""
        params = (target,) if target else ()
        return int(
            self.scalar(
                "SELECT COUNT(*) FROM type_declarations "
                "WHERE diagnostic IS NOT NULL" + clause,
                params,
                0,
            )
        )


def open_index_repository(
    path: Path,
    root: Path,
    *,
    shared: bool = False,
    allow_stale: bool = False,
    manifests: Mapping[str, Any] | None = None,
    targets: Sequence[str] | None = None,
    validate_status: bool = False,
    naming_projection: bool = False,
    retain_macro_layout: bool = False,
    manifest_loader=None,
) -> ReverseIndexRepository:
    """Open and validate a reverse index repository."""
    if not path.is_file():
        raise FileNotFoundError(
            f"reverse index not found: {path.relative_to(root)}; run just index"
        )
    from harness.repository.validation import (
        validate_index,
        validate_status_index,
        validate_structure,
    )

    connection = open_reader(path, shared=shared)
    try:
        connection.row_factory = sqlite3.Row
        layout = None
        if allow_stale:
            validate_structure(connection)
        elif validate_status:
            validate_status_index(connection, root, targets=targets)
        else:
            if manifest_loader is None:
                from harness.domain.manifests import load_target_manifests

                manifest_loader = load_target_manifests
            layout = validate_index(
                connection,
                root,
                manifests=manifests,
                manifest_loader=manifest_loader,
                naming_projection=naming_projection,
                targets=targets,
            )
        repository = ReverseIndexRepository(
            connection, root=root, owned=True, read_only=True
        )
        if retain_macro_layout and targets is None:
            repository.macro_layout = layout
        return repository
    except BaseException:
        connection.close()
        raise


__all__ = [
    "REVERSE_INDEX_RELATIVE",
    "ReverseIndexRepository",
    "create_temporary_index",
    "open_index_repository",
    "reverse_index_path",
]
