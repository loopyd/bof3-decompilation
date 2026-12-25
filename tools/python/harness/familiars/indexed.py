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
    """Project outgoing resolved, cross-target and unresolved edges in bounded batches."""
    for row in repository.outgoing_call_rows(selectors):
        callee = row["callee"]
        yield IndexedCall(
            row["caller"],
            callee,
            row["callsite"],
            parse_function_id(callee).address if callee else row["target_address"],
            row["kind"],
        )
    for caller, callee, site in repository.cross_target_call_rows(selectors):
        yield IndexedCall(
            caller, callee, site, parse_function_id(callee).address, "cross-target"
        )


def indexed_calls(
    repository, selector: str, *, incoming: bool = True
) -> tuple[IndexedCall, ...]:
    """Keep snapshot-resolved, cross-target and unresolved calls distinct."""
    found = [
        IndexedCall(caller, callee, site, parse_function_id(callee).address, "snapshot")
        for caller, callee, site in repository.call_edges_for(
            selector, incoming=incoming
        )
    ]
    found.extend(
        IndexedCall(
            caller, callee, site, parse_function_id(callee).address, "cross-target"
        )
        for caller, callee, site in repository.cross_target_edges_for(
            selector, incoming=incoming
        )
    )
    found.extend(
        IndexedCall(selector, None, site, address, kind)
        for address, site, kind in repository.unresolved_edges_for(selector)
    )
    return tuple(
        sorted(found, key=lambda row: (row.caller, row.callsite, row.callee or ""))
    )


@dataclass(frozen=True, slots=True)
class UnresolvedCallSite(HarnessRecord):
    """An unresolved call site and the external target it leaves for.

    ``external`` names the target whose indexed function address range uniquely
    contains the destination when that target differs from the caller's own.
    It stays ``None`` for calls that remain inside the caller's target and for
    addresses shared by overlapping overlay ranges, which are not guessed.
    """

    caller: str
    address: int
    external: str | None


def unresolved_call_sites(repository) -> tuple[UnresolvedCallSite, ...]:
    """Project unresolved call sites and attribute the ones leaving the target.

    This is the residency inference ``indexed_calls`` deliberately omits: each
    distinct (caller, address) pair is mapped to the single target whose indexed
    function range contains the destination. The call counts as external only
    when that target differs from the caller's; intra-target and ambiguous
    destinations remain unattributed.
    """
    ranges = repository.export_function_address_ranges()
    seen: dict[tuple[str, int], str | None] = {}
    for row in repository.export_unresolved_calls():
        caller, address = row["caller"], row["target_address"]
        if (caller, address) in seen:
            continue
        caller_target = caller[: caller.index("@")]
        contained = [tid for tid, lo, hi in ranges if lo <= address <= hi]
        seen[(caller, address)] = (
            contained[0]
            if len(contained) == 1 and contained[0] != caller_target
            else None
        )
    return tuple(
        UnresolvedCallSite(caller, address, external)
        for (caller, address), external in seen.items()
    )
