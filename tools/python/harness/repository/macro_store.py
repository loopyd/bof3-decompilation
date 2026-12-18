"""Macro-domain persistence and query methods for the reverse-index repository."""

from __future__ import annotations

from typing import Any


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

    def insert_macro_definition_ignore(
        self,
        *,
        definition_id: str,
        owner: str,
        name: str,
        source_path: str,
        source_line: int,
        parameters: str,
        body: str,
        conditional_context: str,
        classification: str,
        provenance: str,
        restrictions: str,
        generated: int,
        candidate_status: str,
        source_sha256: str,
        diagnostic: str | None,
    ) -> None:
        from sqlalchemy.dialects.sqlite import insert as sqlite_insert

        from harness.repository.models import MacroDefinition

        validated = self.validated(
            MacroDefinition,
            {
                "id": definition_id,
                "owner_target": owner,
                "name": name,
                "source_path": source_path,
                "source_line": source_line,
                "parameters": parameters,
                "body": body,
                "conditional_context": conditional_context,
                "classification": classification,
                "provenance": provenance,
                "restrictions": restrictions,
                "generated": generated,
                "candidate_status": candidate_status,
                "source_sha256": source_sha256,
                "diagnostic": diagnostic,
            },
        )
        statement = sqlite_insert(MacroDefinition).values(**validated)
        self.write(statement.on_conflict_do_nothing())

    def insert_macro_template_ignore(
        self,
        *,
        definition_id: str,
        owner: str,
        source_path: str,
        name: str,
        template_kind: str,
        wrapper_contract: str,
        source_sha256: str,
    ) -> None:
        from sqlalchemy.dialects.sqlite import insert as sqlite_insert

        from harness.repository.models import MacroTemplate

        validated = self.validated(
            MacroTemplate,
            {
                "definition_id": definition_id,
                "owner_target": owner,
                "source_path": source_path,
                "name": name,
                "template_kind": template_kind,
                "wrapper_contract": wrapper_contract,
                "source_sha256": source_sha256,
            },
        )
        statement = sqlite_insert(MacroTemplate).values(**validated)
        self.write(statement.on_conflict_do_nothing())

    def insert_macro_use_ignore(
        self,
        *,
        target: str,
        definition_id: str,
        name: str,
        source_path: str,
        source_line: int,
        source_column: int,
        arguments: str | None,
        conditional_context: str,
        use_context: str,
        function_id: str | None,
        generated: int,
        candidate_status: str,
        restrictions: str,
    ) -> None:
        from sqlalchemy.dialects.sqlite import insert as sqlite_insert

        from harness.repository.models import MacroUse

        validated = self.validated(
            MacroUse,
            {
                "target_id": target,
                "definition_id": definition_id,
                "name": name,
                "source_path": source_path,
                "source_line": source_line,
                "source_column": source_column,
                "arguments": arguments,
                "conditional_context": conditional_context,
                "use_context": use_context,
                "function_id": function_id,
                "generated": generated,
                "candidate_status": candidate_status,
                "restrictions": restrictions,
            },
        )
        statement = sqlite_insert(MacroUse).values(**validated)
        self.write(statement.on_conflict_do_nothing())

    # Query payload rows -------------------------------------------------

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

    def function_address(self, function_id: str) -> int:
        rows = self.rows("SELECT address FROM functions WHERE id = ?", (function_id,))
        if not rows:
            raise ValueError(f"missing indexed function: {function_id}")
        return int(rows[0]["address"])

    def function_data_shape(self, function_id: str) -> list[tuple[Any, ...]]:
        rows = self.rows(
            "SELECT source, access_kind, opcode, address FROM data_references "
            "WHERE function_id = ? ORDER BY source, access_kind, opcode, address",
            (function_id,),
        )
        return [
            (row["source"], row["access_kind"], row["opcode"], row["address"])
            for row in rows
        ]

    def target_rows(self) -> list[tuple[str, str, int]]:
        return [
            (row["id"], row["binary"], row["load_address"])
            for row in self.rows("SELECT id, binary, load_address FROM targets")
        ]

    def near_duplicate_functions(self, target: str | None) -> list[tuple[Any, ...]]:
        clauses = [
            "reviewed = 1",
            "reviewed_size = size",
            "reviewed_sha256 IS NOT NULL",
            "analyzer_sha256 = reviewed_sha256",
            "trivial_kind IS NULL",
            "contains_data = 0",
            "instruction_count >= 3",
            "basic_blocks IS NOT NULL",
            "cfg_edges IS NOT NULL",
            "cyclomatic_complexity IS NOT NULL",
        ]
        params: list[object] = []
        if target:
            clauses.append("target_id = ?")
            params.append(target)
        rows = self.rows(
            "SELECT id, target_id, address, size, reviewed_sha256, instruction_count, "
            "basic_blocks, cfg_edges, cyclomatic_complexity, loops, source FROM functions "
            f"WHERE {' AND '.join(clauses)} ORDER BY target_id, address",
            params,
        )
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

    def authored_function_ids(self, target: str) -> list[str]:
        return [
            str(row["id"])
            for row in self.rows(
                "SELECT id FROM functions WHERE target_id = ? AND lifted = 1 "
                "AND source IS NOT NULL",
                (target,),
            )
        ]
