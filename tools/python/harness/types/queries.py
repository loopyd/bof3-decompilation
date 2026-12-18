"""Provenance-rich reverse-index type query payloads."""

from __future__ import annotations

import json
from typing import Any

from harness.types.representation import (
    resolve_field_declaration,
    resolve_identity_declaration,
)


def types_payload(
    repository,
    *,
    target: str | None,
    pattern: str | None,
    untyped: bool,
    limit: int,
    detail: str = "full",
    names: list[str] | None = None,
) -> list[dict[str, Any]]:
    rows = repository.query_type_declarations(
        names=names,
        target=target,
        pattern=pattern,
        untyped=untyped,
        limit=limit,
    )
    representations: dict[str, str] = {}
    field_owners = {}
    for row in rows:
        representation = resolve_identity_declaration(
            repository, row["id"], identities=representations
        )
        row["representation_id"] = representation
        row["byte_size"] = repository.declaration_byte_size(representation)
        field_owner = resolve_field_declaration(
            repository, row["id"], identities=representations
        )
        field_owners[row["id"]] = field_owner
        row["field_count"] = repository.field_count(field_owner)
    if detail != "full":
        keys = (
            "id",
            "target_id",
            "name",
            "namespace",
            "complete",
            "alias_target",
            "alias_kind",
            "kind",
            "source_path",
            "provenance",
            "review_status",
            "byte_size",
            "field_count",
            "diagnostic",
        )
        return [
            {
                **{key: row[key] for key in keys},
                "evidence_truncated": True,
                "full_evidence": "rerun with --detail full",
            }
            for row in rows
        ]
    for row in rows:
        row["fields"] = repository.declaration_fields(field_owners[row["id"]])
        row["constraints"] = repository.declaration_constraints(
            row["target_id"], row["id"], representations[row["id"]]
        )
        row["conflicts"] = repository.declaration_conflicts(
            row["target_id"], row["id"], representations[row["id"]]
        )
        row["occurrences"] = repository.declaration_occurrences(row["id"])
    return rows


def type_usages_payload(
    repository,
    *,
    target: str | None,
    pattern: str | None,
    limit: int,
    function_ids: list[str] | None = None,
) -> list[dict[str, Any]]:
    return repository.query_type_usages(
        function_ids=function_ids,
        target=target,
        pattern=pattern,
        limit=limit,
    )


def type_candidates_payload(
    repository,
    *,
    target: str | None,
    status: str | None,
    kind: str | None = None,
    limit: int,
    addresses: list[int] | None = None,
) -> list[dict[str, Any]]:
    result = repository.query_type_candidates(
        addresses=addresses,
        target=target,
        status=status,
        kind=kind,
        limit=limit,
    )
    for row in result:
        row["evidence"] = json.loads(row["evidence"])
    return result
