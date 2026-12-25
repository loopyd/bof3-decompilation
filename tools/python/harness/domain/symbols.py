"""Canonical target-local symbol maps and generated weak bindings.

Maps contain ``name = 0xADDRESS;`` definitions and same-map ``name = target;`` aliases.
This module is the single parser so command-line tools, Rizin replay, C context,
and link bindings cannot each grow a subtly different spelling rule.
"""

from __future__ import annotations

from harness.common.paths import (
    TARGETS_ROOT,
    TARGET_SYMBOLS_NAME,
)

from harness.common.models import HarnessRecord, dataclass
from harness.repository.memory import InMemoryCache
from collections.abc import Callable, Mapping
from pathlib import Path
from functools import cached_property
import hashlib
import re
import stat
from typing import TYPE_CHECKING

if TYPE_CHECKING:
    from .manifests import TargetManifest

_ENTRY = re.compile(
    r"^\s*(?P<name>[A-Za-z_][A-Za-z0-9_]*)\s*=\s*"
    r"(?P<address>0x[0-9A-Fa-f]{1,8})\s*;\s*(?://.*)?$"
)
# An alias binds a second name to a symbol already defined in the SAME map, so a cell
# that is read at two widths (for example a byte flag also stored as a word) can be
# named twice without claiming its address a second time. Linker bindings retain
# aliases; the Splat adapter passes only address owners to its external symbol reader.
#: Splat symbol types this harness models; mirrors splat's own accepted set.
SYMBOL_TYPES = frozenset({"func", "jtbl", "jtbl_label", "label"})

_ALIAS = re.compile(
    r"^\s*(?P<name>[A-Za-z_][A-Za-z0-9_]*)\s*=\s*"
    r"(?P<target>[A-Za-z_][A-Za-z0-9_]*)\s*;\s*(?://.*)?$"
)
_RAW_FUNCTION = re.compile(r"^func_[0-9A-F]{8}$")
_RAW_DATA = re.compile(r"^(?:D|DAT)_[0-9A-F]{8}$")
_ENCODED_ADDRESS = re.compile(r"(?:func|D)_([0-9a-fA-F]{8})")


def resolve_address_symbol(name: str) -> int | None:
    """Resolve an exact ordinary address-encoding label without reading bindings."""
    match = _ENCODED_ADDRESS.fullmatch(name)
    return None if match is None else int(match.group(1), 16)


@dataclass(frozen=True, order=True)
class MapSymbol(HarnessRecord):
    address: int
    name: str
    # Non-empty only for an alias row (``name = target;``): the name of the base
    # symbol this row shares an address with.  Aliases never claim the address.
    alias_of: str = ""
    # Splat symbol type from the row's ``// type:X`` attribute. ``jtbl`` marks a
    # jump table embedded in code, ``label``/``jtbl_label`` a branch or table label;
    # empty is an ordinary symbol.
    symbol_type: str = ""

    @property
    def is_alias(self) -> bool:
        return bool(self.alias_of)

    @cached_property
    def canonical_name(self) -> str:
        if self.name.startswith("DAT_"):
            return "D_" + self.name[4:].upper()
        if self.name.startswith("D_"):
            return "D_" + self.name[2:].upper()
        if self.name.startswith("func_"):
            return "func_" + self.name[5:].upper()
        return self.name

    @property
    def is_raw(self) -> bool:
        name = self.canonical_name
        return bool(_RAW_FUNCTION.fullmatch(name) or _RAW_DATA.fullmatch(name))


def parse_map(
    text: str, *, source: str = "map", canonicalize: bool = True
) -> list[MapSymbol]:
    """Parse one Splat map and reject malformed, ambiguous entries."""

    result: list[MapSymbol] = []
    aliases: list[tuple[str, str, int]] = []
    for line_number, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if not stripped or stripped.startswith("//") or stripped.startswith("#"):
            continue
        match = _ENTRY.match(line)
        if match is not None:
            symbol_type = ""
            comment = line[line.find("//") :] if "//" in line else ""
            for attribute in comment[2:].split():
                key, _, value = attribute.partition(":")
                if key == "type" and value:
                    if value not in SYMBOL_TYPES:
                        raise ValueError(
                            f"{source}:{line_number}: unknown symbol type: {value}"
                        )
                    symbol_type = value
            result.append(
                MapSymbol(
                    int(match.group("address"), 16),
                    match.group("name"),
                    symbol_type=symbol_type,
                )
            )
            continue
        alias = _ALIAS.match(line)
        if alias is not None:
            aliases.append((alias.group("name"), alias.group("target"), line_number))
            continue
        raise ValueError(
            f"{source}:{line_number}: expected 'name = 0xADDRESS;' or 'name = target;'"
        )
    by_name = {row.name: row for row in result}
    for name, target, line_number in aliases:
        base = by_name.get(target)
        if base is None:
            raise ValueError(
                f"{source}:{line_number}: alias target is not defined in this map: {target}"
            )
        if base.is_alias:
            raise ValueError(
                f"{source}:{line_number}: alias chains are not supported: {target}"
            )
        result.append(MapSymbol(base.address, name, base.name))
    validate_symbols(result, source=source)
    if not canonicalize:
        return sorted(result)
    return sorted(
        (
            MapSymbol(row.address, row.canonical_name, row.alias_of, row.symbol_type)
            for row in result
        )
    )


def validate_symbols(symbols: list[MapSymbol], *, source: str = "map") -> None:
    names: dict[str, MapSymbol] = {}
    folded: dict[str, MapSymbol] = {}
    addresses: dict[int, MapSymbol] = {}
    for symbol in symbols:
        name = symbol.canonical_name
        if name in names:
            raise ValueError(f"{source}: duplicate symbol name: {name}")
        if name.casefold() in folded:
            other = folded[name.casefold()]
            raise ValueError(f"{source}: case-only collision: {other.name} and {name}")
        if not symbol.is_alias:
            if (
                symbol.address in addresses
                and addresses[symbol.address].canonical_name != name
            ):
                other = addresses[symbol.address]
                raise ValueError(
                    f"{source}: address collision 0x{symbol.address:08X}: "
                    f"{other.name} and {name}"
                )
            addresses.setdefault(symbol.address, symbol)
        names[name] = symbol
        folded[name.casefold()] = symbol


_MAP_CACHE: InMemoryCache[Path, tuple[MapSymbol, ...]] = InMemoryCache(
    "repository.symbol_maps", maxsize=4096
)


def load_map(
    path: Path, *, read_file: Callable[[Path], bytes | None] | None = None
) -> list[MapSymbol]:
    if read_file is not None:
        content = read_file(path)
        if content is None:
            return []
        return list(
            _MAP_CACHE.get_or_load(
                path,
                lambda: tuple(parse_map(content.decode("utf-8"), source=str(path))),
                fingerprint=hashlib.sha256(content).digest(),
            )
        )
    try:
        status = path.stat()
    except FileNotFoundError:
        return []
    if not stat.S_ISREG(status.st_mode):
        raise ValueError(f"not a regular symbol map: {path}")
    stamp = (
        status.st_dev,
        status.st_ino,
        status.st_size,
        status.st_mtime_ns,
        status.st_ctime_ns,
    )

    def parse() -> tuple[MapSymbol, ...]:
        text = path.read_text(encoding="utf-8")
        after = path.stat()
        if (
            after.st_dev,
            after.st_ino,
            after.st_size,
            after.st_mtime_ns,
            after.st_ctime_ns,
        ) != stamp:
            raise ValueError(f"symbol map changed during read: {path}")
        return tuple(parse_map(text, source=str(path)))

    return list(_MAP_CACHE.get_or_load(path, parse, fingerprint=stamp))


def format_map(symbols: list[MapSymbol]) -> str:
    validate_symbols(symbols)
    return "".join(
        (
            f"{symbol.canonical_name} = {symbol.alias_of};\n"
            if symbol.is_alias
            else (
                f"{symbol.canonical_name} = 0x{symbol.address:08X}; "
                f"// type:{symbol.symbol_type}\n"
                if symbol.symbol_type
                else f"{symbol.canonical_name} = 0x{symbol.address:08X};\n"
            )
        )
        for symbol in sorted(symbols)
    )


def map_path(root: Path, target: str) -> Path:
    return root / TARGETS_ROOT / target / TARGET_SYMBOLS_NAME


def name_terms(name: str) -> set[str]:
    """Split one camelCase symbol name into its case-boundary terms."""
    return {
        term.lower()
        for term in re.findall(r"[A-Z]+(?=[A-Z][a-z]|$)|[A-Z]?[a-z]+|[0-9]+", name)
    }


def shared_map_path(root: Path) -> Path:
    return root / TARGETS_ROOT / "shared" / TARGET_SYMBOLS_NAME


def load_target_symbols(
    root: Path,
    target: str,
    *,
    psyq_space: str | None = None,
    read_file: Callable[[Path], bytes | None] | None = None,
    manifests: Mapping[str, TargetManifest] | None = None,
) -> list[MapSymbol]:
    """Compose shared base + PSX SDK (projected for this target) + local symbols.

    Local wins on conflict; reviewed curated-delta overrides are appended last
    as weak aliases of their composed address owners. Bulk callers pass the
    already-loaded PsyQ space.
    """
    from ..domain.manifests import load_target_manifests

    if manifests is None:
        manifests = load_target_manifests(root)
    if psyq_space is None:
        psyq_space = manifests[target].psyq_space if target in manifests else "slus"
    space = psyq_space
    shared = load_map(shared_map_path(root), read_file=read_file)
    from .sdk_map import load_sdk_map, project_symbols, sdk_map_path

    sdk = project_symbols(
        load_sdk_map(sdk_map_path(root), read_file=read_file),
        target=target,
        space=space,
        manifests=manifests,
    )
    local = load_map(map_path(root, target), read_file=read_file)
    # Compose by NAME, not by address: one address may legitimately carry more than one
    # name (a base symbol plus its same-map aliases), and collapsing by address would
    # silently drop every name but one, leaving the dropped name unbound at link time.
    # Later groups still win for the same name, so local > SDK > shared precedence holds.
    by_name: dict[str, MapSymbol] = {s.canonical_name: s for s in shared}
    for group in (sdk, local):
        for symbol in group:
            by_name[symbol.canonical_name] = symbol
    return sorted(by_name.values())


def write_map(path: Path, symbols: list[MapSymbol]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(format_map(symbols), encoding="utf-8")


def weak_bindings_c(symbols: list[MapSymbol]) -> str:
    """Render disposable bindings; normal C definitions override these symbols."""

    validate_symbols(symbols)
    lines = [
        "/* Generated by bin/harness source symbols; do not edit. */",
        '#include "bof3/symbols.h"',
        "",
    ]
    lines.extend(
        f"WEAK_SYMBOL_AT({symbol.canonical_name}, 0x{symbol.address:08X});"
        for symbol in sorted(symbols)
    )
    return "\n".join(lines) + "\n"


# ── weak-address binding parsing (WEAK_SYMBOL_AT) ──────────────

_WEAK_SYMBOL_RE = re.compile(r"WEAK_SYMBOL_AT\((\w+),\s*(0x[0-9a-fA-F]+)\)")


def parse_weak_symbol_bindings(text: str) -> dict[str, int]:
    """Parse target-local weak address bindings and reject conflicts."""

    bindings: dict[str, int] = {}
    for match in _WEAK_SYMBOL_RE.finditer(text):
        name = match.group(1)
        address = int(match.group(2), 16)
        previous = bindings.get(name)
        if previous is not None and previous != address:
            raise ValueError(
                f"conflicting weak bindings for {name}: {previous:#x} and {address:#x}"
            )
        bindings[name] = address
    return bindings


def load_weak_symbol_bindings(path: Path) -> dict[str, int]:
    if not path.is_file():
        return {}

    bindings: dict[str, int] = {}
    sources = [path, *sorted((path.parent / "symbols").glob("*.c"))]
    for source in sources:
        for name, address in parse_weak_symbol_bindings(
            source.read_text(encoding="utf-8")
        ).items():
            previous = bindings.get(name)
            if previous is not None and previous != address:
                raise ValueError(
                    f"conflicting weak bindings for {name}: "
                    f"{previous:#x} and {address:#x}"
                )
            bindings[name] = address
    return bindings


def load_target_bindings(
    root: Path,
    manifest: TargetManifest,
    *,
    read_file: Callable[[Path], bytes | None] | None = None,
    manifests: Mapping[str, TargetManifest] | None = None,
) -> dict[str, int]:
    """Compose target maps and all claimed hand-maintained weak bindings."""
    bindings = {
        symbol.canonical_name: symbol.address
        for symbol in load_target_symbols(
            root,
            manifest.id.value,
            psyq_space=manifest.psyq_space,
            read_file=read_file,
            manifests=manifests,
        )
    }
    for claimed in manifest.support_sources:
        if Path(claimed).suffix != ".c" or claimed == manifest.psyq_source:
            continue
        path = root / claimed
        content = path.read_bytes() if read_file is None else read_file(path)
        if content is None:
            raise FileNotFoundError(f"missing claimed binding source: {claimed}")
        for name, address in parse_weak_symbol_bindings(
            content.decode("utf-8")
        ).items():
            previous = bindings.setdefault(name, address)
            if previous != address:
                raise ValueError(
                    f"conflicting target binding for {name} in {claimed}: "
                    f"0x{previous:08X} and 0x{address:08X}"
                )
    return bindings
