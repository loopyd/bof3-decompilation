"""Classify mapped symbols using target-owned declarations and function evidence."""

from __future__ import annotations

from pathlib import Path

from ..domain.symbols import load_target_symbols


def insert_symbols(
    index,
    root: Path,
    target: str,
    manifest,
    *,
    layout,
    symbols=None,
) -> None:
    globals_ = index.header_global_subjects(target)
    data_spans = [
        (boundary.virtual_start, boundary.virtual_end)
        for boundary in layout.boundaries
        if boundary.kind in {"textbin", "data", "rodata", "bss"}
        and boundary.virtual_end is not None
    ]
    mapped = (
        load_target_symbols(root, target, psyq_space=manifest.psyq_space)
        if symbols is None
        else symbols
    )
    rows = []
    for symbol in mapped:
        # The index keys one name per (target, address). An alias shares its base's
        # address and the base row is inserted independently, so aliases are skipped
        # here; they remain in the map for link-time bindings.
        if symbol.is_alias:
            continue
        declared_global = symbol.canonical_name in globals_
        if symbol.symbol_type in {"jtbl", "jtbl_label", "label"}:
            declared_global = False
        if declared_global and index.symbol_conflict(
            target, symbol.address, symbol.canonical_name
        ):
            raise ValueError(
                f"conflicting function/global symbol: {target}:{symbol.canonical_name}"
            )
        kind = (
            "data"
            if declared_global
            or symbol.canonical_name.startswith("D_")
            or symbol.symbol_type in {"jtbl", "jtbl_label", "label"}
            or any(start <= symbol.address < end for start, end in data_spans)
            else "function"
        )
        rows.append((target, symbol.address, symbol.canonical_name, kind))
    index.insert_symbols(rows)
