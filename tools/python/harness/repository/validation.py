"""Lightweight reverse-index freshness and integrity validation."""

from __future__ import annotations

from harness.common.paths import target_manifest_relative

import sqlite3
from pathlib import Path
from typing import TYPE_CHECKING, Mapping, Sequence

from harness.common.inputs import InputBoundaryError
from harness.common.paths import is_path_within
from harness.repository.sqlite_reader import open_reader

if TYPE_CHECKING:
    from ..domain.manifests import TargetManifest


def _require_connection(connection: sqlite3.Connection) -> sqlite3.Connection:
    if not isinstance(connection, sqlite3.Connection):
        raise TypeError("validation requires a sqlite3.Connection")
    return connection


def _digest(rows: Sequence[Sequence[str]]) -> str:
    import hashlib

    payload = "\n".join("\0".join(row) for row in rows).encode()
    return hashlib.sha256(payload).hexdigest()


def _repository_input(root: Path, path: Path) -> Path:
    """Return an existing regular repository input contained by canonical root."""
    lexical = path if path.is_absolute() else root / path
    try:
        resolved = lexical.resolve(strict=True)
    except OSError as exc:
        raise ValueError(f"missing repository input: {lexical}") from exc
    if not is_path_within(resolved, root) or not resolved.is_file():
        raise ValueError(f"repository input escapes root: {lexical}")
    return lexical


def validate_structure(connection: sqlite3.Connection) -> None:
    from harness.analysis.index import SCHEMA_VERSION
    from harness.repository.schema import collect_indexes, required_schema

    quick_check = connection.execute("PRAGMA quick_check(1)").fetchone()
    if quick_check is None or quick_check[0] != "ok":
        raise ValueError(f"reverse index integrity check failed: {quick_check}")
    if connection.execute("PRAGMA foreign_key_check").fetchall():
        raise ValueError("reverse index foreign key check failed")
    schema = required_schema()
    tables = {
        row[0]
        for row in connection.execute(
            "SELECT name FROM sqlite_master WHERE type = 'table'"
        )
    }
    if not schema.keys() <= tables:
        raise ValueError("reverse index required tables missing")
    indexes = collect_indexes(connection)
    for table, (
        expected_columns,
        expected_foreign_keys,
        expected_indexes,
    ) in schema.items():
        actual_columns = tuple(
            tuple(row[1:7])
            for row in connection.execute(f'PRAGMA table_xinfo("{table}")')
        )
        actual_foreign_keys = tuple(
            tuple(row)
            for row in connection.execute(f'PRAGMA foreign_key_list("{table}")')
        )
        if (
            actual_columns != expected_columns
            or actual_foreign_keys != expected_foreign_keys
            or indexes.get(table, ()) != expected_indexes
        ):
            raise ValueError(f"reverse index table schema mismatch: {table}")
    row = connection.execute(
        "SELECT value FROM metadata WHERE key = 'schema'"
    ).fetchone()
    if row is None or row[0] != SCHEMA_VERSION:
        found = row[0] if row is not None else "missing"
        raise ValueError(
            f"reverse index schema mismatch: expected {SCHEMA_VERSION}, got {found}; run just index"
        )


def _validate_selected_maps(
    connection: sqlite3.Connection, target: str, expected: Sequence[Sequence[str]]
) -> None:
    actual = [
        tuple(row)
        for row in connection.execute(
            "SELECT source_path, sha256 FROM selected_map_fingerprints "
            "WHERE target_id = ? ORDER BY source_path",
            (target,),
        )
    ]
    if actual != sorted(tuple(row) for row in expected):
        raise ValueError(
            f"stale reverse index selected symbol maps for {target}; run just index"
        )


def _validate_source_inputs(connection, target, expected) -> None:
    actual = [
        tuple(row)
        for row in connection.execute(
            "SELECT source_path, sha256 FROM source_fingerprints WHERE target_id = ? ORDER BY source_path",
            (target,),
        )
    ]
    if actual != sorted(tuple(row) for row in expected):
        raise ValueError(
            f"stale reverse index source fingerprints for {target}; run just index"
        )


def validate_status_index(
    connection: sqlite3.Connection,
    root: Path,
    *,
    repository=None,
    targets: Sequence[str] | None = None,
) -> None:
    """Validate status against the same repository-derived facts as connect()."""
    _require_connection(connection)
    from harness.macros.index import macro_input_digest
    from harness.types.inputs import type_input_digest

    from harness.domain.repository_layout import (
        SnapshotBinaryError,
        load_repository_layout,
    )
    from harness.analysis.index_snapshot import snapshot_for

    try:
        validate_structure(connection)
        if repository is None:
            repository = load_repository_layout(root)
        elif repository.files.root != root.resolve():
            raise ValueError("captured repository root mismatch")
        manifests = repository.manifests
        scope = _scoped_targets(targets, manifests)
        indexed = connection.execute(
            "SELECT id, binary, binary_sha256, snapshot, snapshot_sha256 FROM targets"
        ).fetchall()
        if {row[0] for row in indexed} != set(manifests):
            raise ValueError("stale reverse index target coverage; run just index")

        digest_file = repository.files.digest

        def derive(row):
            target, binary, binary_digest, snapshot, snapshot_digest = row
            binary_path, snapshot_path = root / binary, root / snapshot
            if not binary_path.is_file() or digest_file(binary_path) != binary_digest:
                raise ValueError(
                    f"stale reverse index binary for {target}; run just index"
                )
            if (
                not snapshot_path.is_file()
                or digest_file(snapshot_path) != snapshot_digest
            ):
                raise ValueError(
                    f"stale reverse index snapshot for {target}; run just index"
                )
            snapshot_for(
                root,
                target,
                binary_path,
                manifest=manifests[target],
                manifests=manifests,
                binary_sha256=binary_digest,
                layout=repository.splats[target],
                files=repository.files,
            )
            types = list(repository.type_input_rows[target])
            macros = list(repository.macro_input_rows[target])
            return (
                target,
                types,
                type_input_digest(types),
                macros,
                macro_input_digest(macros),
            )

        derived = [derive(row) for row in indexed if scope is None or row[0] in scope]
        for (
            target,
            expected_types,
            type_digest,
            expected_macros,
            macro_digest,
        ) in derived:
            _validate_selected_maps(
                connection, target, repository.selected_map_rows[target]
            )
            _validate_source_inputs(
                connection, target, repository.source_input_rows[target]
            )
            actual_types = [
                tuple(row)
                for row in connection.execute(
                    "SELECT source_path, sha256, input_kind FROM type_input_fingerprints "
                    "WHERE target_id = ? ORDER BY source_path",
                    (target,),
                )
            ]
            stored_type = connection.execute(
                "SELECT value FROM metadata WHERE key = ?", (f"type_inputs:{target}",)
            ).fetchone()
            if (
                actual_types != expected_types
                or stored_type is None
                or stored_type[0] != type_digest
            ):
                raise ValueError(
                    f"stale reverse index type inputs for {target}; run just index"
                )
            actual_macros = [
                tuple(row)
                for row in connection.execute(
                    "SELECT source_path, sha256, input_kind, owner_target "
                    "FROM macro_input_fingerprints WHERE target_id = ? "
                    "ORDER BY source_path, sha256, input_kind, owner_target",
                    (target,),
                )
            ]
            stored_macro = connection.execute(
                "SELECT value FROM metadata WHERE key = ?", (f"macro_inputs:{target}",)
            ).fetchone()
            if (
                actual_macros != expected_macros
                or stored_macro is None
                or stored_macro[0] != macro_digest
            ):
                raise ValueError(
                    f"stale reverse index macro inputs for {target}; run just index"
                )
    except (sqlite3.DatabaseError, ValueError, OSError, KeyError) as exc:
        if isinstance(exc, SnapshotBinaryError):
            raise ValueError(
                f"stale reverse index binary for {exc.target}; run just index"
            ) from exc
        if isinstance(exc, InputBoundaryError):
            raise ValueError(f"repository input escapes root: {exc.path}") from exc
        if isinstance(exc, ValueError):
            raise
        raise ValueError("invalid reverse index; run just index") from exc


def _scoped_targets(
    scope: Sequence[str] | None, loaded: Mapping[str, object]
) -> set[str] | None:
    """Resolve an optional target scope, rejecting names the index lacks."""
    if scope is None:
        return None
    wanted = {str(value) for value in scope}
    unknown = sorted(wanted - set(loaded))
    if unknown:
        raise ValueError(f"unknown target: {', '.join(unknown)}")
    return wanted


def validate_index(
    connection: sqlite3.Connection,
    root: Path,
    *,
    manifests: Mapping[str, TargetManifest] | None = None,
    manifest_loader=None,
    targets: Sequence[str] | None = None,
) -> None:
    """Validate index structure and the input fingerprints in scope.

    ``targets`` limits the per-target work to the named targets, which is what a
    target-scoped command reads. Omitted, every indexed target is validated.
    """
    from harness.macros.index import macro_input_digest
    from harness.types.inputs import type_input_digest

    from harness.domain.manifests import load_target_manifests
    from harness.domain.repository_layout import (
        SnapshotBinaryError,
        load_repository_layout,
    )
    from harness.analysis.index_snapshot import snapshot_for

    try:
        validate_structure(connection)
        # Canonical registered-input traversal owns containment for both open
        # modes; full validation must never maintain a weaker parallel list.
        repository = load_repository_layout(root)
        loaded = manifests
        if loaded is None:
            loaded = (
                repository.manifests
                if manifest_loader is None or manifest_loader is load_target_manifests
                else manifest_loader(root)
            )
        if set(loaded) != set(repository.manifests):
            raise ValueError("stale reverse index target coverage; run just index")
        scope = _scoped_targets(targets, loaded)
        for target, manifest in loaded.items():
            if scope is not None and target not in scope:
                continue
            if manifest != repository.manifests[target]:
                raise ValueError(
                    f"stale reverse index manifest for {target}; run just index"
                )
            _repository_input(
                repository.files.root, Path(target_manifest_relative(target))
            )
            _repository_input(repository.files.root, Path(manifest.binary))
            _repository_input(repository.files.root, Path(manifest.splat))
            for claim in (
                *manifest.sources,
                *manifest.support_sources,
                *manifest.headers,
                manifest.psyq_source,
            ):
                if claim:
                    _repository_input(repository.files.root, Path(claim))
        seen: set[str] = set()
        indexed = connection.execute(
            "SELECT id, binary, binary_sha256, snapshot, snapshot_sha256 FROM targets"
        )
        for (
            target,
            binary_name,
            binary_digest,
            snapshot_name,
            snapshot_digest,
        ) in indexed:
            seen.add(target)
            if scope is not None and target not in scope:
                continue
            binary = _repository_input(repository.files.root, Path(binary_name))
            _repository_input(repository.files.root, Path(snapshot_name))
            if repository.files.digest(root / binary_name) != binary_digest:
                raise ValueError(
                    f"stale reverse index binary for {target}; run just index"
                )
            if repository.files.digest(root / snapshot_name) != snapshot_digest:
                raise ValueError(
                    f"stale reverse index snapshot for {target}; run just index"
                )
            snapshot_for(
                root,
                target,
                binary,
                manifest=loaded[target],
                manifests=loaded,
                binary_sha256=binary_digest,
                layout=repository.splats[target],
                files=repository.files,
            )
            _validate_selected_maps(
                connection, target, repository.selected_map_rows[target]
            )
            _validate_source_inputs(
                connection, target, repository.source_input_rows[target]
            )
            inputs = connection.execute(
                "SELECT source_path, sha256, input_kind FROM type_input_fingerprints WHERE target_id = ? ORDER BY source_path",
                (target,),
            ).fetchall()
            expected_inputs = list(repository.type_input_rows[target])
            digest = connection.execute(
                "SELECT value FROM metadata WHERE key = ?", (f"type_inputs:{target}",)
            ).fetchone()
            if (
                [tuple(row) for row in inputs] != expected_inputs
                or digest is None
                or digest[0] != type_input_digest(expected_inputs)
            ):
                raise ValueError(
                    f"stale reverse index type inputs for {target}; run just index"
                )
            macros = connection.execute(
                "SELECT source_path, sha256, input_kind, owner_target "
                "FROM macro_input_fingerprints WHERE target_id = ? "
                "ORDER BY source_path, sha256, input_kind, owner_target",
                (target,),
            ).fetchall()
            expected_macros = list(repository.macro_input_rows[target])
            macro_digest = connection.execute(
                "SELECT value FROM metadata WHERE key = ?", (f"macro_inputs:{target}",)
            ).fetchone()
            if (
                [tuple(row) for row in macros] != expected_macros
                or macro_digest is None
                or macro_digest[0] != macro_input_digest(expected_macros)
            ):
                raise ValueError(
                    f"stale reverse index macro inputs for {target}; run just index"
                )
        if scope is None:
            if seen != set(loaded):
                raise ValueError("stale reverse index target coverage; run just index")
        elif not scope <= seen:
            raise ValueError("stale reverse index target coverage; run just index")
    except (sqlite3.DatabaseError, ValueError, KeyError) as exc:
        if isinstance(exc, SnapshotBinaryError):
            raise ValueError(
                f"stale reverse index binary for {exc.target}; run just index"
            ) from exc
        if isinstance(exc, InputBoundaryError):
            raise ValueError(f"repository input escapes root: {exc.path}") from exc
        if isinstance(exc, ValueError):
            raise
        raise ValueError("invalid reverse index; run just index") from exc


def validate_candidate_index(
    path: Path,
    expected_targets: set[str],
    *,
    root: Path | None,
    layout_repository=None,
) -> None:
    """Reject an incomplete or corrupt candidate before atomic publication."""
    connection = open_reader(path)
    try:
        integrity = connection.execute("PRAGMA integrity_check").fetchone()
        if integrity != ("ok",):
            raise ValueError(f"reverse index integrity check failed: {integrity}")
        foreign_keys = connection.execute("PRAGMA foreign_key_check").fetchall()
        if foreign_keys:
            raise ValueError(f"reverse index foreign key check failed: {foreign_keys}")
        if layout_repository is None or root is None:
            validate_structure(connection)
        else:
            from harness.domain.repository_layout import load_repository_layout

            live = load_repository_layout(root)
            captured = layout_repository.files
            if (
                captured.root != live.files.root
                or captured.canonical_paths != live.files.canonical_paths
                or captured.digests != live.files.digests
                or captured.absent_paths != live.files.absent_paths
                or layout_repository.manifests != live.manifests
            ):
                raise ValueError(
                    "repository inputs changed during reverse index rebuild"
                )
            validate_status_index(connection, root, repository=live)
        actual_targets = {
            row[0] for row in connection.execute("SELECT id FROM targets")
        }
        if actual_targets != expected_targets:
            raise ValueError(
                "reverse index target coverage failed: "
                f"missing={sorted(expected_targets - actual_targets)} "
                f"extra={sorted(actual_targets - expected_targets)}"
            )
    except sqlite3.Error as error:
        raise ValueError("reverse index schema validation failed") from error
    finally:
        connection.close()
