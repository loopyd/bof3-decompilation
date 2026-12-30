"""Macro-domain persistence and query methods for the reverse-index repository."""

from __future__ import annotations

from typing import Any

from sqlalchemy import select
from sqlalchemy.orm import aliased

from harness.repository.models import Function, MacroDefinition


_DEFINITION_COLUMNS = (
    "id, owner_target, name, source_path, source_line, parameters, body, "
    "conditional_context, classification, provenance, restrictions, generated, "
    "candidate_status, source_sha256, diagnostic"
)

_USE_COLUMNS = (
    "u.target_id, u.name, u.source_path, u.source_line, u.source_column, "
    "u.arguments, u.conditional_context, u.use_context, u.function_id, "
    "u.generated, u.candidate_status, u.restrictions, u.definition_id, "
    "d.conditional_context AS definition_conditions, "
    "d.owner_target AS definition_owner, d.source_path AS definition_path, "
    "d.source_line AS definition_line, d.classification"
)


class MacroRepositoryMixin:
    """SQLAlchemy operations for macro definitions, uses and candidates."""

    # Indexing writes ----------------------------------------------------

    def macro_functions_by_source(self, target: str) -> list[tuple[str, int, str]]:
        return [
            (row["source"], row["address"], row["id"])
            for row in self.rows(
                "SELECT source, address, id FROM functions "
                "WHERE target_id = ? AND source IS NOT NULL",
                (target,),
            )
        ]

    def insert_macro_rows(self, *, fingerprints, definitions, templates, uses) -> None:
        """Validate and insert one target's macro facts in dependency order."""
        from sqlalchemy.dialects.sqlite import insert as sqlite_insert
        from harness.repository.models import (
            MacroDefinition,
            MacroInputFingerprint,
            MacroTemplate,
            MacroUse,
        )

        for model, rows in (
            (MacroInputFingerprint, fingerprints),
            (MacroDefinition, definitions),
            (MacroTemplate, templates),
            (MacroUse, uses),
        ):
            if rows:
                statement = sqlite_insert(model.__table__).on_conflict_do_nothing()
                self.execute_many(
                    statement,
                    [row.model_dump() for row in self.validated_many(model, rows)],
                )

    # Query payload rows -------------------------------------------------

    def owned_macro_ids(self, target: str) -> list[str]:
        query = select(MacroDefinition.id).where(MacroDefinition.owner_target == target)
        return [row["id"] for row in self.query(query)]

    def query_macros(
        self,
        *,
        target: str | None,
        pattern: str | None,
        classification: str | None,
        limit: int,
        definition_ids: list[str] | None,
    ) -> list[dict[str, Any]]:
        clauses, params = [], []
        if type(limit) is not int or limit < 0:
            raise ValueError("limit must be non-negative")
        if target:
            clauses.append(
                "(owner_target = ? OR (owner_target = '__shared__' AND ("
                "source_path IN (SELECT source_path FROM macro_input_fingerprints WHERE target_id = ?) "
                "OR id IN (SELECT definition_id FROM macro_uses WHERE target_id = ?))))"
            )
            params.extend((target, target, target))
        if pattern:
            clauses.append("name LIKE ?")
            params.append(f"%{pattern}%")
        if classification:
            clauses.append("classification = ?")
            params.append(classification)
        if definition_ids is not None:
            if not definition_ids:
                return []
            clauses.append("id IN (" + ",".join("?" for _ in definition_ids) + ")")
            params.extend(definition_ids)
        where = "WHERE " + " AND ".join(clauses) if clauses else ""
        params.append(-1 if limit == 0 else limit)
        return self.rows(
            f"SELECT {_DEFINITION_COLUMNS} FROM macro_definitions {where} "
            "ORDER BY owner_target, name, source_path, source_line LIMIT ?",
            params,
        )

    @staticmethod
    def _file_filter(
        files: list[tuple[str, str]],
        owner_column: str = "owner_target",
        path_column: str = "source_path",
    ) -> tuple[str, list[str]]:
        if len(files) == 1:
            owner, path = files[0]
            return f"({owner_column} = ? AND {path_column} = ?)", [owner, path]
        placeholders = ", ".join("(?, ?)" for _ in files)
        params = [value for pair in files for value in pair]
        return (
            f"({owner_column}, {path_column}) IN (VALUES {placeholders})",
            params,
        )

    def macros_in_files_rows(
        self, files: list[tuple[str, str]]
    ) -> list[dict[str, Any]]:
        if not files:
            return []
        clause, params = self._file_filter(files)
        return self.rows(
            f"SELECT {_DEFINITION_COLUMNS} FROM macro_definitions WHERE {clause} "
            "ORDER BY owner_target, name, source_path, source_line",
            params,
        )

    def macro_uses_in_files_rows(
        self, files: list[tuple[str, str]]
    ) -> list[dict[str, Any]]:
        if not files:
            return []
        clause, params = self._file_filter(files, "u.target_id", "u.source_path")
        return self.rows(
            f"SELECT {_USE_COLUMNS} FROM macro_uses u "
            "JOIN macro_definitions d ON d.id = u.definition_id "
            f"WHERE u.use_context = 'definition_body' AND {clause} "
            "ORDER BY u.target_id, u.source_path, u.source_line, u.source_column",
            params,
        )

    def query_macro_uses(
        self,
        *,
        target: str | None,
        pattern: str | None,
        limit: int,
        function_ids: list[str] | None,
        definition_ids: list[str] | None,
        generated: bool | None,
    ) -> list[dict[str, Any]]:
        clauses, params = [], []
        if target:
            clauses.append("u.target_id = ?")
            params.append(target)
        if generated is not None:
            clauses.append("u.generated = ?")
            params.append(1 if generated else 0)
        if definition_ids is not None:
            if not definition_ids:
                return []
            clauses.append(
                "u.definition_id IN (" + ",".join("?" for _ in definition_ids) + ")"
            )
            params.extend(definition_ids)
        if pattern:
            clauses.append("u.name LIKE ?")
            params.append(f"%{pattern}%")
        if function_ids is not None:
            if not function_ids:
                return []
            clauses.append(
                "u.function_id IN (" + ",".join("?" for _ in function_ids) + ")"
            )
            params.extend(function_ids)
        where = "WHERE " + " AND ".join(clauses) if clauses else ""
        params.append(-1 if limit == 0 else limit)
        return self.rows(
            f"SELECT {_USE_COLUMNS} FROM macro_uses u "
            f"JOIN macro_definitions d ON d.id = u.definition_id {where} "
            "ORDER BY u.target_id, u.name, u.source_path, u.source_line, "
            "u.source_column, d.owner_target, d.source_path, d.source_line LIMIT ?",
            params,
        )

    # Opportunities / blocks / similarity ---------------------------------

    def macro_opportunity_sources(
        self, target: str | None
    ) -> list[tuple[str, str, str, str]]:
        clause = "WHERE m.owner_target = m.target_id"
        params: list[object] = []
        if target:
            clause += " AND m.target_id = ?"
            params.append(target)
        rows = self.rows(
            "SELECT m.target_id, m.source_path, m.sha256, m.input_kind "
            f"FROM macro_input_fingerprints m {clause} "
            "ORDER BY m.target_id, m.source_path",
            params,
        )
        return [
            (
                row["target_id"],
                row["source_path"],
                row["sha256"],
                row["input_kind"],
            )
            for row in rows
        ]

    def block_reviewed_functions(self) -> list[tuple[Any, ...]]:
        rows = self.rows(
            "SELECT id,target_id,address,size,reviewed_sha256,source,lift_status "
            "FROM functions WHERE reviewed=1 AND reviewed_size=size "
            "AND analyzer_sha256=reviewed_sha256 AND trivial_kind IS NULL "
            "AND contains_data=0 ORDER BY target_id,address,id",
        )
        return [
            (
                row["id"],
                row["target_id"],
                row["address"],
                row["size"],
                row["reviewed_sha256"],
                row["source"],
                row["lift_status"],
            )
            for row in rows
        ]

    def similarity_references(self, functions: list[str]):
        for start in range(0, len(functions), 500):
            batch = functions[start : start + 500]
            marks = ",".join("?" for _ in batch)
            yield from self.rows(
                "SELECT function_id, source, access_kind, opcode, address FROM data_references "
                f"WHERE function_id IN ({marks}) ORDER BY function_id, source, access_kind, opcode, address",
                batch,
            )

    def target_rows(self) -> list[tuple[str, str, int]]:
        return [
            (row["id"], row["binary"], row["load_address"])
            for row in self.rows("SELECT id, binary, load_address FROM targets")
        ]

    def near_duplicate_functions(
        self, target: str | None, member: str | None
    ) -> list[tuple[Any, ...]]:
        def eligible(f):
            return (
                f.reviewed == 1,
                f.reviewed_size == f.size,
                f.analyzer_sha256 == f.reviewed_sha256,
                f.trivial_kind.is_(None),
                f.contains_data == 0,
                f.instruction_count >= 3,
                f.basic_blocks.is_not(None),
                f.cfg_edges.is_not(None),
                f.cyclomatic_complexity.is_not(None),
            )

        f = Function
        statement = select(
            f.id,
            f.target_id,
            f.address,
            f.size,
            f.reviewed_sha256,
            f.instruction_count,
            f.basic_blocks,
            f.cfg_edges,
            f.cyclomatic_complexity,
            f.loops,
            f.source,
        ).where(*eligible(f))
        if target:
            statement = statement.where(f.target_id == target)
        if member is not None:
            anchor = aliased(Function)
            statement = statement.join(anchor, anchor.id == member).where(
                *eligible(anchor),
                f.instruction_count == anchor.instruction_count,
                f.basic_blocks == anchor.basic_blocks,
                f.cfg_edges == anchor.cfg_edges,
                f.cyclomatic_complexity == anchor.cyclomatic_complexity,
                f.loops.is_not_distinct_from(anchor.loops),
            )
            if target:
                statement = statement.where(anchor.target_id == target)
        rows = self.query(statement.order_by(f.target_id, f.address))
        return [
            (
                row["id"],
                row["target_id"],
                row["address"],
                row["size"],
                row["reviewed_sha256"],
                row["instruction_count"],
                row["basic_blocks"],
                row["cfg_edges"],
                row["cyclomatic_complexity"],
                row["loops"],
                row["source"],
            )
            for row in rows
        ]

    def exact_family_sources(self, members: list[str]):
        for start in range(0, len(members), 500):
            batch = members[start : start + 500]
            marks = ",".join("?" for _ in batch)
            yield from self.rows(
                f"""
                SELECT d.id, d.source, d.compiled_symbol, p.source_path, p.sha256
                FROM functions d JOIN macro_input_fingerprints p
                  ON p.target_id=d.target_id AND p.input_kind='source_claim'
                  AND substr(d.source, -length(p.source_path))=p.source_path
                WHERE d.id IN ({marks}) AND d.lift_status='exact'
                  AND d.compiled_symbol IS NOT NULL
                """,
                batch,
            )

    def exact_macro_donors(self, selector: str, *, family: list[str] | None = None):
        match = "d.reviewed_sha256=f.reviewed_sha256"
        if family:
            match = "d.id IN (" + ",".join("?" for _ in family) + ")"
        return self.rows(
            f"""
            SELECT d.id AS donor, d.compiled_symbol, d.target_id, d.address,
                   u.source_path AS source, u.source_line, u.definition_id,
                   u.arguments, h.name, h.parameters, h.source_path AS header,
                   h.source_sha256 AS header_sha256, p.sha256 AS source_sha256,
                   d.reviewed_sha256, d.reviewed_size
            FROM functions f
            JOIN functions d ON {match}
                AND d.reviewed_size=f.reviewed_size
            JOIN macro_uses u ON u.function_id=d.id AND u.target_id=d.target_id
            JOIN macro_definitions h ON h.id=u.definition_id
            JOIN macro_input_fingerprints p ON p.target_id=d.target_id
                AND p.source_path=u.source_path AND p.input_kind='source_claim'
            WHERE f.id=? AND f.lifted=0 AND f.reviewed=1 AND f.size=f.reviewed_size
                AND f.analyzer_sha256=f.reviewed_sha256 AND f.instruction_count>=3
                AND f.contains_data=0 AND f.trivial_kind IS NULL
                AND d.lift_status='exact' AND d.reviewed=1 AND d.size=d.reviewed_size
                AND d.analyzer_sha256=d.reviewed_sha256 AND d.contains_data=0
                AND d.trivial_kind IS NULL AND d.compiled_symbol IS NOT NULL
                AND h.classification='body_emitting_template' AND h.generated=0
                AND h.diagnostic IS NULL AND u.generated=0
                AND h.owner_target IN ('__shared__', f.target_id)
            ORDER BY d.compiled_symbol=f.compiled_symbol DESC, d.id, h.id
            """,
            (*(family or ()), selector),
        )

    def authored_function_ids(self, target: str) -> list[str]:
        return [
            str(row["id"])
            for row in self.rows(
                "SELECT id FROM functions WHERE target_id = ? AND lifted = 1 "
                "AND source IS NOT NULL",
                (target,),
            )
        ]
