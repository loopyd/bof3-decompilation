"""Repository naming-debt inventory and regression gate."""

from __future__ import annotations

from harness.common.paths import (
    shared_symbols_path,
    SYMBOL_NAMING_BASELINE_RELATIVE,
)

from harness.common.models import HarnessRecord, dataclass
import json
from pathlib import Path
import re

from harness.domain.symbols import load_map, map_path
from harness.naming.schema import ADDRESS_RE, size_words, is_raw_name, position_spelling
from harness.domain.layout import parse_asm_directory, parse_splat_layout
import yaml
from harness.domain.manifests import TargetManifest
from harness.domain.splat_evidence import boundary_kind_evidence

_RAW_FUNCTION = re.compile(r"func_(?P<address>[0-9A-F]{8})")
_RAW_DATA = re.compile(r"D_(?P<address>[0-9A-F]{8})(?:_[A-Za-z0-9_]+)?")
_MAP_ROW = re.compile(
    r"^\s*(?P<name>[A-Za-z_][A-Za-z0-9_]*)\s*=\s*(?:0x[0-9A-Fa-f]+|[A-Za-z_]\w*)\s*;",
    re.MULTILINE,
)
# A semantic source filename is camelCase with no other token: no target marker,
# no address suffix and no underscore. Identity lives in the map row, the Splat
# row and the metadata, so an address in the name is debt, not identity.
_SEMANTIC_FILE = re.compile(r"[a-z][A-Za-z0-9]*\.c")


@dataclass(frozen=True)
class NamingDebt(HarnessRecord):
    raw_function_files: frozenset[str]
    invalid_semantic_files: frozenset[str]
    raw_functions: frozenset[str]
    raw_data: frozenset[str]
    # A spelling that claims a position by word or Roman numeral is not a name;
    # it carries no licence at all, so it keeps its own category.
    ordinal_names: frozenset[str] = frozenset()
    size_word_symbols: frozenset[str] = frozenset()
    address_names: frozenset[str] = frozenset()

    def to_rows(self) -> dict[str, list[str]]:
        return {
            "raw_function_files": sorted(self.raw_function_files),
            "invalid_semantic_files": sorted(self.invalid_semantic_files),
            "raw_functions": sorted(self.raw_functions),
            "raw_data": sorted(self.raw_data),
            "ordinal_names": sorted(self.ordinal_names),
            "size_word_symbols": sorted(self.size_word_symbols),
            "address_names": sorted(self.address_names),
        }


def classify_raw_symbol(name: str) -> str | None:
    """Return the naming-debt kind implied by the spelling alone.

    This is only the fallback: a spelling is not a proven storage or function
    boundary.  ``collect_symbol_debt`` overrides it with the target's own Splat
    listing whenever that evidence exists (see ``domain/splat_evidence.py``).
    """
    if _RAW_FUNCTION.fullmatch(name):
        return "function"
    if _RAW_DATA.fullmatch(name):
        return "data"
    return None


def support_files(root: Path, manifests: dict[str, TargetManifest]) -> set[Path]:
    support = {
        root / name
        for manifest in manifests.values()
        for name in manifest.support_sources
    }
    return support.difference(
        root / name for manifest in manifests.values() for name in manifest.sources
    )


def _inventory_paths(
    root: Path, manifests: dict[str, TargetManifest], *, claimed_only: bool
) -> list[Path]:
    paths: set[Path] = set()
    for manifest in manifests.values():
        names = (
            manifest.sources
            if claimed_only
            else (*manifest.sources, *manifest.support_sources)
        )
        paths.update(root / name for name in names if name.endswith(".c"))
        if not claimed_only:
            source_dir = getattr(manifest, "source_dir", None)
            if source_dir:
                directory = root / source_dir
                if directory.is_dir():
                    paths.update(directory.rglob("*.c"))
    return sorted(paths)


def source_file_debt(
    root: Path,
    path: Path,
    manifests: dict[str, TargetManifest],
    *,
    support: set[Path] | None = None,
) -> str | None:
    """Classify one authored C filename using the configured inventory rules."""
    if path.suffix != ".c":
        return None
    if _RAW_FUNCTION.fullmatch(path.stem):
        return "raw_function_file"
    if support is None:
        support = support_files(root, manifests)
    if path not in support and (
        not _SEMANTIC_FILE.fullmatch(path.name)
        or ADDRESS_RE.search(path.stem)
        or position_spelling(path.stem) is not None
        or size_words(path.stem)
    ):
        return "invalid_semantic_file"
    return None


def collect_naming_debt(
    root: Path, manifests: dict[str, TargetManifest], *, claimed_only: bool = False
) -> NamingDebt:
    raw_function_files: set[str] = set()
    invalid_semantic_files: set[str] = set()

    paths = _inventory_paths(root, manifests, claimed_only=claimed_only)
    support = support_files(root, manifests)
    for path in paths:
        if claimed_only and not path.is_file():
            continue
        kind = source_file_debt(root, path, manifests, support=support)
        if kind == "raw_function_file":
            raw_function_files.add(path.relative_to(root).as_posix())
        elif kind == "invalid_semantic_file":
            invalid_semantic_files.add(path.relative_to(root).as_posix())

    raw_functions, raw_data, address_names = collect_symbol_debt(root, manifests)
    ordinal_names = collect_ordinal_debt(root, manifests)
    return NamingDebt(
        frozenset(raw_function_files),
        frozenset(invalid_semantic_files),
        raw_functions,
        raw_data,
        frozenset(ordinal_names),
        frozenset(collect_size_word_debt(root, manifests)),
        address_names,
    )


def shared_symbol_debt(root: Path) -> dict[str, list[str]]:
    """List shared spellings once without inferring a target owner from an address."""
    rows: dict[str, list[str]] = {}
    for symbol in load_map(shared_symbols_path(root)):
        name = symbol.canonical_name
        kind = classify_raw_symbol(name)
        if kind:
            category = (
                "shared_raw_functions" if kind == "function" else "shared_raw_data"
            )
        elif ADDRESS_RE.search(name):
            category = "shared_address_names"
        else:
            continue
        rows.setdefault(category, []).append(f"shared:{name}")
    return {key: sorted(values) for key, values in rows.items()}


def collect_symbol_debt(
    root: Path,
    manifests: dict[str, TargetManifest],
) -> tuple[frozenset[str], frozenset[str], frozenset[str]]:
    """Keep embedded addresses separate from proven function and data debt."""
    address_names: set[str] = set()
    raw_functions: set[str] = set()
    raw_data: set[str] = set()
    for target in sorted(manifests):
        path = map_path(root, target)
        if not path.is_file():
            continue
        splat = root / manifests[target].splat
        asm_directory = parse_asm_directory(root, splat) if splat.is_file() else None
        for match in _MAP_ROW.finditer(path.read_text(encoding="utf-8")):
            name = match.group("name")
            row = f"{target}:{name}"
            kind = classify_raw_symbol(name)
            if kind is None:
                if ADDRESS_RE.search(name):
                    address_names.add(row)
                continue
            # Evidence beats spelling.  A raw row whose own Splat listing proves
            # the other kind is booked under the proven kind, so data ranges stop
            # being routed and counted as function naming debt (and vice versa).
            # The row's wrong spelling is a separate defect corrected by the
            # naming/data owners; this only stops the kind from being inherited
            # from a name that the target's own artifact contradicts.
            proven = (
                boundary_kind_evidence(root, target, name, asm_directory=asm_directory)
                if asm_directory is not None
                else None
            )
            if proven == "data" and kind == "function":
                kind = "data"
            elif proven == "code" and kind == "data":
                kind = "function"
            if kind == "function":
                raw_functions.add(row)
            else:
                raw_data.add(row)

    return frozenset(raw_functions), frozenset(raw_data), frozenset(address_names)


def collect_size_word_debt(
    root: Path, manifests: dict[str, TargetManifest]
) -> set[str]:
    """Inventory width words in map symbols and reviewed layout labels."""
    rows: set[str] = set()
    for target, manifest in sorted(manifests.items()):
        path = map_path(root, target)
        names = (
            {
                match.group("name")
                for match in _MAP_ROW.finditer(path.read_text(encoding="utf-8"))
            }
            if path.is_file()
            else set()
        )
        try:
            layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
        except (OSError, ValueError, yaml.YAMLError):
            layout = None
        if layout is not None:
            names.update(
                boundary.name
                for boundary in layout.boundaries
                if boundary.name and boundary.kind != "bin"
            )
        rows.update(f"{target}:{name}" for name in names if size_words(name))
    shared = shared_symbols_path(root)
    if shared.is_file():
        rows.update(
            f"shared:{match.group('name')}"
            for match in _MAP_ROW.finditer(shared.read_text(encoding="utf-8"))
            if size_words(match.group("name"))
        )
    return rows


def collect_ordinal_debt(root: Path, manifests: dict[str, TargetManifest]) -> set[str]:
    """Collect map spellings that claim a position by word or Roman numeral."""
    rows: set[str] = set()
    for target in sorted(manifests):
        path = map_path(root, target)
        if not path.is_file():
            continue
        for match in _MAP_ROW.finditer(path.read_text(encoding="utf-8")):
            name = match.group("name")
            if is_raw_name(name):
                continue
            if position_spelling(name) is not None:
                rows.add(f"{target}:{name}")
    return rows


def load_naming_baseline(root: Path) -> dict[str, set[str]]:
    path = root / SYMBOL_NAMING_BASELINE_RELATIVE
    if not path.is_file():
        raise ValueError(f"missing naming baseline: {SYMBOL_NAMING_BASELINE_RELATIVE}")
    data = json.loads(path.read_text(encoding="utf-8"))
    return {key: set(values) for key, values in data.items()}


def merge_naming_baseline(root: Path, debt: NamingDebt) -> dict[str, list[str]]:
    """Record current raw-spelling debt in the baseline; return the rows added.

    The baseline is reviewed truth, so this only appends rows, never deletes,
    and keeps every category sorted. Run it after an accepted transaction that
    intentionally retains raw `func_`/`D_` spellings; `bin/harness source symbols check` then
    reports only debt introduced by later unreviewed edits.
    """
    path = root / SYMBOL_NAMING_BASELINE_RELATIVE
    baseline = load_naming_baseline(root)
    added: dict[str, list[str]] = {}
    for category, rows in debt.to_rows().items():
        known = baseline.get(category, set())
        new_rows = sorted(set(rows) - known)
        if new_rows:
            added[category] = new_rows
        baseline[category] = known | set(rows)
    payload = {key: sorted(values) for key, values in baseline.items()}
    path.write_text(
        json.dumps(payload, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    return added


def naming_debt_regressions(
    debt: NamingDebt, baseline: dict[str, set[str]]
) -> list[str]:
    current = debt.to_rows()
    errors: list[str] = []
    for category, rows in current.items():
        for row in sorted(set(rows) - baseline.get(category, set())):
            errors.append(f"new naming debt ({category}): {row}")
    return errors


def address_of(name: str) -> int:
    """Extract the embedded address from one raw inventory symbol name."""
    symbol = name.rsplit(":", 1)[-1]
    match = _RAW_FUNCTION.fullmatch(symbol) or _RAW_DATA.fullmatch(symbol)
    if match is None:
        raise ValueError(f"raw inventory name lacks address: {name}")
    return int(match.group("address"), 16)
