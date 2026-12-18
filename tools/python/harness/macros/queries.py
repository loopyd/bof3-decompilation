"""Provenance-rich reverse-index macro query payloads."""

from __future__ import annotations

import json
from typing import Any


def _decoded(row: Any) -> dict[str, Any]:
    result = dict(row)
    for key in (
        "parameters",
        "conditional_context",
        "definition_conditions",
        "restrictions",
    ):
        if key in result:
            result[key] = json.loads(result[key])
    return result


def macros_payload(
    repository,
    *,
    target: str | None,
    pattern: str | None,
    classification: str | None,
    limit: int,
    definition_ids: list[str] | None = None,
) -> list[dict[str, Any]]:
    rows = repository.query_macros(
        target=target,
        pattern=pattern,
        classification=classification,
        limit=limit,
        definition_ids=definition_ids,
    )
    return [_decoded(row) for row in rows]


def macros_in_files(repository, files: list[tuple[str, str]]) -> list[dict[str, Any]]:
    """Load the definitions declared in exactly these owner/path pairs."""
    return [_decoded(row) for row in repository.macros_in_files_rows(files)]


def macro_uses_in_files(
    repository, files: list[tuple[str, str]]
) -> list[dict[str, Any]]:
    """Load the definition-body references written in exactly these files."""
    return [_decoded(row) for row in repository.macro_uses_in_files_rows(files)]


def macro_uses_payload(
    repository,
    *,
    target: str | None,
    pattern: str | None,
    limit: int,
    function_ids: list[str] | None = None,
    definition_ids: list[str] | None = None,
    generated: bool | None = None,
) -> list[dict[str, Any]]:
    rows = repository.query_macro_uses(
        target=target,
        pattern=pattern,
        limit=limit,
        function_ids=function_ids,
        definition_ids=definition_ids,
        generated=generated,
    )
    return [_decoded(row) for row in rows]


__all__ = [
    "macro_uses_in_files",
    "macro_uses_payload",
    "macros_in_files",
    "macros_payload",
]
