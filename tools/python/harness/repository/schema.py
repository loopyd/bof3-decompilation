"""Canonical reverse-index DDL, stored-schema facts and validation anchors."""

from __future__ import annotations

import sqlite3
from functools import lru_cache

SchemaRows = tuple[tuple[object, ...], ...]

TYPE_SCHEMA = """
        CREATE TABLE type_occurrences (
            id TEXT PRIMARY KEY,
            target_id TEXT NOT NULL,
            source_path TEXT NOT NULL,
            ordinal INTEGER NOT NULL,
            canonical TEXT NOT NULL,
            provenance TEXT NOT NULL,
            diagnostic TEXT,
            UNIQUE(target_id, source_path, ordinal)
        );
        CREATE TABLE type_declarations (
            id TEXT PRIMARY KEY,
            target_id TEXT NOT NULL,
            name TEXT NOT NULL,
            kind TEXT NOT NULL,
            tag_name TEXT,
            source_path TEXT NOT NULL,
            provenance TEXT NOT NULL,
            canonical TEXT NOT NULL,
            review_status TEXT NOT NULL,
            byte_size INTEGER,
            byte_alignment INTEGER,
            diagnostic TEXT,
            namespace TEXT NOT NULL DEFAULT 'ordinary',
            complete INTEGER CHECK(complete IN (0, 1)),
            type_expression TEXT,
            alias_target TEXT REFERENCES type_declarations(id) DEFERRABLE INITIALLY DEFERRED,
            alias_kind TEXT,
            definition_occurrence TEXT REFERENCES type_occurrences(id),
            UNIQUE(target_id, namespace, name)
        );
        CREATE TABLE type_declaration_occurrences (
            declaration_id TEXT NOT NULL REFERENCES type_declarations(id) ON DELETE CASCADE,
            occurrence_id TEXT NOT NULL REFERENCES type_occurrences(id) ON DELETE CASCADE,
            role TEXT NOT NULL,
            PRIMARY KEY(declaration_id, occurrence_id, role)
        );
        CREATE INDEX type_declarations_name
            ON type_declarations(target_id, name);
        CREATE TABLE type_fields (
            declaration_id TEXT NOT NULL REFERENCES type_declarations(id),
            target_id TEXT NOT NULL,
            ordinal INTEGER NOT NULL,
            name TEXT NOT NULL,
            type_name TEXT NOT NULL,
            byte_offset INTEGER,
            byte_width INTEGER,
            array_extent TEXT,
            qualifiers TEXT NOT NULL,
            semantic_status TEXT NOT NULL,
            provenance TEXT NOT NULL,
            PRIMARY KEY(declaration_id, ordinal)
        );
        CREATE TABLE type_usages (
            target_id TEXT NOT NULL REFERENCES targets(id),
            source_path TEXT NOT NULL,
            subject TEXT NOT NULL,
            function_id TEXT REFERENCES functions(id),
            type_name TEXT NOT NULL,
            use_kind TEXT NOT NULL,
            storage_kind TEXT,
            provenance TEXT NOT NULL,
            evidence TEXT NOT NULL,
            PRIMARY KEY(target_id, source_path, subject, type_name, use_kind, function_id)
        );
        CREATE UNIQUE INDEX type_usages_context
            ON type_usages(target_id, source_path, subject, type_name, use_kind)
            WHERE function_id IS NULL;
        CREATE TABLE type_constraints (
            target_id TEXT NOT NULL REFERENCES targets(id),
            type_name TEXT NOT NULL,
            source_path TEXT NOT NULL,
            field_name TEXT,
            constraint_kind TEXT NOT NULL,
            value TEXT NOT NULL,
            expression TEXT NOT NULL,
            provenance TEXT NOT NULL,
            evidence_class TEXT NOT NULL,
            declaration_id TEXT REFERENCES type_declarations(id),
            namespace TEXT NOT NULL DEFAULT 'ordinary',
            resolution TEXT NOT NULL DEFAULT 'unresolved',
            representation_id TEXT REFERENCES type_declarations(id),
            PRIMARY KEY(target_id, type_name, source_path, constraint_kind, field_name)
        );
        CREATE TABLE type_conflicts (
            target_id TEXT NOT NULL REFERENCES targets(id),
            subject TEXT NOT NULL,
            left_value TEXT NOT NULL,
            right_value TEXT NOT NULL,
            source_path TEXT NOT NULL,
            conflict_kind TEXT NOT NULL,
            declaration_id TEXT REFERENCES type_declarations(id),
            namespace TEXT,
            representation_id TEXT REFERENCES type_declarations(id),
            PRIMARY KEY(target_id, subject, left_value, right_value, source_path)
        );
        CREATE TABLE type_candidates (
            id TEXT PRIMARY KEY,
            target_id TEXT NOT NULL REFERENCES targets(id),
            address INTEGER NOT NULL,
            end INTEGER,
            kind TEXT NOT NULL,
            evidence_class TEXT NOT NULL,
            width INTEGER,
            signedness TEXT NOT NULL,
            status TEXT NOT NULL,
            representation_status TEXT NOT NULL,
            semantic_status TEXT NOT NULL,
            evidence TEXT NOT NULL,
            blocker TEXT
        );
        CREATE INDEX type_candidates_target_address
            ON type_candidates(target_id, address);
        CREATE TABLE type_input_fingerprints (
            target_id TEXT NOT NULL REFERENCES targets(id),
            source_path TEXT NOT NULL,
            sha256 TEXT NOT NULL,
            input_kind TEXT NOT NULL,
            PRIMARY KEY(target_id, source_path)
        );
"""

MACRO_SCHEMA = """
        CREATE TABLE macro_definitions (
            id TEXT PRIMARY KEY,
            owner_target TEXT NOT NULL,
            name TEXT NOT NULL,
            source_path TEXT NOT NULL,
            source_line INTEGER NOT NULL,
            parameters TEXT NOT NULL,
            body TEXT NOT NULL,
            conditional_context TEXT NOT NULL,
            classification TEXT NOT NULL,
            provenance TEXT NOT NULL,
            restrictions TEXT NOT NULL,
            generated INTEGER NOT NULL,
            candidate_status TEXT NOT NULL,
            source_sha256 TEXT NOT NULL,
            diagnostic TEXT,
            UNIQUE(owner_target, source_path, source_line, name)
        );
        CREATE INDEX macro_definitions_name
            ON macro_definitions(name, owner_target);
        CREATE TABLE macro_uses (
            target_id TEXT NOT NULL REFERENCES targets(id),
            definition_id TEXT NOT NULL REFERENCES macro_definitions(id),
            name TEXT NOT NULL,
            source_path TEXT NOT NULL,
            source_line INTEGER NOT NULL,
            source_column INTEGER NOT NULL,
            arguments TEXT,
            conditional_context TEXT NOT NULL,
            use_context TEXT NOT NULL,
            function_id TEXT REFERENCES functions(id),
            generated INTEGER NOT NULL,
            candidate_status TEXT NOT NULL,
            restrictions TEXT NOT NULL,
            PRIMARY KEY(target_id, definition_id, source_path, source_line, source_column)
        );
        CREATE INDEX macro_uses_name ON macro_uses(name, target_id);
        CREATE INDEX macro_uses_function ON macro_uses(function_id, target_id);
        CREATE TABLE macro_templates (
            definition_id TEXT PRIMARY KEY REFERENCES macro_definitions(id),
            owner_target TEXT NOT NULL,
            source_path TEXT NOT NULL,
            name TEXT NOT NULL,
            template_kind TEXT NOT NULL,
            wrapper_contract TEXT NOT NULL,
            source_sha256 TEXT NOT NULL
        );
        CREATE TABLE macro_input_fingerprints (
            target_id TEXT NOT NULL REFERENCES targets(id),
            source_path TEXT NOT NULL,
            sha256 TEXT NOT NULL,
            input_kind TEXT NOT NULL,
            owner_target TEXT NOT NULL,
            PRIMARY KEY(target_id, source_path, owner_target)
        );
"""

BASE_SCHEMA = """

        CREATE TABLE metadata (key TEXT PRIMARY KEY, value TEXT NOT NULL);
        CREATE TABLE targets (
            id TEXT PRIMARY KEY,
            binary TEXT NOT NULL,
            binary_sha256 TEXT NOT NULL,
            load_address INTEGER NOT NULL,
            engine TEXT NOT NULL,
            engine_version TEXT NOT NULL,
            snapshot TEXT NOT NULL,
            snapshot_sha256 TEXT NOT NULL
        );
        CREATE TABLE selected_map_fingerprints (
            target_id TEXT NOT NULL REFERENCES targets(id) ON DELETE CASCADE,
            source_path TEXT NOT NULL,
            sha256 TEXT NOT NULL,
            PRIMARY KEY (target_id, source_path)
        );
        CREATE TABLE source_fingerprints (
            target_id TEXT NOT NULL REFERENCES targets(id) ON DELETE CASCADE,
            source_path TEXT NOT NULL,
            sha256 TEXT NOT NULL,
            PRIMARY KEY (target_id, source_path)
        );
        CREATE TABLE symbols (
            target_id TEXT NOT NULL REFERENCES targets(id),
            address INTEGER NOT NULL,
            name TEXT NOT NULL,
            kind TEXT NOT NULL,
            PRIMARY KEY (target_id, address),
            UNIQUE (target_id, name)
        );
        CREATE TABLE functions (
            id TEXT PRIMARY KEY,
            target_id TEXT NOT NULL REFERENCES targets(id),
            address INTEGER NOT NULL,
            size INTEGER NOT NULL,
            name TEXT NOT NULL,
            compiled_symbol TEXT,
            analyzer_sha256 TEXT NOT NULL,
            reviewed_sha256 TEXT,
            reviewed_size INTEGER,
            reviewed INTEGER NOT NULL,
            lifted INTEGER NOT NULL,
            source TEXT,
            lift_status TEXT NOT NULL DEFAULT 'unlifted',
            instruction_count INTEGER NOT NULL,
            basic_blocks INTEGER,
            cfg_edges INTEGER,
            cyclomatic_complexity INTEGER,
            loops INTEGER,
            stack_frame INTEGER,
            local_count INTEGER,
            argument_count INTEGER,
            trivial_kind TEXT,
            contains_data INTEGER NOT NULL DEFAULT 0
        );
        CREATE INDEX functions_target_address ON functions(target_id, address);
        CREATE INDEX functions_analyzer_hash ON functions(analyzer_sha256);
        CREATE INDEX functions_reviewed_identity
            ON functions(reviewed_sha256, reviewed_size);
        CREATE TABLE relocation_fingerprints (
            function_id TEXT NOT NULL PRIMARY KEY REFERENCES functions(id) ON DELETE CASCADE,
            normalized TEXT NOT NULL,
            shape TEXT NOT NULL
        );
        CREATE INDEX relocation_normalized ON relocation_fingerprints(normalized);
        CREATE INDEX relocation_shape ON relocation_fingerprints(shape);
        CREATE TABLE calls (
            caller TEXT NOT NULL REFERENCES functions(id),
            callee TEXT NOT NULL REFERENCES functions(id),
            callsite INTEGER NOT NULL,
            PRIMARY KEY(caller, callee, callsite)
        );
        CREATE INDEX calls_callee_caller ON calls(callee, caller);
        CREATE TABLE xrefs (
            target_id TEXT NOT NULL REFERENCES targets(id),
            source INTEGER NOT NULL,
            destination INTEGER NOT NULL,
            kind TEXT NOT NULL,
            PRIMARY KEY(target_id, source, destination, kind)
        );
        CREATE TABLE unresolved_calls (
            caller TEXT NOT NULL REFERENCES functions(id),
            target_address INTEGER NOT NULL,
            callsite INTEGER NOT NULL,
            kind TEXT NOT NULL,
            disposition TEXT,
            reason TEXT,
            PRIMARY KEY(caller, target_address, callsite, kind)
        );
        CREATE TABLE cross_target_calls (
            caller TEXT NOT NULL REFERENCES functions(id),
            callee TEXT NOT NULL REFERENCES functions(id),
            callsite INTEGER NOT NULL,
            basis TEXT NOT NULL,
            PRIMARY KEY(caller, callee, callsite)
        );
        CREATE TABLE data_references (
            target_id TEXT NOT NULL REFERENCES targets(id),
            function_id TEXT REFERENCES functions(id),
            source INTEGER NOT NULL,
            address INTEGER NOT NULL,
            symbol TEXT,
            access_kind TEXT NOT NULL,
            opcode TEXT NOT NULL,
            PRIMARY KEY(target_id, function_id, source, address)
        );
        CREATE INDEX data_references_target_address_function
            ON data_references(target_id, address, function_id);
        CREATE TABLE function_candidates (
            target_id TEXT NOT NULL REFERENCES targets(id),
            address INTEGER NOT NULL,
            end INTEGER,
            name TEXT,
            provenance TEXT NOT NULL,
            confidence TEXT NOT NULL,
            payload_contained INTEGER NOT NULL,
            PRIMARY KEY(target_id, address, provenance)
        );
        CREATE INDEX function_candidates_range
            ON function_candidates(address, end);
        CREATE TABLE duplicate_groups (
            reviewed_sha256 TEXT NOT NULL,
            reviewed_size INTEGER NOT NULL,
            members INTEGER NOT NULL,
            unlifted_members INTEGER NOT NULL,
            targets INTEGER NOT NULL,
            representative TEXT NOT NULL,
            representative_kind TEXT NOT NULL,
            effort_saved_instructions INTEGER NOT NULL,
            promotion_blockers TEXT NOT NULL DEFAULT '[]',
            trivial_group INTEGER NOT NULL DEFAULT 0,
            PRIMARY KEY (reviewed_sha256, reviewed_size)
        );
        CREATE TABLE duplicate_members (
            reviewed_sha256 TEXT NOT NULL,
            reviewed_size INTEGER NOT NULL,
            function_id TEXT NOT NULL REFERENCES functions(id),
            lift_status TEXT NOT NULL DEFAULT 'unlifted',
            source_path TEXT,
            compiled_symbol TEXT,
            agrees_with_analyzer INTEGER NOT NULL DEFAULT 0,
            PRIMARY KEY (reviewed_sha256, reviewed_size, function_id),
            FOREIGN KEY (reviewed_sha256, reviewed_size)
                REFERENCES duplicate_groups(reviewed_sha256, reviewed_size)
        );
        CREATE TABLE unconfirmed_candidates (
            analyzer_sha256 TEXT NOT NULL,
            size INTEGER NOT NULL,
            members INTEGER NOT NULL,
            function_ids TEXT NOT NULL,
            PRIMARY KEY (analyzer_sha256, size)
        );
        CREATE TABLE psyq_evidence (
            target_id TEXT NOT NULL REFERENCES targets(id),
            address INTEGER NOT NULL,
            name TEXT NOT NULL,
            confidence TEXT NOT NULL,
            evidence TEXT NOT NULL,
            PRIMARY KEY(target_id, address, name)
        );
"""


def collect_indexes(connection: sqlite3.Connection) -> dict[str, SchemaRows]:
    """Collect exact stored index definitions, grouped by owning table."""

    indexes: dict[str, list[tuple[object, ...]]] = {}
    for table, *definition in connection.execute(
        'SELECT owner.tbl_name, owner.name, owner.sql, flags."unique", '
        "flags.origin, flags.partial, detail.seqno, detail.cid, detail.name, "
        'detail."desc", detail.coll, detail.key FROM sqlite_master AS owner '
        "LEFT JOIN pragma_index_list(owner.tbl_name) AS flags "
        "ON flags.name = owner.name "
        "LEFT JOIN pragma_index_xinfo(owner.name) AS detail ON 1 "
        "WHERE owner.type = 'index' ORDER BY owner.tbl_name, owner.name, detail.seqno"
    ):
        indexes.setdefault(table, []).append(tuple(definition))
    return {table: tuple(rows) for table, rows in indexes.items()}


@lru_cache(maxsize=1)
def required_schema() -> dict[str, tuple[SchemaRows, SchemaRows, SchemaRows]]:
    """Return columns, foreign keys and indexes from the canonical schema."""

    connection = sqlite3.connect(":memory:")
    try:
        create_schema(connection)
        indexes = collect_indexes(connection)
        tables = [
            row[0]
            for row in connection.execute(
                "SELECT name FROM sqlite_master WHERE type = 'table'"
            )
        ]
        return {
            table: (
                tuple(
                    tuple(row[1:7])
                    for row in connection.execute(f'PRAGMA table_xinfo("{table}")')
                ),
                tuple(
                    tuple(row)
                    for row in connection.execute(f'PRAGMA foreign_key_list("{table}")')
                ),
                indexes.get(table, ()),
            )
            for table in tables
        }
    finally:
        connection.close()


def create_schema(connection: sqlite3.Connection, *, atomic: bool = False) -> None:
    """Create the reverse-index tables and foreign-key enforcement."""
    if not isinstance(atomic, bool):
        raise TypeError("atomic schema option must be boolean")
    if atomic and connection.in_transaction:
        raise ValueError("atomic schema creation requires an idle connection")
    script = BASE_SCHEMA + TYPE_SCHEMA + MACRO_SCHEMA
    prefix = "PRAGMA foreign_keys = ON;\n"
    if not atomic:
        # One transaction avoids a commit/fsync per DDL statement on file-backed
        # databases; executescript already commits any pending transaction.
        connection.executescript(prefix + "BEGIN;\n" + script + "\nCOMMIT;")
        return
    try:
        connection.executescript(prefix + "BEGIN;\n" + script + "\nCOMMIT;")
    except BaseException:
        if connection.in_transaction:
            connection.execute("ROLLBACK")
        raise
