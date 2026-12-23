"""Combined PsyQ SDK symbol map.

One authored line per SDK symbol lists every ``target@address`` location where
that symbol was verified: the resident executable that ships it and any overlay
that carries its own copy. Splat and the generated weak bindings need a single
address per name inside one image, so the projection keeps the target-local copy
when it exists and the resident one otherwise.
"""

from __future__ import annotations

from harness.common.models import HarnessRecord, dataclass
from functools import lru_cache
from pathlib import Path
from typing import Any, Mapping
import re

from harness.common.paths import SDK_MAP_RELATIVE

from .ids import normalize_target_id
from .symbols import MapSymbol

_TARGET = r"[A-Za-z0-9_.-]+(?:/[A-Za-z0-9_.-]+)+"
_ENTRY = re.compile(r"^\s*(?P<name>[A-Za-z_][A-Za-z0-9_]*)\s*=\s*(?P<groups>\S.*?)\s*$")
_GROUP = re.compile(rf"(?P<target>{_TARGET})@(?P<address>0x[0-9A-Fa-f]{{1,8}})")


@dataclass(frozen=True, order=True)
class SdkSymbol(HarnessRecord):
    """One verified SDK symbol location: a name, the target, and its address."""

    name: str
    target: str
    address: int


def sdk_map_path(root: Path) -> Path:
    return root / SDK_MAP_RELATIVE


def space_target(
    space: str,
    manifests: Mapping[str, Any],
    *,
    symbols: list[SdkSymbol] | None = None,
) -> str:
    matches = sorted(
        manifest.id.value
        for manifest in manifests.values()
        if manifest.kind == "executable" and manifest.psyq_space == space
    )
    if symbols:
        referenced = {symbol.target for symbol in symbols}
        present = [target for target in matches if target in referenced]
        if len(present) == 1:
            return present[0]
        if len(present) > 1:
            raise ValueError(f"ambiguous psyq space: {space}: {', '.join(present)}")
        inferred = sorted(
            target
            for target in referenced
            if normalize_target_id(target).kind == "executable"
        )
        if len(inferred) == 1:
            return inferred[0]
        if len(inferred) > 1:
            raise ValueError(f"ambiguous psyq space: {space}: {', '.join(inferred)}")
    if not matches:
        raise ValueError(f"unsupported psyq space: {space}")
    if len(matches) > 1:
        raise ValueError(f"ambiguous psyq space: {space}: {', '.join(matches)}")
    return matches[0]


def parse_sdk_map(
    text: str, *, source: str = "sdk map", base: Path | None = None
) -> list[SdkSymbol]:
    """Parse the combined map, rejecting a name that repeats a target."""
    return list(_parse_locations(text, source))


@lru_cache(maxsize=4)
def _parse_locations(text: str, source: str) -> tuple[SdkSymbol, ...]:
    symbols: list[SdkSymbol] = []
    seen: set[tuple[str, str]] = set()
    for number, line in enumerate(text.splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        entry = _ENTRY.match(line)
        if entry is None:
            raise ValueError(f"{source}:{number}: invalid SDK symbol line")
        name = entry.group("name")
        groups = _GROUP.findall(entry.group("groups"))
        remainder = _GROUP.sub("", entry.group("groups")).replace(",", "").strip()
        if not groups or remainder:
            raise ValueError(f"{source}:{number}: invalid SDK symbol locations")
        for target, address in groups:
            if (name, target) in seen:
                raise ValueError(
                    f"{source}:{number}: duplicate location for {name} in {target}"
                )
            seen.add((name, target))
            symbols.append(SdkSymbol(name, target, int(address, 16)))
    return tuple(symbols)


def format_sdk_map(symbols: list[SdkSymbol]) -> str:
    """Render one line per name, with its locations sorted by target and address."""
    grouped: dict[str, list[SdkSymbol]] = {}
    for symbol in symbols:
        grouped.setdefault(symbol.name, []).append(symbol)
    lines = []
    for name in sorted(grouped):
        locations = sorted(grouped[name], key=lambda row: (row.target, row.address))
        lines.append(
            name
            + " = "
            + ", ".join(f"{row.target}@0x{row.address:08X}" for row in locations)
        )
    return "\n".join(lines) + "\n"


def load_sdk_map(path: Path, *, read_file=None) -> list[SdkSymbol]:
    """Parse present bytes and preserve absent lookups for guarded callers."""
    if read_file is not None:
        content = read_file(path)
        return (
            []
            if content is None
            else parse_sdk_map(content.decode("utf-8"), source=str(path))
        )
    if not path.is_file():
        return []
    return parse_sdk_map(path.read_text(encoding="utf-8"), source=str(path))


def write_sdk_map(path: Path, symbols: list[SdkSymbol]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(format_sdk_map(symbols), encoding="utf-8")


def project_addresses(
    symbols: list[SdkSymbol],
    *,
    target: str,
    space: str,
    manifests: Mapping[str, Any],
) -> frozenset[int]:
    """Addresses the combined map assigns inside one target's image."""
    return frozenset(
        row.address
        for row in project_symbols(
            symbols, target=target, space=space, manifests=manifests
        )
    )


@lru_cache(maxsize=4096)
def _projected_symbol(address: int, name: str) -> MapSymbol:
    return MapSymbol(address, name)


def project_symbols(
    symbols: list[SdkSymbol],
    *,
    target: str,
    space: str,
    manifests: Mapping[str, Any],
) -> list[MapSymbol]:
    """Return one address per name for the image Splat or bindings describe.

    A name's target-local copy wins, so an overlay naming its own PsyQ copy does
    not collide with the resident executable's copy of the same routine.
    """
    if not symbols:
        return []
    resident = space_target(space, manifests, symbols=symbols)
    chosen: dict[str, int] = {}
    for symbol in symbols:
        if symbol.target == target:
            chosen[symbol.name] = symbol.address
        elif symbol.target == resident and symbol.name not in chosen:
            chosen[symbol.name] = symbol.address
    return [_projected_symbol(address, name) for name, address in sorted(chosen.items())]
