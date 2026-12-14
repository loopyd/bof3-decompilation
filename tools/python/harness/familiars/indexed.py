"""Relationship projections over an analysis-owner-validated index connection."""

from __future__ import annotations

from dataclasses import dataclass
from sqlite3 import Connection

from harness.domain.ids import parse_function_id


@dataclass(frozen=True, slots=True)
class IndexedCall:
    caller: str
    callee: str | None
    callsite: int
    destination_address: int | None
    provenance: str


def indexed_calls(
    connection: Connection, selector: str, *, incoming: bool = True
) -> tuple[IndexedCall, ...]:
    """Keep snapshot-resolved and unresolved calls distinct. No residency inference."""
    where = "caller = ? OR callee = ?" if incoming else "caller = ?"
    operands = (selector, selector) if incoming else (selector,)
    found = [
        IndexedCall(caller, callee, site, parse_function_id(callee).address, "snapshot")
        for caller, callee, site in connection.execute(
            f"SELECT caller, callee, callsite FROM calls WHERE {where}", operands
        )
    ]
    found.extend(
        IndexedCall(selector, None, site, address, kind)
        for address, site, kind in connection.execute(
            "SELECT target_address, callsite, kind FROM unresolved_calls WHERE caller = ?",
            (selector,),
        )
    )
    return tuple(
        sorted(found, key=lambda row: (row.caller, row.callsite, row.callee or ""))
    )
