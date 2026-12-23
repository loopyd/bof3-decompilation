"""Fresh reverse-index type context for decompiler exporters."""

from __future__ import annotations

from dataclasses import replace
from pathlib import Path

from harness.analysis.index import connect
from harness.domain.c_context import (
    DeclarationScope,
    declaration_statements,
    render_declaration_context,
    scalar_declaration_context,
)
from harness.domain.declarations import build_declaration_occurrences
from harness.types.inputs import SCALAR_HEADER

_BOOTSTRAP_WARNING = (
    "/* WARNING: reverse type index unavailable during explicit bootstrap; "
    "using include/base/types.h only. */\n"
)


def _connect_or_bootstrap(root: Path):
    """Open the registry, falling back only when no usable index exists.

    A schema-valid repository index that fails freshness validation must stay a
    hard error. Tiny bootstrap/test roots may have no index or a placeholder
    file before index setup; those roots receive the explicit scalar fallback.
    """

    bootstrap_root = not (root / ".git").exists()
    try:
        return connect(root)
    except FileNotFoundError:
        if bootstrap_root:
            return None
        raise
    except ValueError:
        if not bootstrap_root:
            raise
        from harness.repository.paths import reverse_index_path as _reverse_index_path

        path = _reverse_index_path(root)
        if path.is_file():
            from harness.repository.type_store import read_metadata_schema

            schema = read_metadata_schema(path)
            if schema is None:
                return None
        raise


def scalar_context_from_connection(repository) -> str:
    """Render shared scalar aliases from the validated registry."""

    rows = repository.shared_scalar_canonicals()
    declarations = list(dict.fromkeys(str(row) for row in rows))
    if not declarations:
        raise ValueError(
            "reverse index has no shared scalar type declarations; run just index"
        )
    return "\n".join(declarations) + "\n"


def type_context_from_connection(repository, target: str, source: str) -> str:
    """Close source dependencies across all explicitly owned registry headers."""

    rows = repository.type_occurrence_rows(target)
    records_by_origin = {}
    scopes = {}
    for canonical, diagnostic, origin, ordinal in rows:
        statements = declaration_statements(canonical)
        group = records_by_origin.setdefault(origin, [])
        if len(statements) != 1 or ordinal != len(group):
            raise ValueError(f"invalid type occurrence sequence: {origin}:{ordinal}")
        if origin not in scopes:
            scopes[origin] = DeclarationScope()
        record = scopes[origin].parse(statements[0])
        group.append(replace(record, diagnostic=diagnostic or record.diagnostic))
    if not records_by_origin:
        raise ValueError(
            f"reverse index has no type declarations for {target}; run just index"
        )
    occurrences = tuple(
        occurrence
        for origin, records in records_by_origin.items()
        for occurrence in build_declaration_occurrences(records, origin=origin)
    )
    return render_declaration_context(occurrences, source)


def _bootstrap_scalar_context(root: Path) -> str:
    return _BOOTSTRAP_WARNING + scalar_declaration_context(
        (root / SCALAR_HEADER).read_text(encoding="utf-8")
    )


def scalar_context(root: Path) -> str:
    """Read fresh registry scalars, or diagnose bootstrap scalar fallback."""

    connection = _connect_or_bootstrap(root)
    if connection is None:
        return _bootstrap_scalar_context(root)
    try:
        return scalar_context_from_connection(connection)
    finally:
        connection.close()


def type_context(root: Path, target: str, source: str) -> str:
    """Read fresh target registry context, or diagnose bootstrap fallback."""

    connection = _connect_or_bootstrap(root)
    if connection is None:
        return _bootstrap_scalar_context(root)
    try:
        return type_context_from_connection(connection, target, source)
    finally:
        connection.close()


__all__ = [
    "scalar_context",
    "scalar_context_from_connection",
    "type_context",
    "type_context_from_connection",
]
