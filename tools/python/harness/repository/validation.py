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
    from ..domain.repository_layout import RepositoryLayout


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
        quick_check = connection.execute(f'PRAGMA quick_check("{table}")').fetchone()
        if quick_check is None or quick_check[0] != "ok":
            raise ValueError(f"reverse index integrity check failed: {quick_check}")
        if connection.execute(f'PRAGMA foreign_key_check("{table}")').fetchone():
            raise ValueError("reverse index foreign key check failed")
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


class StaleNamingSources(ValueError):
    def __init__(self, repository: RepositoryLayout, target: str):
        super().__init__(
            f"stale reverse index source fingerprints for {target}; run just index"
        )
        self.repository = repository
        self.target = target


def _validate_fingerprints(
    connection, repository, targets: Sequence[str], *, naming_target: str | None = None
) -> None:
    from harness.macros.index import macro_input_digest
    from harness.types.inputs import type_input_digest

    prior_sources = {}
    projections = (
        (
            "selected_map_fingerprints",
            "source_path, sha256",
            repository.selected_map_rows,
            "selected symbol maps",
        ),
        (
            "source_fingerprints",
            "source_path, sha256",
            repository.source_input_rows,
            "source fingerprints",
        ),
        (
            "type_input_fingerprints",
            "source_path, sha256, input_kind",
            repository.type_input_rows,
            "type inputs",
        ),
        (
            "macro_input_fingerprints",
            "source_path, sha256, input_kind, owner_target",
            repository.macro_input_rows,
            "macro inputs",
        ),
    )
    for start in range(0, len(targets), 128):
        group = targets[start : start + 128]
        params = ",".join("?" for _ in group)
        keys = [
            f"{kind}_inputs:{target}" for target in group for kind in ("type", "macro")
        ]
        metadata = dict(
            connection.execute(
                f"SELECT key, value FROM metadata WHERE key IN ({params},{params})",
                keys,
            )
        )
        for table, columns, expected, label in projections:
            rows = {target: [] for target in group}
            order = columns if table == "macro_input_fingerprints" else "source_path"
            for row in connection.execute(
                f"SELECT target_id, {columns} FROM {table} WHERE target_id IN ({params}) ORDER BY target_id, {order}",
                group,
            ):
                rows[row[0]].append(tuple(row[1:]))
            for target in group:
                values = list(expected[target])
                if target == naming_target:
                    if table == "source_fingerprints":
                        current = dict(values)
                        authored = set(repository.manifests[target].sources)
                        prior_sources = {
                            path: digest
                            for path, digest in rows[target]
                            if path in authored
                            and path.endswith(".c")
                            and current.get(path) != digest
                        }
                    if prior_sources and table != "selected_map_fingerprints":
                        values = [
                            (path, prior_sources.get(path, digest), *rest)
                            for path, digest, *rest in values
                        ]
                if table == "type_input_fingerprints":
                    valid = metadata.get(f"type_inputs:{target}") == type_input_digest(
                        values
                    )
                elif table == "macro_input_fingerprints":
                    valid = metadata.get(
                        f"macro_inputs:{target}"
                    ) == macro_input_digest(values)
                else:
                    values = sorted(tuple(row) for row in values)
                    valid = True
                if not valid or rows[target] != values:
                    raise ValueError(
                        f"stale reverse index {label} for {target}; run just index"
                    )
    if prior_sources:
        raise StaleNamingSources(repository, naming_target)


def _validated_layout(
    connection: sqlite3.Connection, root: Path, targets: Sequence[str] | None
):
    from concurrent.futures import ThreadPoolExecutor
    from harness.domain.repository_layout import load_repository_layout

    with ThreadPoolExecutor(max_workers=1) as worker:
        scope = None if targets is None else frozenset(targets)
        capture = worker.submit(load_repository_layout, root, targets=scope)
        validate_structure(connection)
        return capture.result()


def validate_status_index(
    connection: sqlite3.Connection,
    root: Path,
    *,
    repository=None,
    targets: Sequence[str] | None = None,
) -> None:
    """Validate status against the same repository-derived facts as connect()."""
    _require_connection(connection)
    from harness.domain.repository_layout import SnapshotBinaryError
    from harness.analysis.index_snapshot import snapshot_for

    try:
        if repository is None:
            repository = _validated_layout(connection, root, targets)
        else:
            validate_structure(connection)
            if repository.files.root != root.resolve():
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
            return target

        derived = [derive(row) for row in indexed if scope is None or row[0] in scope]
        _validate_fingerprints(connection, repository, derived)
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
    naming_projection: bool = False,
) -> RepositoryLayout:
    """Validate index structure and the input fingerprints in scope.

    ``targets`` limits the per-target work to the named targets, which is what a
    target-scoped command reads. Omitted, every indexed target is validated.
    """
    from harness.domain.manifests import load_target_manifests
    from harness.domain.repository_layout import SnapshotBinaryError
    from harness.analysis.index_snapshot import snapshot_for

    try:
        repository = _validated_layout(connection, root, targets)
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
        if scope is None:
            if seen != set(loaded):
                raise ValueError("stale reverse index target coverage; run just index")
        elif not scope <= seen:
            raise ValueError("stale reverse index target coverage; run just index")
        _validate_fingerprints(
            connection,
            repository,
            sorted(seen if scope is None else seen & scope),
            naming_target=next(iter(scope))
            if naming_projection and scope and len(scope) == 1
            else None,
        )
        return repository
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


def require_stable_layout(
    root: Path,
    layout_repository: RepositoryLayout,
    *,
    targets: frozenset[str] | None = None,
) -> RepositoryLayout:
    from harness.domain.repository_layout import load_repository_layout

    live = load_repository_layout(root, targets=targets)
    captured = layout_repository.files
    if (
        captured.root != live.files.root
        or captured.canonical_paths != live.files.canonical_paths
        or captured.digests != live.files.digests
        or captured.absent_paths != live.files.absent_paths
        or layout_repository.manifests != live.manifests
    ):
        raise ValueError("repository inputs changed during reverse index rebuild")
    return live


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
            live = require_stable_layout(root, layout_repository)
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
