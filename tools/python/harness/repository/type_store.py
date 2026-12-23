"""Type-domain persistence and query methods for the reverse-index repository."""

from __future__ import annotations

import sqlite3
from contextlib import closing
from pathlib import Path
from typing import Any

from sqlalchemy import select, text

from harness.repository.sqlite_reader import open_reader
from harness.repository.models import (
    TypeCandidate,
    TypeConflict,
    TypeConstraint,
    TypeDeclaration,
    TypeDeclarationOccurrence,
    TypeField,
    TypeInputFingerprint,
    TypeOccurrence,
    TypeUsage,
)


_DECLARATION_EVIDENCE = {
    "fields": "SELECT r.member, ordinal, name, type_name, byte_offset, byte_width, array_extent, "
    "qualifiers, semantic_status, provenance FROM requested r JOIN type_fields f "
    "ON f.declaration_id=r.owner ORDER BY r.member, ordinal",
    "constraints": "SELECT r.member, field_name, constraint_kind, value, expression, provenance, "
    "evidence_class, source_path, namespace, resolution FROM requested r JOIN type_constraints c "
    "ON c.target_id=r.scope AND (c.declaration_id=r.member OR c.representation_id=r.rep) "
    "ORDER BY r.member, source_path, constraint_kind, field_name",
    "conflicts": "SELECT r.member, left_value, right_value, source_path, conflict_kind "
    "FROM requested r JOIN type_conflicts c ON c.target_id=r.scope "
    "AND (c.declaration_id=r.member OR c.representation_id=r.rep) ORDER BY r.member, source_path",
    "occurrences": "SELECT r.member, occurrence.*, link.role FROM requested r "
    "JOIN type_declaration_occurrences link ON link.declaration_id=r.member "
    "JOIN type_occurrences occurrence ON link.occurrence_id=occurrence.id "
    "ORDER BY r.member, occurrence.source_path, occurrence.ordinal",
}


class TypeRepositoryMixin:
    """SQLAlchemy operations for type declarations, usages and candidates."""

    def shared_scalar_canonicals(self) -> list[str]:
        return [
            str(row["canonical"])
            for row in self.rows(
                "SELECT canonical FROM type_declarations WHERE target_id = '__shared__' "
                "AND provenance = 'shared_base' ORDER BY source_path, name"
            )
        ]

    def type_occurrence_rows(self, target: str) -> list[tuple[Any, ...]]:
        rows = self.rows(
            "SELECT canonical, diagnostic, source_path, ordinal FROM type_occurrences "
            "WHERE target_id IN ('__shared__', ?) "
            "ORDER BY CASE target_id WHEN '__shared__' THEN 0 ELSE 1 END, "
            "source_path, ordinal",
            (target,),
        )
        return [
            (
                row["canonical"],
                row["diagnostic"],
                row["source_path"],
                row["ordinal"],
            )
            for row in rows
        ]

    def type_declaration_identity(self, declaration_id: str) -> tuple[Any, ...] | None:
        rows = self.query(
            select(
                TypeDeclaration.namespace,
                TypeDeclaration.kind,
                TypeDeclaration.complete,
                TypeDeclaration.alias_kind,
                TypeDeclaration.alias_target,
                TypeDeclaration.diagnostic,
            ).where(TypeDeclaration.id == declaration_id)
        )
        if not rows:
            return None
        row = rows[0]
        return (
            row["namespace"],
            row["kind"],
            row["complete"],
            row["alias_kind"],
            row["alias_target"],
            row["diagnostic"],
        )

    def type_declaration_field_info(
        self, declaration_id: str
    ) -> tuple[Any, ...] | None:
        rows = self.query(
            select(
                TypeDeclaration.namespace,
                TypeDeclaration.kind,
                TypeDeclaration.complete,
                TypeDeclaration.diagnostic,
            ).where(TypeDeclaration.id == declaration_id)
        )
        if not rows:
            return None
        row = rows[0]
        return (
            row["namespace"],
            row["kind"],
            row["complete"],
            row["diagnostic"],
        )

    def query_type_declarations(
        self,
        *,
        names: list[str] | None,
        target: str | None,
        pattern: str | None,
        untyped: bool,
        limit: int,
    ) -> list[dict[str, Any]]:
        if type(limit) is not int or limit < 0:
            raise ValueError("limit must be non-negative")
        clauses, params = [], []
        if names is not None:
            if not names:
                return []
            clauses.append(f"d.name IN ({','.join('?' for _ in names)})")
            params.extend(names)
        if target:
            clauses.append("d.target_id = ?")
            params.append(target)
        if pattern:
            clauses.append("d.name LIKE ?")
            params.append(f"%{pattern}%")
        if untyped:
            clauses.append(
                "NOT EXISTS (SELECT 1 FROM type_usages u WHERE u.target_id = d.target_id "
                "AND u.type_name = CASE WHEN d.namespace = 'tag' THEN d.kind || ' ' || d.name "
                "ELSE d.name END AND u.use_kind != 'lexical')"
            )
        where = "WHERE " + " AND ".join(clauses) if clauses else ""
        params.append(-1 if limit == 0 else limit)
        return self.rows(
            f"SELECT d.* FROM type_declarations d {where} "
            "ORDER BY d.target_id, d.name, d.namespace, d.source_path LIMIT ?",
            params,
        )

    def declaration_evidence(self, rows, field_owners, *, full: bool) -> None:
        for start in range(0, len(rows), 128):
            group = rows[start : start + 128]
            values = ",".join("(?,?,?,?)" for _ in group)
            params = [
                value
                for row in group
                for value in (
                    row["id"],
                    row["target_id"],
                    row["representation_id"],
                    field_owners[row["id"]],
                )
            ]
            prefix = f"WITH requested(member,scope,rep,owner) AS (VALUES {values}) "
            by_id = {row["id"]: row for row in group}
            sizes = self.rows(
                prefix
                + "SELECT r.member, d.byte_size FROM requested r JOIN type_declarations d ON d.id=r.rep",
                params,
            )
            if len(sizes) != len(group):
                raise IndexError("missing type declaration")
            for size in sizes:
                by_id[size["member"]]["byte_size"] = size["byte_size"]
            if not full:
                for result in self.rows(
                    prefix
                    + "SELECT r.member, count(f.declaration_id) AS n FROM requested r LEFT JOIN type_fields f ON f.declaration_id=r.owner GROUP BY r.member",
                    params,
                ):
                    by_id[result["member"]]["field_count"] = result["n"]
                continue
            for key, query in _DECLARATION_EVIDENCE.items():
                for row in group:
                    row[key] = []
                for result in self.rows(prefix + query, params):
                    by_id[result.pop("member")][key].append(result)
            for row in group:
                row["field_count"] = len(row["fields"])

    def query_type_usages(
        self,
        *,
        function_ids: list[str] | None,
        target: str | None,
        pattern: str | None,
        limit: int,
    ) -> list[dict[str, Any]]:
        clauses, params = [], []
        if function_ids is not None:
            if not function_ids:
                return []
            clauses.append(f"function_id IN ({','.join('?' for _ in function_ids)})")
            params.extend(function_ids)
        if target:
            clauses.append("target_id = ?")
            params.append(target)
        if pattern:
            clauses.append("(type_name LIKE ? OR subject LIKE ?)")
            params.extend((f"%{pattern}%", f"%{pattern}%"))
        where = "WHERE " + " AND ".join(clauses) if clauses else ""
        params.append(-1 if limit == 0 else limit)
        return self.rows(
            "SELECT target_id, source_path, subject, function_id, type_name, use_kind, "
            "storage_kind, provenance, evidence FROM type_usages "
            f"{where} ORDER BY target_id, source_path, subject, type_name, "
            "function_id, use_kind LIMIT ?",
            params,
        )

    def query_type_candidates(
        self,
        *,
        addresses: list[int] | None,
        target: str | None,
        status: str | None,
        kind: str | None,
        limit: int,
    ) -> list[dict[str, Any]]:
        clauses, params = [], []
        if addresses is not None:
            if not addresses:
                return []
            clauses.append(f"address IN ({','.join('?' for _ in addresses)})")
            params.extend(addresses)
        if target:
            clauses.append("target_id = ?")
            params.append(target)
        if status:
            clauses.append("status = ?")
            params.append(status)
        if kind:
            clauses.append("kind = ?")
            params.append(kind)
        where = "WHERE " + " AND ".join(clauses) if clauses else ""
        params.append(-1 if limit == 0 else limit)
        return self.rows(
            "SELECT id, target_id, printf('0x%08X', address) address, "
            "CASE WHEN end IS NULL THEN NULL ELSE printf('0x%08X', end) END end, kind, "
            "evidence_class, width, signedness, status, representation_status, "
            "semantic_status, evidence, blocker FROM type_candidates "
            f"{where} ORDER BY target_id, address, kind LIMIT ?",
            params,
        )

    def reviewed_type_names(self, target: str) -> list[str]:
        return [
            str(row["name"])
            for row in self.rows(
                "SELECT name FROM type_declarations WHERE target_id IN (?, '__shared__') "
                "AND kind IN ('typedef', 'struct', 'union', 'enum') "
                "AND review_status = 'reviewed'",
                (target,),
            )
        ]

    def type_input_fingerprint(
        self, target: str, source_path: str
    ) -> tuple[str, str] | None:
        rows = self.query(
            select(TypeInputFingerprint.sha256, TypeInputFingerprint.input_kind).where(
                TypeInputFingerprint.target_id == target,
                TypeInputFingerprint.source_path == source_path,
            )
        )
        if not rows:
            return None
        row = rows[0]
        return (row["sha256"], row["input_kind"])

    def function_identity_addresses(
        self, target: str, source: str, source_path: str
    ) -> list[tuple[str, int]]:
        from harness.repository.models import Function

        rows = self.query(
            select(Function.id, Function.address).where(
                Function.target_id == target,
                Function.source.in_((source, source_path)),
            )
        )
        return [(row["id"], row["address"]) for row in rows]

    def insert_lexical_type_usage_ignore(
        self,
        target: str,
        source_path: str,
        subject: str,
        function_id: str | None,
        type_name: str,
        evidence: str,
    ) -> None:
        validated = self.validated(
            TypeUsage,
            {
                "target_id": target,
                "source_path": source_path,
                "subject": subject,
                "function_id": function_id,
                "type_name": type_name,
                "use_kind": "lexical",
                "storage_kind": None,
                "provenance": "source_claim",
                "evidence": evidence,
            },
        )
        self.write(
            text(
                "INSERT INTO type_usages (target_id, source_path, subject, function_id, "
                "type_name, use_kind, storage_kind, provenance, evidence) "
                "VALUES (:target_id, :source_path, :subject, :function_id, :type_name, "
                ":use_kind, :storage_kind, :provenance, :evidence) ON CONFLICT DO NOTHING"
            ),
            validated,
        )

    # Type indexing writes ----------------------------------------------

    def insert_type_occurrence(
        self,
        *,
        occurrence_id: str,
        target_id: str,
        source_path: str,
        ordinal: int,
        canonical: str,
        provenance: str,
        diagnostic: str | None,
    ) -> None:
        self.write_model(
            TypeOccurrence,
            {
                "id": occurrence_id,
                "target_id": target_id,
                "source_path": source_path,
                "ordinal": ordinal,
                "canonical": canonical,
                "provenance": provenance,
                "diagnostic": diagnostic,
            },
        )

    def shared_declaration_id(self, namespace: str, name: str) -> str | None:
        rows = self.query(
            select(TypeDeclaration.id).where(
                TypeDeclaration.target_id == "__shared__",
                TypeDeclaration.namespace == namespace,
                TypeDeclaration.name == name,
            )
        )
        return None if not rows else str(rows[0]["id"])

    def insert_type_declaration(self, values: dict[str, Any]) -> None:
        self.write_model(TypeDeclaration, values)

    def insert_type_declaration_occurrence(
        self, declaration_id: str, occurrence_id: str, role: str
    ) -> None:
        self.write_model(
            TypeDeclarationOccurrence,
            {
                "declaration_id": declaration_id,
                "occurrence_id": occurrence_id,
                "role": role,
            },
        )

    def insert_type_field(
        self,
        *,
        declaration_id: str,
        target_id: str,
        ordinal: int,
        name: str,
        type_name: str,
        byte_width: int | None,
        array_extent: str | None,
        qualifiers: str,
        provenance: str,
    ) -> None:
        self.write_model(
            TypeField,
            {
                "declaration_id": declaration_id,
                "target_id": target_id,
                "ordinal": ordinal,
                "name": name,
                "type_name": type_name,
                "byte_offset": None,
                "byte_width": byte_width,
                "array_extent": array_extent,
                "qualifiers": qualifiers,
                "semantic_status": "unresolved",
                "provenance": provenance,
            },
        )

    def ordinary_declaration(
        self, target: str, type_name: str
    ) -> tuple[str, str] | None:
        rows = self.query(
            select(TypeDeclaration.id, TypeDeclaration.kind).where(
                TypeDeclaration.target_id == target,
                TypeDeclaration.namespace == "ordinary",
                TypeDeclaration.name == type_name,
            )
        )
        if not rows:
            return None
        return (rows[0]["id"], rows[0]["kind"])

    def declaration_diagnostic(self, declaration_id: str) -> Any:
        rows = self.query(
            select(TypeDeclaration.diagnostic).where(
                TypeDeclaration.id == declaration_id
            )
        )
        if not rows:
            raise IndexError("missing type declaration")
        return next(iter(rows[0].values()))

    def declaration_byte_size_row(self, declaration_id: str) -> tuple[Any] | None:
        rows = self.query(
            select(TypeDeclaration.byte_size).where(
                TypeDeclaration.id == declaration_id
            )
        )
        if not rows:
            return None
        return (next(iter(rows[0].values())),)

    def field_byte_offset_row(
        self, declaration_id: str, field_name: str
    ) -> tuple[Any] | None:
        rows = self.query(
            select(TypeField.byte_offset)
            .join(
                TypeDeclaration,
                TypeDeclaration.id == TypeField.declaration_id,
            )
            .where(
                TypeField.declaration_id == declaration_id,
                TypeField.name == field_name,
                TypeDeclaration.kind.in_(("struct", "union")),
            )
        )
        if not rows:
            return None
        return (next(iter(rows[0].values())),)

    def conflict_exists(
        self, target: str, representation_id: str, conflict_kind: str
    ) -> bool:
        rows = self.rows(
            "SELECT 1 FROM type_conflicts WHERE target_id = ? "
            "AND representation_id = ? AND conflict_kind = ?",
            (target, representation_id, conflict_kind),
        )
        return bool(rows)

    def insert_type_conflict_ignore(self, values: dict[str, Any]) -> None:
        from sqlalchemy.dialects.sqlite import insert as sqlite_insert

        validated = self.validated(TypeConflict, values)
        self.write(
            sqlite_insert(TypeConflict).values(**validated).on_conflict_do_nothing()
        )

    def update_conflicting_constraints(
        self, target: str, representation_id: str, kind: str, field: str | None
    ) -> None:
        self.execute(
            "UPDATE type_constraints SET resolution = 'conflicting' WHERE target_id = ? "
            "AND representation_id = ? AND constraint_kind = ? AND field_name IS ?",
            (target, representation_id, kind, field),
        )

    def update_declaration_byte_size(
        self, value: int, declaration_id: str, target: str
    ) -> None:
        from sqlalchemy import update

        self.write(
            update(TypeDeclaration)
            .where(
                TypeDeclaration.id == declaration_id,
                TypeDeclaration.target_id == target,
            )
            .values(byte_size=value)
        )

    def update_field_byte_offset(
        self, value: int, declaration_id: str, field_name: str, target: str
    ) -> None:
        from sqlalchemy import update

        self.write(
            update(TypeField)
            .where(
                TypeField.declaration_id == declaration_id,
                TypeField.name == field_name,
                TypeField.target_id == target,
            )
            .values(byte_offset=value)
        )

    def insert_type_constraint_ignore(self, values: dict[str, Any]) -> None:
        from sqlalchemy.dialects.sqlite import insert as sqlite_insert

        validated = self.validated(TypeConstraint, values)
        self.write(
            sqlite_insert(TypeConstraint).values(**validated).on_conflict_do_nothing()
        )

    def reference_declaration_kind(
        self, target: str, namespace: str, name: str
    ) -> str | None:
        rows = self.rows(
            "SELECT kind FROM type_declarations WHERE target_id IN (?, '__shared__') "
            "AND namespace = ? AND name = ?",
            (target, namespace, name),
        )
        return None if not rows else str(rows[0]["kind"])

    def insert_reference_type_usage_ignore(
        self,
        target: str,
        source_path: str,
        subject: str,
        type_name: str,
        use_kind: str,
        provenance: str,
        evidence: str,
    ) -> None:
        from sqlalchemy.dialects.sqlite import insert as sqlite_insert

        validated = self.validated(
            TypeUsage,
            {
                "target_id": target,
                "source_path": source_path,
                "subject": subject,
                "function_id": None,
                "type_name": type_name,
                "use_kind": use_kind,
                "storage_kind": None,
                "provenance": provenance,
                "evidence": evidence,
            },
        )
        statement = sqlite_insert(TypeUsage).values(**validated)
        self.write(statement.on_conflict_do_nothing())

    def insert_declaration_type_usage_ignore(
        self,
        target: str,
        source_path: str,
        subject: str,
        type_name: str,
        use_kind: str,
        storage_kind: str | None,
        provenance: str,
    ) -> None:
        from sqlalchemy.dialects.sqlite import insert as sqlite_insert

        validated = self.validated(
            TypeUsage,
            {
                "target_id": target,
                "source_path": source_path,
                "subject": subject,
                "function_id": None,
                "type_name": type_name,
                "use_kind": use_kind,
                "storage_kind": storage_kind,
                "provenance": provenance,
                "evidence": "declaration",
            },
        )
        statement = sqlite_insert(TypeUsage).values(**validated)
        self.write(statement.on_conflict_do_nothing())

    # Type inference -----------------------------------------------------

    def replace_type_candidate(
        self,
        *,
        candidate_id: str,
        target: str,
        address: int,
        end: int | None,
        kind: str,
        evidence_class: str,
        width: int | None,
        signedness: str,
        evidence: str,
        blocker: str,
    ) -> None:
        validated = self.validated(
            TypeCandidate,
            {
                "id": candidate_id,
                "target_id": target,
                "address": address,
                "end": end,
                "kind": kind,
                "evidence_class": evidence_class,
                "width": width,
                "signedness": signedness,
                "status": "blocked",
                "representation_status": "lead",
                "semantic_status": "unresolved",
                "evidence": evidence,
                "blocker": blocker,
            },
        )
        self.write(
            text(
                "INSERT INTO type_candidates (id, target_id, address, end, kind, evidence_class, "
                "width, signedness, status, representation_status, semantic_status, evidence, blocker) "
                "VALUES (:id, :target_id, :address, :end, :kind, :evidence_class, :width, :signedness, "
                ":status, :representation_status, :semantic_status, :evidence, :blocker) "
                "ON CONFLICT(id) DO UPDATE SET target_id=excluded.target_id, address=excluded.address, "
                "end=excluded.end, kind=excluded.kind, evidence_class=excluded.evidence_class, "
                "width=excluded.width, signedness=excluded.signedness, status=excluded.status, "
                "representation_status=excluded.representation_status, semantic_status=excluded.semantic_status, "
                "evidence=excluded.evidence, blocker=excluded.blocker"
            ),
            validated,
        )

    def access_rows(self, target: str) -> list[tuple[Any, ...]]:
        rows = self.rows(
            "SELECT address, function_id, source, access_kind, opcode FROM data_references "
            "WHERE target_id = ? AND access_kind IN ('load', 'store') "
            "ORDER BY address, function_id, source",
            (target,),
        )
        return [
            (
                row["address"],
                row["function_id"],
                row["source"],
                row["access_kind"],
                row["opcode"],
            )
            for row in rows
        ]

    def insert_access_width_conflict_ignore(
        self,
        target: str,
        subject: str,
        left_value: str,
        right_value: str,
        source_path: str,
    ) -> None:
        from sqlalchemy.dialects.sqlite import insert as sqlite_insert

        validated = self.validated(
            TypeConflict,
            {
                "target_id": target,
                "subject": subject,
                "left_value": left_value,
                "right_value": right_value,
                "source_path": source_path,
                "conflict_kind": "access_width",
            },
        )
        statement = sqlite_insert(TypeConflict).values(**validated)
        self.write(statement.on_conflict_do_nothing())

    def data_symbol_addresses(self, target: str) -> list[int]:
        return [
            int(row["address"])
            for row in self.rows(
                "SELECT address FROM symbols WHERE target_id = ? AND kind = 'data'",
                (target,),
            )
        ]

    def function_abi_rows(self, target: str) -> list[tuple[Any, ...]]:
        return [
            (row["id"], row["address"], row["argument_count"], row["stack_frame"])
            for row in self.rows(
                "SELECT id, address, argument_count, stack_frame FROM functions "
                "WHERE target_id = ? ORDER BY address",
                (target,),
            )
        ]

    def distinct_callers(self, callee: str) -> list[str]:
        return [
            str(row["caller"])
            for row in self.rows(
                "SELECT DISTINCT caller FROM calls WHERE callee = ? ORDER BY caller",
                (callee,),
            )
        ]

    def address_function_pairs(self, target: str) -> list[tuple[int, str]]:
        return [
            (row["address"], row["function_id"])
            for row in self.rows(
                "SELECT address, function_id FROM data_references WHERE target_id = ? "
                "AND function_id IS NOT NULL ORDER BY address, function_id",
                (target,),
            )
        ]

    def xref_dispatch_count(self, target: str, address: int) -> int:
        return int(
            self.scalar(
                "SELECT COUNT(*) FROM xrefs WHERE target_id = ? "
                "AND source >= ? AND source < ? AND kind IN ('call', 'jump')",
                (target, address, address + 0x40),
                0,
            )
        )

    def foreign_declaration_targets(
        self, target: str, declarations: list[dict]
    ) -> set[str]:
        keys = {
            (row["source_path"], row["name"], row["namespace"]) for row in declarations
        }
        paths = sorted({key[0] for key in keys})
        targets = set()
        for start in range(0, len(paths), 500):
            batch = paths[start : start + 500]
            rows = self.rows(
                "SELECT source_path, name, namespace, target_id FROM type_declarations "
                f"WHERE source_path IN ({','.join('?' for _ in batch)}) AND target_id != ?",
                (*batch, target),
            )
            targets.update(
                row["target_id"]
                for row in rows
                if (row["source_path"], row["name"], row["namespace"]) in keys
            )
        return targets


def read_metadata_schema(path: Path) -> str | None:
    """Read the stored schema version without validation; None if unreadable."""
    try:
        with closing(open_reader(path)) as connection:
            row = connection.execute(
                "SELECT value FROM metadata WHERE key = 'schema'"
            ).fetchone()
    except sqlite3.Error:
        return None
    return None if row is None else str(row[0])
