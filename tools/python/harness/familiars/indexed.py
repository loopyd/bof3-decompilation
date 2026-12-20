"""Relationship projections over an analysis-owner-validated index connection."""

from __future__ import annotations

from harness.common.models import HarnessRecord, dataclass

from harness.domain.ids import parse_function_id


@dataclass(frozen=True, slots=True)
class IndexedCall(HarnessRecord):
    caller: str
    callee: str | None
    callsite: int
    destination_address: int | None
    provenance: str


def outgoing_calls(repository, selectors: list[str]):
    """Project outgoing resolved and unresolved edges in bounded batches."""
    for row in repository.outgoing_call_rows(selectors):
        callee = row["callee"]
        yield IndexedCall(
            row["caller"],
            callee,
            row["callsite"],
            parse_function_id(callee).address if callee else row["target_address"],
            row["kind"],
        )


def indexed_calls(
    repository, selector: str, *, incoming: bool = True
) -> tuple[IndexedCall, ...]:
    """Keep snapshot-resolved and unresolved calls distinct. No residency inference."""
    found = [
        IndexedCall(caller, callee, site, parse_function_id(callee).address, "snapshot")
        for caller, callee, site in repository.call_edges_for(
            selector, incoming=incoming
        )
    ]
    found.extend(
        IndexedCall(selector, None, site, address, kind)
        for address, site, kind in repository.unresolved_edges_for(selector)
    )
    return tuple(
        sorted(found, key=lambda row: (row.caller, row.callsite, row.callee or ""))
    )
