"""Bounded original call leads for a selected function's owned bytes."""

from __future__ import annotations

from collections.abc import Mapping

from harness.domain.mips import indirect_call_sites, static_jals


def call_leads(
    data: bytes, address: int, names: Mapping[int, str], *, limit: int
) -> dict:
    """Render static leads without reading another image or inferring its owner."""
    direct = [
        {
            "site": f"0x{site:08X}",
            "target": f"0x{dest:08X}",
            "local_name": names.get(dest),
        }
        for site, dest in static_jals(data, address)
    ]
    indirect = [
        {"site": f"0x{site:08X}", "target": None, "local_name": None}
        for site in indirect_call_sites(data, address)
    ]
    rows = sorted(direct + indirect, key=lambda row: row["site"])
    return {"calls": rows[:limit], "omitted": max(0, len(rows) - limit)}
