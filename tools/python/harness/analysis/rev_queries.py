"""Cross-target reverse-index query payloads (rev-query command surface).

Query definitions live in the repository; the analysis layer composes payloads.
"""

from __future__ import annotations

from typing import Any

from .storage import canonical_storage
from ..familiars.indexed import indexed_calls

from ..domain.ids import FunctionId
from ..domain.layout import parse_splat_layout
from .project import prepare_target


def known_target(repository, target: str) -> bool:
    return repository.known_target(target)


def symbol_at(repository, target: str, address: int) -> tuple[str, str] | None:
    return repository.symbol_at(target, address)


def describe_payload(
    repository,
    function: FunctionId,
    *,
    root: Any,
    manifests: dict[str, Any],
    limit: int,
) -> list[dict[str, Any]]:
    manifest = manifests[function.target.value]
    target_spec = prepare_target(root, function.target.value)
    binary = target_spec.binary
    binary_offset = target_spec.binary_offset
    payload_size = binary.stat().st_size - binary_offset
    offset = function.address - manifest.load_address
    mapped = 0 <= offset < payload_size
    layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
    boundary = layout.find_containing_boundary(function.address)
    symbol = symbol_at(repository, function.target.value, function.address)
    sql_limit = -1 if limit == 0 else limit
    return [
        {
            "target": function.target.value,
            "address": f"0x{function.address:08X}",
            "payload": {
                "contained": mapped,
                "payload_offset": f"0x{offset:X}" if mapped else None,
                "file_offset": f"0x{binary_offset + offset:X}" if mapped else None,
                "remaining_bytes": payload_size - offset if mapped else 0,
            },
            "splat": None
            if boundary is None
            else {
                "kind": boundary.kind,
                "start": f"0x{boundary.virtual_start:08X}",
                "end": None
                if boundary.virtual_end is None
                else f"0x{boundary.virtual_end:08X}",
                "name": boundary.name,
            },
            "symbol": None
            if symbol is None
            else {"name": symbol[0], "kind": symbol[1]},
            "storage": (
                None
                if symbol is None or symbol[1] != "data"
                else canonical_storage(root, function.target.value, function.address)
            ),
            "references": repository.payload_data_references(
                function.target.value, function.address, sql_limit
            ),
        }
    ]


def xrefs_payload(
    repository, function: FunctionId, *, limit: int
) -> list[dict[str, Any]]:
    sql_limit = -1 if limit == 0 else limit
    return repository.payload_xrefs(function.target.value, function.address, sql_limit)


def owner_payload(repository, function: FunctionId) -> list[dict[str, Any]]:
    """Return the exact target-qualified owner selected by generated work."""
    return repository.payload_owner(function.target.value, function.address)


def owners_payload(
    repository, function: FunctionId, *, limit: int
) -> list[dict[str, Any]]:
    sql_limit = -1 if limit == 0 else limit
    return repository.payload_owners(function.target.value, function.address, sql_limit)


def symbols_payload(
    repository, pattern: str | None, *, limit: int
) -> list[dict[str, Any]]:
    sql_limit = -1 if limit == 0 else limit
    return repository.payload_symbols(pattern, sql_limit)


def variables_payload(
    repository, pattern: str | None, *, limit: int
) -> list[dict[str, Any]]:
    sql_limit = -1 if limit == 0 else limit
    return repository.payload_variables(pattern, sql_limit)


def calls_payload(repository, function_id: str, *, limit: int) -> list[dict[str, Any]]:
    edges = indexed_calls(repository, function_id)
    resolved = [
        {
            "caller": edge.caller,
            "callee": edge.callee,
            "callsite": f"0x{edge.callsite:08X}",
        }
        for edge in edges
        if edge.callee is not None
    ]
    return resolved[:limit] if limit else resolved


def status_payload(repository) -> list[dict[str, Any]]:
    return repository.payload_status()


def duplicates_payload(
    repository,
    *,
    target: str | None,
    function: str | None,
    unlifted: bool,
    include_trivial: bool,
) -> list[dict[str, Any]]:
    return repository.payload_duplicates(
        target=target,
        function=function,
        unlifted=unlifted,
        include_trivial=include_trivial,
    )


def analyzer_candidates_payload(
    repository,
    *,
    target: str | None,
    function: str | None,
    unlifted: bool,
) -> list[dict[str, Any]]:
    # Unconfirmed analyzer-equality candidates: (analyzer hash, size)
    # groups that the reviewed identity has not confirmed. Reviewed-
    # range groups are never relabelled here; a group whose members
    # carry a reviewed identity is excluded from this listing.
    return repository.payload_analyzer_candidates(
        target=target, function=function, unlifted=unlifted
    )


__all__ = [
    "analyzer_candidates_payload",
    "calls_payload",
    "describe_payload",
    "duplicates_payload",
    "known_target",
    "owner_payload",
    "owners_payload",
    "status_payload",
    "symbol_at",
    "symbols_payload",
    "variables_payload",
    "xrefs_payload",
]
