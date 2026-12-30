"""Plan, apply and prove one semantic rename across its owned surface.

The skill chooses both spellings. This module owns the mechanical fan-out: it
refuses a name that breaks the grammar, collides in the composed map or has a
consumer outside the owning target, rewrites filename, identifier, target-owned
callers and declarations, Splat label and ``@source``, symbol row and target
claim, then proves each renamed function against its original bytes.
"""

from __future__ import annotations

import hashlib
import re
import time
from collections import Counter
from dataclasses import replace
from harness.common.models import HarnessRecord, dataclass
from functools import cache
from pathlib import Path

import yaml
from pydantic import Field

from harness.common.models import HarnessModel
from harness.build.compiler import CONFIGURATION_PATH, sanitize_identifier
from harness.common.git import read_git
from harness.common.inputs import InputBatch, observed_text
from harness.repository.memory import InMemoryCache
from harness.analysis.coordination import stable_sources
from harness.common.lexicon import c_identifiers, mask_c_text
from harness.common.paths import (
    TARGETS_ROOT,
    format_relative_path,
    SOURCE_ROOT,
    TARGET_MANIFEST_NAME,
    TARGET_SYMBOLS_NAME,
)
from harness.common.stages import stage as _stage, stage_timings
from harness.domain.claims import manifest_header_paths, manifest_source_paths
from harness.familiars.consumers import SourceScan
from harness.familiars.propagation import caller_spellings, foreign_supplier_errors
from harness.domain.ids import normalize_target_id, parse_function_id
from harness.domain.layout import parse_splat_layout
from harness.domain.manifests import load_target_manifests
from harness.domain.registry import resolve_function
from harness.domain.tags import (
    count_function_metadata,
    parse_declaration_source_tag,
)
from harness.domain.symbols import (
    load_map,
    load_target_symbols,
    resolve_address_symbol,
    map_path,
    shared_map_path,
)
from harness.macros.definitions import definition_candidate, expanded_definitions
from harness.match._asm_resolve import extract_original_bytes
from harness.match.asm_diff import match_target_source

from .receipts import (
    _recorded_result,
)
from .schema import name_report, token_index
from .combined import (
    CombinedEdit,
    Replacement,
    compose_edits,
    load_planned_manifests,
    publish_combined,
)
from .evidence import preview_identity
from .foreign import (
    combined_calls,
    foreign_census_requirements,
    prepare_foreign_edit,
    unused_header_declarations,
    verify_census_current,
    verify_combined_edit,
)
from .comparison import absolute_weak_export
from .preservation import (
    preprocess_prospective_sources,
    scan_rename_transaction,
)

CONFIG = Path(TARGETS_ROOT)

# One rename may touch many targets when the spelling is a shared address, so this
# bound is a default a caller can widen rather than a hard ceiling.
MAX_FOREIGN_FILES = 60
MAX_FOREIGN_TARGETS = 12
_FOREIGN_WRITE_UNAVAILABLE = (
    "foreign rename requires occurrence binding and isolated PRE/planned POST proof"
)


@dataclass
class _RenameIndex(HarnessRecord):
    mentions: dict[str, list[tuple[str, str]]]
    owned: dict[str, set[str]]
    names: dict[str, list[tuple[str, int, frozenset[Path]]]]


_IDENTIFIERS = InMemoryCache("naming.source_identifiers", maxsize=16384)


def _boundary(name: str) -> re.Pattern[str]:
    return re.compile(r"(?<![A-Za-z0-9_])" + re.escape(name) + r"(?![A-Za-z0-9_])")


def _definition(name: str) -> re.Pattern[str]:
    """A function definition: a type and the name at the start of a line.

    Anchoring matters: a call inside an `if (...)` condition is followed by a
    brace too, and matching one made the transaction believe an unrelated unit
    owned the name.
    """
    return re.compile(
        r"^[A-Za-z_][A-Za-z0-9_ \t\*]*\b" + re.escape(name) + r"\s*\([^;{]*\)\s*\{",
        re.MULTILINE | re.S,
    )


class RenamePlan(HarnessModel):
    root: Path
    target: str
    old: str
    new: str
    address: int | None = None
    source: Path | None = None
    manifest: object | None = None
    manifests: dict | None = None
    files: list[Path] = Field(default_factory=list)
    renames: list[tuple[Path, Path]] = Field(default_factory=list)
    owned_aliases: dict[str, list[Path]] = Field(default_factory=dict)
    alias_consumers: list[str] = Field(default_factory=list)
    weak_origin: str | None = None
    raw_argument: str | None = None
    target_section: str | None = None
    mapped_argument: bool = False
    refusals: list[dict] = Field(default_factory=list)
    # Targets that will carry this same spelling. A name shared by a group is
    # legal only when every member's reviewed bytes are identical.
    group: frozenset[str] = frozenset()
    shared_with: list[dict] = Field(default_factory=list)
    # A shared-address spelling (a reference row every overlay repeats) legitimately
    # touches far more surfaces than one overlay's own rename, so the caller can widen
    # the bound instead of the guard being lowered for everyone.
    max_files: int = MAX_FOREIGN_FILES
    max_targets: int = MAX_FOREIGN_TARGETS
    # Owner -> sources outside this target that spell the old name. A rename writes
    # them too, so one spelling holds across every unit that calls it.
    foreign: dict[str, list[str]] = Field(default_factory=dict)
    caller_spellings: dict[str, str] = Field(default_factory=dict)
    refused_foreign: dict[str, dict] = Field(default_factory=dict)
    # Owner -> address that owner spells but does not map. The link resolves the
    # spelling in that owner's own map, so the transaction adds the row.
    inserts: dict[str, int] = Field(default_factory=dict)
    guarded_evidence: str | None = None
    guarded_pre: dict[Path, bytes | None] | None = Field(default=None, repr=False)
    guarded_post: dict[Path, bytes | None] | None = Field(default=None, repr=False)

    @property
    def passed(self) -> bool:
        return not self.refusals

    def refuse(self, code: str, message: str) -> None:
        self.refusals.append({"code": code, "message": message})


def _resolve(
    root: Path,
    target: str,
    old: str,
    new: str,
    *,
    manifests=None,
    census=None,
    group: frozenset[str] = frozenset(),
    independent_objects: bool = False,
    allow_noop: bool = False,
    allocate: bool = True,
    max_files: int | None = None,
    max_targets: int | None = None,
) -> RenamePlan:
    target = normalize_target_id(target).value
    if manifests is None:
        manifests = load_target_manifests(root)
    if target not in manifests:
        plan = RenamePlan(root=root, target=target, old=old, new=new)
        plan.refuse("target", f"unknown target: {target}")
        return plan
    manifest = manifests[target]
    plan = RenamePlan(
        root=root,
        target=target,
        old=old,
        new=new,
        manifest=manifest,
        manifests=manifests,
        group=group,
        max_files=MAX_FOREIGN_FILES if max_files is None else max_files,
        max_targets=MAX_FOREIGN_TARGETS if max_targets is None else max_targets,
    )

    if old == new and not allow_noop:
        plan.refuse("no-op", "the old and new spellings are equal")
        return plan
    symbols = load_map(map_path(root, target))
    row = next((symbol for symbol in symbols if symbol.name == old), None)
    if row is None:
        address = resolve_address_symbol(old)
        if (
            address is None
            or old != f"D_{address:08X}"
            or group
            or allow_noop
            or old == new
            or any(symbol.address == address for symbol in symbols)
        ):
            plan.refuse("symbol", f"{old} is not a row in {map_path(root, target)}")
            return plan
    else:
        address = row.address
    plan.address = address
    if row is None or (manifest.target_sources and old != new and not group):
        from .raw_data import raw_argument_source
        from harness.domain.target_units import unit_path

        units = [root / unit_path(target, path) for path in manifest.target_sources]
        section = any(_boundary(old).search(path.read_text()) for path in units)
        if row is None or section:
            _collect_files(plan, root, manifest)
            paths = list(plan.files)
            if row is not None:
                paths.remove(map_path(root, target))
            splat = root / manifest.splat
            if (
                section
                and splat in paths
                and not _boundary(old).search(
                    re.sub(r"(?m)^\s*- ['\"]?@behavior:.*$", "", splat.read_text())
                )
            ):
                paths.remove(splat)
            try:
                plan.raw_argument = raw_argument_source(
                    root,
                    manifest,
                    old,
                    address,
                    paths,
                    manifests,
                    mapped=row is not None,
                )
                if section:
                    plan.target_section = target
                    plan.mapped_argument = row is not None
            except (OSError, ValueError, KeyError) as error:
                plan.refuse("raw-data", str(error))
                return plan
    if old == new:
        # Anchors bind an actual target row but are not an edit.
        return plan
    report = name_report(
        new,
        target=target,
        tokens_by_target=token_index(manifests),
        kind="data" if plan.raw_argument else None,
    )
    raw_recovery = (
        not report.passed
        and set(report.violations) <= {"address", "category"}
        and _is_raw_recovery(root, manifest, old, new, plan.address)
    )
    if not report.passed and not raw_recovery:
        plan.refuse("schema", f"{new}: {','.join(report.violations)}")
    if any(
        symbol.name.casefold() == new.casefold() and symbol.address != plan.address
        for symbol in symbols
    ):
        plan.refuse("collision", f"{new} already exists in this target's map")

    shared = shared_map_path(root)
    if shared.is_file() and _boundary(old).search(shared.read_text(encoding="utf-8")):
        plan.refuse(
            "shared", f"{old} is claimed by {shared.relative_to(root).as_posix()}"
        )

    plan.source = _owned_source(root, manifest, old, plan.address)
    if plan.raw_argument and (
        plan.source
        or any(
            owner != target
            and plan.raw_argument in other.sources + other.support_sources
            for owner, other in manifests.items()
        )
    ):
        plan.refuse("raw-data", "raw reference must belong to a single target")
        return plan
    if plan.source is not None:
        source_name = plan.source.relative_to(root).as_posix()
        for owner, other in sorted(manifests.items()):
            if owner == target:
                continue
            if source_name in other.sources or source_name in other.support_sources:
                plan.refuse(
                    "shared-unit",
                    f"{plan.source.relative_to(root).as_posix()} is also claimed by {owner}",
                )
                break
    if plan.target_section:
        plan.files = [root / plan.raw_argument, map_path(root, target)]
    else:
        _collect_paths(plan, root, manifest)
    if any(path.is_relative_to(root / "out/target-units") for path in plan.files):
        plan.refuse(
            "shared-unit",
            "target sections must be edited in the shared authored source, not the generated unit",
        )
        return plan
    _check_consumers(plan, root, target, old, independent_objects, census)
    if plan.raw_argument and (
        plan.foreign
        or plan.inserts
        or plan.renames
        or plan.owned_aliases
        or any(
            _boundary(new).search(path.read_text(encoding="utf-8"))
            for path in manifest_source_paths(root, manifest)
            + manifest_header_paths(root, manifest)
        )
    ):
        plan.refuse(
            "raw-data", "raw argument needs a unique unused target-local destination"
        )
    if allocate:
        _allocate_filenames([plan], root)
    return plan


def _is_raw_recovery(root: Path, manifest, old: str, new: str, address: int) -> bool:
    """Recover a raw label without promoting an unknown data role or owner."""
    if re.fullmatch(r"(?:func|D|DAT)_[0-9a-f]{8}", old, re.IGNORECASE) or new not in {
        f"func_{address:08X}",
        f"D_{address:08X}",
    }:
        return False
    try:
        layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
    except (OSError, ValueError, yaml.YAMLError):
        return False
    boundary = layout.find_containing_boundary(address)
    if boundary is None:
        if new != f"D_{address:08X}":
            return False
        try:
            binary_end = manifest.load_address + (root / manifest.binary).stat().st_size
        except OSError:
            return False
        if manifest.load_address <= address < binary_end:
            return False
        declarations = []
        try:
            paths = set(manifest_source_paths(root, manifest)) | set(
                manifest_header_paths(root, manifest)
            )
            for path in sorted(paths):
                text = path.read_text(encoding="utf-8")
                externs = re.findall(
                    rf"\bextern\s+[^;{{}}()]*\b{re.escape(old)}\b[^;{{}}()]*;",
                    mask_c_text(text),
                )
                if not externs:
                    continue
                # The source-tag parser resolves only the first declaration.
                # Repeated declarations need their own reviewed normalization.
                if len(externs) != 1:
                    return False
                declarations.append(parse_declaration_source_tag(text, old) == address)
        except (OSError, UnicodeError, ValueError):
            return False
        return bool(declarations) and all(declarations)
    if boundary.virtual_end is None:
        return False
    if boundary.is_function:
        return address == boundary.virtual_start and new == f"func_{address:08X}"
    return (
        boundary.kind in {"textbin", "data", "rodata", "bss"}
        and new == f"D_{address:08X}"
    )


def _unit_key(root: Path, path: Path) -> str:
    """The per-object compiler key for one unit, as the build sanitises it."""
    return sanitize_identifier(path.relative_to(root / SOURCE_ROOT).as_posix())


_SOURCE_ADDRESS = re.compile(r"@source\s+(0x[0-9A-Fa-f]{8})")
_ANY_DEFINITION = re.compile(
    r"^[A-Za-z_][A-Za-z0-9_ \t\*]*\b[A-Za-z_][A-Za-z0-9_]*\s*\([^;{]*\)\s*\{",
    re.MULTILINE,
)


def _owned_source(
    root: Path, manifest, name: str, address: int | None = None
) -> Path | None:
    """Return the claimed unit that owns this name.

    A file whose stem is the name owns it even when the unit carries no function
    definition, which is how a dispatch-table unit is named.
    """
    sources = manifest_source_paths(root, manifest)
    live = [path for path in sources if path.is_file()]
    for path in live:
        if path.stem == name:
            return path
    # A unit may keep an address tail while its map row does not, but a base
    # match is only an owner when exactly one unit carries that base: two
    # neighbours differing only in their address tail are different units.
    base = _stem_name(name)
    matches = []
    for path in live:
        if _stem_name(path.stem) != base and not re.fullmatch(
            re.escape(name) + r"\d{1,3}", path.stem
        ):
            continue
        # The file's own metadata address decides: two symbols of one target can
        # share a stem base and still be different units.
        addresses = {
            int(value, 16)
            for value in _SOURCE_ADDRESS.findall(path.read_text(encoding="utf-8"))
        }
        if address is not None and address not in addresses:
            continue
        matches.append(path)
    if len(matches) == 1:
        return matches[0]
    definitions = []
    for path in live:
        source = path.read_text(encoding="utf-8")
        addresses = {int(value, 16) for value in _SOURCE_ADDRESS.findall(source)}
        if address is not None and address not in addresses:
            continue
        text = mask_c_text(source)
        if _definition(name).search(text):
            definitions.append(path)
        elif (
            address is not None
            and name in text
            and definition_candidate(source, name, address)
        ):
            from harness.build.expansion import preprocess_source, source_lines

            located = source_lines(root, path, preprocess_source(root, path))
            if any(
                row.name == name and row.address == address
                for row in expanded_definitions(source, located)
            ):
                definitions.append(path)
    return definitions[0] if len(definitions) == 1 else None


def _owns_unit_name(plan: RenamePlan, root: Path, manifest) -> bool:
    from harness.domain.functions import parse_function_records

    source = plan.source
    if source is None:
        return False
    if _carries_spelling(source.stem, plan.old):
        return True
    # A longer descriptive stem needs an explicit layout path and a single
    # matching definition. A common prefix alone cannot establish ownership.
    if plan.address is None or not source.stem.startswith(plan.old):
        return False
    path = source.relative_to(root).as_posix()
    if path not in manifest.sources + manifest.support_sources:
        return False
    entry = parse_splat_layout(
        root / manifest.splat, manifest.load_address
    ).find_boundary_at(plan.address)
    if not entry or entry.kind != "c" or entry.name != plan.old or entry.source != path:
        return False
    records = parse_function_records(
        source.read_text(encoding="utf-8"), validate_progress=False
    )
    return len(records) == 1 and (records[0].address, records[0].spelling) == (
        plan.address,
        plan.old,
    )


def _collect_files(plan: RenamePlan, root: Path, manifest) -> None:
    boundary = _boundary(plan.old)
    splat = root / manifest.splat
    map_file = map_path(root, plan.target)
    claim = root / CONFIG / plan.target / TARGET_MANIFEST_NAME
    config = [splat, map_file, claim]
    owned = list(manifest_source_paths(root, manifest)) + list(
        manifest_header_paths(root, manifest)
    )

    grouped = False
    if plan.source is not None and _owns_unit_name(plan, root, manifest):
        text = plan.source.read_text(encoding="utf-8")
        # One metadata block can still carry several definitions: a dispatch
        # table unit names many handlers. Any such unit keeps its filename.
        grouped = (
            count_function_metadata(text) > 1
            or len(_ANY_DEFINITION.findall(mask_c_text(text))) > 1
        )
        if not grouped:
            # A grouped unit keeps its filename: the name follows its first
            # function, and one rename must not churn the unit others use.
            plan.renames.append(
                (plan.source, plan.source.with_name(plan.new + plan.source.suffix))
            )

    def mentions(path: Path) -> bool:
        if not path.is_file():
            return False
        text = path.read_text(encoding="utf-8")
        return bool(boundary.search(text)) or any(
            before.relative_to(root).as_posix() in text
            for before, _after in plan.renames
        )

    for path in owned + config:
        if mentions(path) and path not in plan.files:
            plan.files.append(path)

    if plan.renames:
        # Per-object flags and compiler ids are keyed by the unit's own path.
        flags = root / CONFIGURATION_PATH
        if flags.is_file() and _unit_key(root, plan.source) in flags.read_text(
            encoding="utf-8"
        ):
            plan.files.append(flags)
        return

    # A path claim that embeds the old spelling cannot follow a name whose owning
    # unit is not being renamed: that would leave a dangling claim.
    for path in config:
        if path.is_file() and re.search(
            re.escape(plan.old) + r"[^\s\"']*\.c", path.read_text(encoding="utf-8")
        ):
            plan.refuse(
                "path-claim",
                f"{path.relative_to(root).as_posix()} names a file after {plan.old} "
                "but no owned unit carries that stem",
            )


def _collect_paths(plan: RenamePlan, root: Path, manifest) -> None:
    """Refresh ordinary and address-matched paths as one plan."""
    previous_aliases = set(plan.owned_aliases)
    plan.files.clear()
    plan.renames.clear()
    plan.owned_aliases.clear()
    plan.alias_consumers.clear()
    _collect_files(plan, root, manifest)
    if plan.raw_argument:
        plan.files.append(map_path(root, plan.target))
    plan.weak_origin = None
    try:
        if plan.source is None and plan.old == f"func_{plan.address:08X}":
            boundary = parse_splat_layout(
                root / manifest.splat, manifest.load_address
            ).find_boundary_at(plan.address)
            if boundary and boundary.kind == "asm" and boundary.source is None:
                from harness.domain.symbols import parse_weak_symbol_bindings

                candidates = []
                for path in manifest.support_sources:
                    if not path.endswith("_symbols.c") or path == manifest.psyq_source:
                        continue
                    content = (root / path).read_bytes()
                    if (
                        content == b'#include "bof3/symbols.h"\n'
                        or parse_weak_symbol_bindings(content.decode("utf-8"))
                    ):
                        candidates.append(path)
                if len(candidates) > 1 and manifest.kind == "emi":
                    # Some overlays also have a separate unit for raw data bindings.
                    stem = plan.target.removeprefix(f"{manifest.kind}/").replace(
                        "/", "_"
                    )
                    named = [
                        path
                        for path in candidates
                        if Path(path).stem == f"{stem}_symbols"
                    ]
                    if len(named) == 1:
                        candidates = named
                if len(candidates) != 1 or root / candidates[0] in plan.files:
                    plan.refuse(
                        "retained-origin",
                        "retained assembly needs one distinct target-owned weak symbol file",
                    )
                else:
                    plan.weak_origin = candidates[0]
                    plan.files.append(root / plan.weak_origin)
        _collect_owned_raw_alias(plan, root, manifest)
        missing = previous_aliases - set(plan.owned_aliases)
        if missing:
            plan.refuse(
                "raw-alias",
                f"previous raw alias coverage disappeared: {sorted(missing)}",
            )
    except (OSError, UnicodeError, ValueError, yaml.YAMLError) as error:
        plan.refuse("raw-alias", f"cannot establish raw alias coverage: {error}")


def _collect_owned_raw_alias(plan: RenamePlan, root: Path, manifest) -> None:
    """Include owned direct calls/declarations only for a reviewed local body."""
    if plan.address is None:
        return
    from harness.domain.psx import scratchpad_word
    from harness.match.members import scratch_pointer_declaration

    pointer = f"D_{plan.address:08X}" if scratchpad_word(plan.address) else None
    alias = f"func_{plan.address:08X}"
    if alias in {plan.old, plan.new}:
        return
    candidates = list(manifest_source_paths(root, manifest)) + list(
        manifest_header_paths(root, manifest)
    )
    references = {}
    for path in sorted(set(candidates)):
        if path.suffix not in {".c", ".h"}:
            continue
        content = path.read_text(encoding="utf-8")
        if (
            pointer
            and pointer not in {plan.old, plan.new}
            and path.suffix == ".c"
            and pointer in content
            and scratch_pointer_declaration(content, pointer) == plan.address
        ):
            plan.refuse(
                "raw-alias",
                f"unreviewed scratchpad alias {pointer}: {path.relative_to(root)}",
            )
        text = mask_c_text(content)
        if _boundary(alias).search(text):
            references[path] = text
    if not references:
        return
    layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
    boundary = layout.find_containing_boundary(plan.address)
    if (
        plan.source is None
        or boundary is None
        or not boundary.is_function
        or boundary.virtual_start != plan.address
        or boundary.virtual_end is None
    ):
        plan.refuse(
            "raw-alias", f"{alias} lacks an authored reviewed function boundary"
        )
        return
    if any(
        row.canonical_name == alias for row in load_target_symbols(root, plan.target)
    ):
        plan.refuse("raw-alias", f"{alias} has a separate map binding")
        return
    for path, text in references.items():
        if _definition(alias).search(text) or re.search(
            rf"^\s*#.*\b{re.escape(alias)}\b", text, re.M
        ):
            plan.refuse(
                "raw-alias",
                f"{alias} has a definition or preprocessor binding in {path}",
            )
            continue
        if any(
            not text[match.end() :].lstrip().startswith("(")
            for match in _boundary(alias).finditer(text)
        ):
            plan.refuse(
                "raw-alias", f"{alias} is not a direct function reference in {path}"
            )
            continue
        if any(
            owner != plan.target
            and path
            in manifest_source_paths(root, other) + manifest_header_paths(root, other)
            for owner, other in plan.manifests.items()
        ):
            plan.refuse(
                "raw-alias", f"{alias} reference is shared with another target: {path}"
            )
            continue
        plan.owned_aliases.setdefault(alias, []).append(path)
        if path not in plan.files:
            plan.files.append(path)
    if plan.owned_aliases:
        callers, findings = SourceScan(root, manifests=plan.manifests).consumers(
            plan.target, set(plan.owned_aliases)
        )
        if findings or not callers:
            plan.refuse(
                "raw-alias", f"raw alias consumer coverage is incomplete: {findings}"
            )
            return
        for selector in sorted(callers):
            resolved = resolve_function(
                root, parse_function_id(selector), manifests=plan.manifests
            )
            if resolved.source is None:
                plan.refuse(
                    "raw-alias", f"raw alias caller has no authored body: {selector}"
                )
            else:
                plan.alias_consumers.append(selector)


TAIL = re.compile(
    r"(?:Bmagic|Bboss|World\d\d|Plchar|Scenario|Scena|Emi|Batl|Commpo)\w*\d+$"
)
ORDINAL_TAIL = re.compile(r"\d{1,3}")


def _carries_spelling(stem: str, old: str) -> bool:
    """True when a unit's file name carries the map spelling it renames.

    A unit may keep a discriminator (`_battle03`) or the machine tail it was harvested
    with (`BmagicMagic00100_ADDRESS`); both still name the same row.
    """
    base = _stem_base(stem)
    target = _stem_base(old)
    if base == target or stem.startswith(target + "_"):
        return True
    if not base.startswith(target):
        return False
    rest = base[len(target) :]
    # An ordinal tail is the collision form several units of one family use when
    # one directory cannot hold the plain stem twice, so the unit still names the
    # row it defines.
    if ORDINAL_TAIL.fullmatch(rest):
        return True
    return bool(TAIL.match(rest))


def _stem_base(stem: str) -> str:
    """A unit stem without its trailing address tail, when it has one."""
    return re.sub(r"_[0-9A-F]{8}$", "", stem)


def _stem_name(stem: str) -> str:
    """A unit stem without its address tail or the ordinal several twins carry.

    One directory cannot hold the plain stem twice, so a family's later units take
    a numbered form (`invokeHelper15`, `noopHandler83`) and still name their row.
    The unit's metadata address, not the suffix, decides which row it defines.
    """
    return re.sub(r"\d{1,3}$", "", _stem_base(stem))


def _census(root: Path, manifests):
    """Index source mentions and cross-target names from the same map reads."""
    names: dict[str, list[tuple[str, int, frozenset[Path]]]] = {}
    owned: dict[str, set[str]] = {}
    files: list[tuple[str, Path]] = []
    for owner, manifest in sorted(manifests.items()):
        sources = manifest_source_paths(root, manifest)
        directories = frozenset(path.parent for path in sources)
        owned[owner] = set()
        for symbol in load_map(map_path(root, owner)):
            owned[owner].add(symbol.name)
            names.setdefault(symbol.name.casefold(), []).append(
                (owner, symbol.address, directories)
            )
        for source in sources + manifest_header_paths(root, manifest):
            if source.suffix in {".c", ".h"} and source.is_file():
                files.append((owner, source))
    spellings = set().union(*owned.values())
    spellings.update(
        f"func_{row.supplier_address:08X}"
        for manifest in manifests.values()
        for row in manifest.game_residency
        if row.context == "all-loads"
    )
    rows: dict[str, list[tuple[str, str]]] = {}
    for owner, source in files:
        try:
            # The claim pass already sampled these sources, so reuse its
            # stat-proven bytes instead of reading the corpus a second time.
            text = observed_text(source)
            if text is None:
                text = source.read_text(encoding="utf-8")
            tokens = _IDENTIFIERS.get_or_load(
                source, lambda: frozenset(c_identifiers(text)), fingerprint=text
            )
        except (OSError, UnicodeError):
            continue
        mentions = spellings & tokens
        mentions.update(
            t
            for t in tokens
            if t.startswith("func_") and re.fullmatch(r"func_[0-9A-F]{8}", t)
        )
        if mentions:
            location = (owner, format_relative_path(root, source))
            for name in mentions:
                rows.setdefault(name, []).append(location)
    return _RenameIndex(rows, owned, names)


def _plan_dirs(root: Path, plan: RenamePlan) -> frozenset[Path]:
    return frozenset(
        path.parent
        for path in manifest_source_paths(root, plan.manifest)
        if path.suffix == ".c"
    )


def _bytes_at(root: Path, manifests, target: str, address: int) -> bytes | None:
    """Original bytes of one row in one target, or None when it has no code range."""
    manifest = manifests.get(target)
    if manifest is None:
        return None
    try:
        layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
    except (OSError, ValueError, yaml.YAMLError):
        # A layout this reader cannot parse is missing evidence, not a refusal.
        return None
    boundary = layout.find_boundary_at(address)
    if boundary is None or boundary.virtual_end is None:
        return None
    try:
        return extract_original_bytes(
            root / manifest.binary,
            address=address,
            size=boundary.virtual_end - boundary.virtual_start,
            load_address=manifest.load_address,
        )
    except (OSError, ValueError):
        return None


def _record_cross_target_name(
    plan: RenamePlan, root: Path, target: str, index: _RenameIndex
) -> None:
    """Record a spelling another target of the same parent already carries.

    One source parent holds the same roles in each of its overlays, so a spelling may
    name that role in several targets even when their bytes differ: the difference is
    usually a resource address the overlay owns. The record keeps the pairing so a
    later review sees which rows now share a spelling and how their bodies compare.
    """
    if plan.address is None:
        return
    ours = _plan_dirs(root, plan)
    for owner, address, directories in index.names.get(plan.new.casefold(), ()):
        if owner == target or address == plan.address or not (ours & directories):
            continue
        if owner in plan.group:
            # A group member is about to carry this spelling; the byte check below
            # decides whether sharing it is legal.
            continue
        manifests = load_manifests_for(plan)
        ours_bytes = _bytes_at(root, manifests, target, plan.address)
        theirs = _bytes_at(root, manifests, owner, address)
        plan.shared_with.append(
            {
                "target": owner,
                "address": f"0x{address:08X}",
                "bytes": "identical"
                if ours_bytes is not None and ours_bytes == theirs
                else "different",
            }
        )


def _reviewed_bytes(root: Path, plan: RenamePlan) -> bytes | None:
    """The original bytes of one planned row, or None when it has no code range."""
    if plan.address is None or plan.manifest is None:
        return None
    try:
        layout = parse_splat_layout(
            root / plan.manifest.splat, plan.manifest.load_address
        )
    except (OSError, ValueError, yaml.YAMLError):
        return None
    boundary = layout.find_boundary_at(plan.address)
    if boundary is None or boundary.virtual_end is None:
        return None
    try:
        return extract_original_bytes(
            root / plan.manifest.binary,
            address=plan.address,
            size=boundary.virtual_end - boundary.virtual_start,
            load_address=plan.manifest.load_address,
        )
    except (OSError, ValueError):
        return None


def _record_group_bytes(plans: list[RenamePlan], root: Path) -> None:
    """Record how each member's reviewed bytes compare with the group's first body."""
    code = [(plan, _reviewed_bytes(root, plan)) for plan in plans]
    shared = [(plan, body) for plan, body in code if body is not None]
    if len(shared) < 2:
        return
    reference_plan, reference = shared[0]
    for plan, body in shared[1:]:
        same = body == reference
        plan.shared_with.append(
            {
                "target": reference_plan.target,
                "address": (
                    f"0x{reference_plan.address:08X}"
                    if reference_plan.address is not None
                    else None
                ),
                "bytes": "identical" if same else "different",
            }
        )


def load_manifests_for(plan: RenamePlan):
    if plan.manifests is None:
        plan.manifests = load_target_manifests(plan.root)
    return plan.manifests


def _local_same_spelling(
    root: Path, plan: RenamePlan, owner: str, supplier_layout
) -> bool:
    """Preview independent definitions. Apply also requires a guarded proof."""
    manifest = load_manifests_for(plan)[owner]
    if plan.source is None:
        from harness.match.storage import independent_data_address, is_external_field
        from harness.match.word_views import word_candidate

        def read(path):
            return (root / path).read_bytes()

        if owner in plan.group and (
            word_candidate(plan.old, plan.address, plan.group, plan.manifests)
            or is_external_field(plan.manifest, plan.address, read)
            and is_external_field(manifest, plan.address, read)
        ):
            return any(
                row.name == plan.old
                and row.address == plan.address
                and not row.is_alias
                for row in load_map(map_path(root, owner))
            )

        supplier = supplier_layout().find_containing_boundary(plan.address)
        if supplier is not None and not supplier.is_function:
            if owner not in plan.group and plan.old == f"D_{plan.address:08X}":
                from harness.match.members import independent_overlay_import

                if independent_overlay_import(
                    root,
                    plan.manifest,
                    manifest,
                    plan.address,
                    plan.old,
                    lambda name: (root / name).read_bytes(),
                ):
                    return True
            if owner in plan.group and supplier.kind in {"bin", "rodata"}:
                from harness.match.members import distinct_image_data

                if distinct_image_data(
                    root,
                    plan.manifest,
                    manifest,
                    plan.address,
                    plan.old,
                    lambda name: (root / name).read_bytes(),
                ):
                    return True
            if owner in plan.group and supplier.kind == "textbin":
                from harness.match.storage import local_dispatch_signature

                def signature(member):
                    return local_dispatch_signature(
                        root,
                        member,
                        plan.address,
                        plan.old,
                        lambda name: (root / name).read_bytes(),
                    )

                local = signature(plan.manifest)
                if local and local == signature(manifest):
                    return True
            return (
                independent_data_address(
                    root,
                    manifest,
                    plan.old,
                    plan.address,
                    lambda name: (root / name).read_bytes(),
                    manifests=load_manifests_for(plan),
                )
                is not None
            )
    row = next(
        (
            item
            for item in load_map(map_path(root, owner))
            if item.name == plan.old and not item.is_alias
        ),
        None,
    )
    if row is None:
        return False
    boundary = parse_splat_layout(
        root / manifest.splat, manifest.load_address
    ).find_boundary_at(row.address)
    if (
        boundary is None
        or boundary.virtual_end is None
        or boundary.name != row.canonical_name
        or not boundary.is_function
    ):
        return False
    from harness.domain.registry import payload_end_for

    return (
        manifest.load_address
        <= boundary.virtual_start
        < boundary.virtual_end
        <= payload_end_for(root, manifest)
    )


def _check_consumers(
    plan: RenamePlan,
    root: Path,
    target: str,
    old: str,
    independent_objects: bool,
    census=None,
) -> None:
    try:
        manifests = load_manifests_for(plan)
        index = census() if census is not None else _census(root, manifests)
        from harness.match.word_views import missing_word_owners

        if missing := missing_word_owners(plan, index):
            plan.refuse("data-ownership", f"missing word owners: {sorted(missing)}")
            return
        coordinated = independent_objects or bool(plan.group and plan.source)

        @cache
        def supplier_layout():
            return parse_splat_layout(
                root / plan.manifest.splat, plan.manifest.load_address
            )

        @cache
        def local_owner(owner):
            return _local_same_spelling(root, plan, owner, supplier_layout)

        from harness.domain.psx import scratchpad_word
        from harness.match.members import resident_scalar

        raw_data = plan.source is None and old == f"D_{plan.address:08X}"
        findings = [
            (owner, source)
            for owner, source in index.mentions.get(old, ())
            if owner != target
            and not (
                raw_data
                and (
                    scratchpad_word(plan.address)
                    or resident_scalar(
                        plan.manifest,
                        plan.address,
                        lambda path: (root / path).read_bytes(),
                    )
                )
            )
            and not (coordinated and owner in plan.group)
            and (
                (old not in index.owned.get(owner, ()) and not raw_data)
                or not local_owner(owner)
            )
        ]
        plan.caller_spellings = {owner: old for owner, _ in findings}
        if plan.source is not None:
            for owner, spelling in caller_spellings(
                root, manifests, target, plan.address
            ):
                if (
                    spelling == old
                    or coordinated
                    and owner in plan.group
                    and any(
                        r.name == spelling
                        and r.address == plan.address
                        and not r.is_alias
                        for r in load_map(map_path(root, owner))
                    )
                ):
                    continue
                refs = [
                    pair
                    for pair in index.mentions.get(spelling, ())
                    if pair[0] == owner
                ]
                if not refs or owner in plan.caller_spellings:
                    raise ValueError(f"missing or mixed caller spelling in {owner}")
                plan.caller_spellings[owner] = spelling
                findings.extend(refs)
    except (OSError, ValueError, RuntimeError) as error:
        plan.refuse("consumers", f"consumer scan failed: {error}")
        return
    _record_cross_target_name(plan, root, target, index)
    for owner, source in findings:
        plan.foreign.setdefault(owner, []).append(source)
    if plan.address is not None and plan.foreign:
        try:
            errors = foreign_supplier_errors(
                root,
                manifests,
                target,
                plan.address,
                plan.foreign,
                plan.caller_spellings,
            )
        except (OSError, ValueError, RuntimeError, yaml.YAMLError) as failure:
            errors = dict.fromkeys(plan.foreign, str(failure))
        for owner, error in errors.items():
            if error is not None:
                plan.refuse("foreign-ownership", f"{owner}: {error}")
                plan.refused_foreign[owner] = {
                    "files": plan.foreign.pop(owner),
                    "reason": error,
                }
                continue
            rows = load_map(map_path(root, owner))
            if owner not in plan.group and any(
                symbol.address == plan.address
                and symbol.name not in (plan.new, plan.caller_spellings[owner])
                for symbol in rows
            ):
                reason = "maps the address under another spelling"
                plan.refuse("foreign-conflict", f"{owner} {reason}")
                plan.refused_foreign[owner] = {
                    "files": plan.foreign.pop(owner),
                    "reason": reason,
                }
                continue
            if any(
                symbol.name == plan.new and symbol.address != plan.address
                for symbol in rows
            ):
                reason = f"maps {plan.new} at another address"
                plan.refuse("foreign-conflict", f"{owner} {reason}")
                plan.refused_foreign[owner] = {
                    "files": plan.foreign.pop(owner),
                    "reason": reason,
                }
                continue
            manifest = load_manifests_for(plan)[owner]
            try:
                layout = parse_splat_layout(
                    root / manifest.splat, manifest.load_address
                )
            except (OSError, ValueError, yaml.YAMLError) as error:
                reason = f"cannot read the foreign layout: {error}"
                plan.refuse("foreign-ownership", f"{owner}: {reason}")
                plan.refused_foreign[owner] = {
                    "files": plan.foreign.pop(owner),
                    "reason": reason,
                }
                continue
            if (
                layout.find_boundary_at(plan.address) is not None
                and owner not in plan.group
            ):
                reason = (
                    "owns a Splat boundary; select it explicitly in the rename group"
                )
                plan.refuse("foreign-conflict", f"{owner} {reason}")
                plan.refused_foreign[owner] = {
                    "files": plan.foreign.pop(owner),
                    "reason": reason,
                }
                continue
            if not any(
                symbol.address == plan.address and symbol.name == plan.new
                for symbol in rows
            ):
                plan.inserts[owner] = plan.address
    files = sum(len(paths) for paths in plan.foreign.values())
    if files > plan.max_files or len(plan.foreign) > plan.max_targets:
        plan.refuse(
            "fan-out",
            f"{files} files in {len(plan.foreign)} other targets spell {old}; the "
            f"transaction holds at {plan.max_files} files and "
            f"{plan.max_targets} targets",
        )


def plan_report(
    root: Path,
    target: str,
    old: str,
    new: str,
    *,
    max_files: int | None = None,
    max_targets: int | None = None,
) -> dict:
    """Dry run: name every surface the rename would touch."""
    root = root.resolve()
    plan = _resolve(
        root, target, old, new, max_files=max_files, max_targets=max_targets
    )
    return _payload(root, plan, attempted=False)


def apply_report(
    root: Path,
    target: str,
    old: str,
    new: str,
    *,
    max_files: int | None = None,
    max_targets: int | None = None,
    reviewed: dict | None = None,
) -> dict:
    """Apply the rename and prove its measurement did not change."""
    root = root.resolve()
    plan = _resolve(
        root, target, old, new, max_files=max_files, max_targets=max_targets
    )
    if not plan.passed:
        return _recorded_result(root, _payload(root, plan, attempted=True))
    if plan.foreign or _reviewed_foreign(reviewed):

        def resolve():
            return [
                _resolve(
                    root, target, old, new, max_files=max_files, max_targets=max_targets
                )
            ]

        records, transaction = _apply_foreign_transaction(
            root, resolve, reviewed, action="rename"
        )
        return _recorded_result(
            root,
            {
                **records[0],
                **({"foreign_transaction": transaction} if transaction else {}),
            },
        )
    records, preservation = _apply_local_transaction(
        root,
        lambda: [
            _resolve(
                root, target, old, new, max_files=max_files, max_targets=max_targets
            )
        ],
        reviewed,
        action="rename",
    )
    return _recorded_result(root, {**records[0], **preservation})


def _batch_rows(
    rows: list[dict],
) -> tuple[list[tuple[str, str, str, bool]], list[dict], list[dict]]:
    """Split batch rows into single renames and group renames, validating shape.

    Two rows of one target may not carry one new spelling: the second write would
    duplicate the map entry, so it is dropped and reported.
    """
    singles: list[tuple[str, str, str, bool]] = []
    groups: list[dict] = []
    dropped: list[dict] = []
    taken: set[tuple[str, str]] = set()
    for index, row in enumerate(rows):
        if not isinstance(row, dict):
            raise ValueError(f"row {index}: expected an object")
        anchor = "anchor" in row
        if anchor:
            if set(row) != {"target", "anchor"} or not isinstance(row["anchor"], str):
                raise ValueError(
                    f"row {index}: a read-only anchor needs only target and anchor"
                )
            row = {"target": row["target"], "old": row["anchor"], "new": row["anchor"]}
        new = row.get("new")
        members = row.get("members")
        if "members" in row:
            if not isinstance(members, list) or len(members) < 2:
                raise ValueError(f"row {index}: group requires at least two members")
            pairs = []
            for member in members:
                if (
                    not isinstance(member, dict)
                    or "target" not in member
                    or "old" not in member
                ):
                    raise ValueError(f"row {index}: each member needs target and old")
                pairs.append((str(member["target"]), str(member["old"])))
            if not new:
                raise ValueError(f"row {index}: a group row needs new")
            groups.append({"new": str(new), "members": pairs})
            continue
        if not (row.get("target") and row.get("old") and new):
            raise ValueError(f"row {index}: needs target, old and new")
        key = (str(row["target"]), str(new).casefold())
        if key in taken:
            dropped.append(
                {
                    "target": key[0],
                    "old": str(row["old"]),
                    "new": str(new),
                    "code": "plan-duplicate",
                    "message": f"{new} is already claimed by an earlier row of this plan",
                }
            )
            continue
        taken.add(key)
        singles.append((str(row["target"]), str(row["old"]), str(new), anchor))
    return singles, groups, dropped


def _batch_plans(root, singles, groups):
    """Resolve against one inventory and reserve each destination across the batch."""
    manifests = load_target_manifests(root) if singles or groups else {}

    @cache
    def census():
        return _census(root, manifests)

    # A raw address may name distinct storage in the executable and an overlay.
    # Only mutual edits qualify. Preview and apply both verify the original images.
    pairs = {}
    for target, old, new, anchor in singles:
        if not anchor and old != new and old.startswith("D_") and target in manifests:
            pairs.setdefault(old, []).append((target, new))
    from harness.match.members import distinct_image_data, distinct_overlay_objects

    image_groups = {}
    table_groups = {}
    for old, entries in pairs.items():
        if len(entries) < 2 or not re.fullmatch(r"D_[0-9A-F]{8}", old):
            continue
        owners = frozenset(target for target, _ in entries)
        if len(owners) == len(entries) and distinct_overlay_objects(
            root,
            manifests,
            owners,
            int(old[2:], 16),
            old,
            lambda path: (root / path).read_bytes(),
        ):
            table_groups[old] = owners
            continue
        if len(entries) != 2:
            continue
        (left, a), (right, b) = entries
        if a != b and distinct_image_data(
            root,
            manifests[left],
            manifests[right],
            int(old[2:], 16),
            old,
            lambda path: (root / path).read_bytes(),
        ):
            image_groups[old] = frozenset((left, right))
    from harness.match.string_views import preview_strings

    if not groups:
        table_groups.update(preview_strings(root, manifests, singles, census))
    plans = [
        _resolve(
            root,
            target,
            old,
            new,
            manifests=manifests,
            census=census,
            group=table_groups.get(old, image_groups.get(old, frozenset())),
            independent_objects=target in table_groups.get(old, ()),
            allow_noop=anchor,
            allocate=False,
        )
        for target, old, new, anchor in singles
    ]
    for group in groups:
        plans.extend(
            _group_plans(
                root,
                group["new"],
                group["members"],
                manifests=manifests,
                census=census,
                allocate=False,
            )
        )
    _allocate_filenames(plans, root)
    # Retained assembly can share a new weak origin only with its own group.
    # Detect unrelated source edits before compiling the full consumer census.
    origins = {}
    writes = set()
    for plan in plans:
        if plan.passed and plan.old != plan.new:
            paths = {item.relative_to(root).as_posix() for item in plan.files}
            writes.update(paths)
            if plan.weak_origin:
                origins.setdefault((plan.target, plan.weak_origin), set()).update(paths)
    for (target, origin), shared in origins.items():
        member = manifests[target]
        outside = (writes - shared).intersection(
            member.sources + member.support_sources
        )
        if outside:
            for plan in plans:
                if (plan.target, plan.weak_origin) == (target, origin):
                    plan.refuse(
                        "guarded-local",
                        f"retained assembly needs a separate batch from {min(outside)}",
                    )
    return plans


def plan_batch(root: Path, rows: list[dict]) -> dict:
    """Preview the same filename assignments used for guarded publication."""
    root = root.resolve()
    singles, groups, dropped = _batch_rows(rows)
    records = [
        _payload(root, plan, attempted=False)
        for plan in _batch_plans(root, singles, groups)
    ]
    for member in records[len(singles) :]:
        member["action"] = "rename-group"
    return {
        "operation": "naming",
        "action": "batch",
        "applied": False,
        "passed": all(record["passed"] for record in records),
        "records": records,
        "refusals": dropped
        + [
            {"target": record["scope"]["target"], **refusal}
            for record in records
            for refusal in record["refusals"]
        ],
    }


def apply_rows(
    root: Path,
    rows: list[dict],
    *,
    jobs: int = 4,
    reviewed: dict,
    timings: bool = False,
) -> dict:
    """Apply a batch: single rows share one manifest and compile pass, groups stay atomic."""
    root = root.resolve()
    singles, groups, dropped = _batch_rows(rows)

    def resolve():
        return _batch_plans(root, singles, groups)

    started = time.monotonic()
    if (
        not reviewed
        or not reviewed.get("passed")
        or reviewed.get("applied")
        or reviewed.get("refusals")
    ):
        raise ValueError("batch requires a successful unapplied preview")
    # Both routes resolve again under the writer lease and compare the reviewed identity.
    if _reviewed_foreign(reviewed):
        records, transaction = _apply_foreign_transaction(
            root,
            resolve,
            reviewed,
            action="batch",
            dropped=dropped,
            group_start=len(singles),
        )
        _stage("batch_apply", started)
        return _recorded_result(
            root,
            {
                "operation": "naming",
                "action": "batch",
                **({"timings": stage_timings()} if timings else {}),
                "applied": transaction is not None,
                "passed": transaction is not None,
                "records": records,
                "refusals": dropped
                + [
                    {"target": row["scope"]["target"], **refusal}
                    for row in records
                    for refusal in row["refusals"]
                ],
                **({"foreign_transaction": transaction} if transaction else {}),
            },
        )
    records, preservation = _apply_local_transaction(
        root, resolve, reviewed, dropped=dropped, group_start=len(singles)
    )
    _stage("batch_apply", started)
    return _recorded_result(
        root,
        {
            "operation": "naming",
            "action": "batch",
            **({"timings": stage_timings()} if timings else {}),
            "applied": bool(records) and all(record["applied"] for record in records),
            "passed": bool(records) and all(record["passed"] for record in records),
            "records": records,
            **preservation,
            "refusals": [
                {"target": record["scope"]["target"], **refusal}
                for record in records
                for refusal in record["refusals"]
            ],
        },
    )


def _tracked_source_paths(root: Path) -> set[Path]:
    """Reserve indexed sources and staged deletions during filename allocation."""
    if not (root / ".git").exists():
        return set()
    indexed = read_git(root, ["ls-files", "--cached", "-z", "--", SOURCE_ROOT])
    deleted = read_git(
        root,
        ["diff", "--cached", "--name-only", "--diff-filter=D", "-z", "--", SOURCE_ROOT],
    )
    return {root / name for name in (indexed + deleted).split("\0") if name}


def _allocate_filenames(plans: list[RenamePlan], root: Path) -> None:
    """Reserve the smallest free file suffix without changing symbol spellings."""
    moving = [plan for plan in plans if plan.passed and plan.renames]
    if not moving:
        return
    reserved = _tracked_source_paths(root)
    reserved.update(
        root / name
        for manifest in load_manifests_for(moving[0]).values()
        for name in (*manifest.sources, *manifest.support_sources)
    )
    for plan in moving:
        before, candidate = plan.renames[0]
        if before == candidate:
            continue
        number = 2
        while candidate in reserved or candidate.exists() or candidate.is_symlink():
            candidate = before.with_name(f"{plan.new}{number}{before.suffix}")
            number += 1
        plan.renames[0] = (before, candidate)
        reserved.add(candidate)


def _group_plans(
    root: Path,
    new: str,
    selections: list[tuple[str, str]],
    *,
    manifests=None,
    census=None,
    allocate: bool = True,
    max_files: int | None = None,
    max_targets: int | None = None,
) -> list[RenamePlan]:
    """Resolve every member of one shared spelling with the group in view."""
    targets = frozenset(
        normalize_target_id(target).value for target, _old in selections
    )
    if manifests is None:
        manifests = load_target_manifests(root)
    if census is None:
        census = cache(lambda: _census(root, manifests))
    plans = [
        _resolve(
            root,
            target,
            old,
            new,
            manifests=manifests,
            census=census,
            group=targets,
            allow_noop=True,
            allocate=False,
            max_files=max_files,
            max_targets=max_targets,
        )
        for target, old in selections
    ]
    _record_group_bytes(plans, root)
    if allocate:
        _allocate_filenames(plans, root)
    return plans


def plan_group(
    root: Path,
    new: str,
    selections: list[tuple[str, str]],
    *,
    manifests=None,
    max_files: int | None = None,
    max_targets: int | None = None,
) -> dict:
    """Dry run for one spelling shared by several targets."""
    root = root.resolve()
    plans = _group_plans(
        root,
        new,
        selections,
        manifests=manifests,
        max_files=max_files,
        max_targets=max_targets,
    )
    return {
        "operation": "naming",
        "action": "rename-group",
        "new": new,
        "applied": False,
        "passed": all(plan.passed for plan in plans) and len(plans) > 1,
        "members": [_payload(root, plan, attempted=False) for plan in plans],
        "refusals": [
            {"target": plan.target, **row} for plan in plans for row in plan.refusals
        ],
    }


def apply_group(
    root: Path,
    new: str,
    selections: list[tuple[str, str]],
    *,
    jobs: int = 4,
    max_files: int | None = None,
    max_targets: int | None = None,
    reviewed: dict | None = None,
) -> dict:
    """Apply one spelling to every member, or to none of them.

    Each member keeps its own write and proof; the group is atomic because a
    shared spelling half-applied leaves the family inconsistent.
    """
    root = root.resolve()
    plans = _group_plans(
        root, new, selections, max_files=max_files, max_targets=max_targets
    )
    payload = {
        "operation": "naming",
        "action": "rename-group",
        "new": new,
        "applied": False,
        "passed": False,
        "members": [],
        "refusals": [
            {"target": plan.target, **row} for plan in plans for row in plan.refusals
        ],
    }
    if not all(plan.passed for plan in plans) or len(plans) < 2:
        payload["members"] = [_payload(root, plan, attempted=False) for plan in plans]
        return _recorded_result(root, payload)

    if _reviewed_foreign(reviewed) or any(plan.foreign for plan in plans):

        def resolve():
            return _group_plans(
                root, new, selections, max_files=max_files, max_targets=max_targets
            )

        records, transaction = _apply_foreign_transaction(
            root, resolve, reviewed, action="rename-group", new=new
        )
        payload.update(
            members=records,
            applied=transaction is not None,
            passed=transaction is not None,
        )
        payload["refusals"] = [
            {"target": row["scope"]["target"], **refusal}
            for row in records
            for refusal in row["refusals"]
        ]
        if transaction:
            payload["foreign_transaction"] = transaction
        return _recorded_result(root, payload)
    records, preservation = _apply_local_transaction(
        root,
        lambda: _group_plans(
            root, new, selections, max_files=max_files, max_targets=max_targets
        ),
        reviewed,
        action="rename-group",
        new=new,
    )
    payload.update(
        **preservation,
        members=records,
        applied=bool(records) and all(row["applied"] for row in records),
    )
    payload["passed"] = payload["applied"]
    payload["refusals"] = [
        {"target": row["scope"]["target"], **finding}
        for row in records
        for finding in row["refusals"]
    ]
    return _recorded_result(root, payload)


def _source_after(plan: RenamePlan) -> Path | None:
    """The unit's path after the rename: only a renamed unit moves."""
    if plan.source is None:
        return None
    for before, after in plan.renames:
        if before == plan.source:
            return after
    return plan.source


def _measure(plan: RenamePlan, source: Path | None) -> dict:
    """Measure live inputs; a rename must leave this result identical."""
    if source is None or plan.address is None:
        return {
            "selector": f"{plan.target}@0x{plan.address:08X}"
            if plan.address is not None
            else None,
            "state": "unavailable",
            "reason": "no authored unit to compile; spelling-only validation is not a native measurement",
        }
    # The manifest lists claimed unit paths, so it must describe the tree as it
    # is now: a rename has already moved the file this measurement reads.
    manifest = plan.manifest
    payload = match_target_source(
        plan.root, manifest, plan.address, source, diagnostics=False
    )
    result = {
        "selector": f"{plan.target}@0x{plan.address:08X}",
        "exact": bool(payload.get("exact_match")),
        "byte_match": payload.get("byte_match"),
        "original_size": payload.get("original_size"),
        "current_size": payload.get("current_size"),
        "size_delta": payload.get("size_delta"),
        "status": payload.get("status"),
    }
    return result


class _Journal:
    """Record every byte a transaction replaces, so any failure restores the tree.

    A rename touches the owning target, the foreign units that spell the same name
    and the files it moves. Reversing those writes one at a time is how a partial
    rename survived a failed group, so each path is captured before it is written and
    the whole journal is replayed on failure.
    """

    def __init__(self, root: Path) -> None:
        self.root = root
        self.entries: dict[Path, bytes | None] = {}

    def capture(self, path: Path) -> None:
        if path in self.entries:
            return
        self.entries[path] = path.read_bytes() if path.is_file() else None

    def write_text(self, path: Path, text: str) -> None:
        self.capture(path)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")

    def move(self, before: Path, after: Path) -> None:
        self.capture(before)
        self.capture(after)
        before.rename(after)

    def rollback(self) -> list[str]:
        restored = []
        for path, content in reversed(list(self.entries.items())):
            try:
                if content is None:
                    if path.exists():
                        path.unlink()
                elif not path.exists() or path.read_bytes() != content:
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(content)
                restored.append(path.relative_to(self.root).as_posix())
            except OSError:
                restored.append(f"{path}: unconfirmed")
        return restored


def _weak_origin_line(plan):
    return f"WEAK_SYMBOL_AT({plan.new}, 0x{plan.address:08x});\n"


def _raw_map_line(plan):
    return f"{plan.new} = 0x{plan.address:08X};\n"


def _raw_map_insertion(plan, text):
    from harness.domain.symbols import MapSymbol, format_map, parse_map

    rows = parse_map(text)
    if format_map(rows) != text:
        raise ValueError("raw data rename requires a canonical target map")
    post = format_map([*rows, MapSymbol(plan.address, plan.new)])
    line = _raw_map_line(plan)
    start = post.index(line)
    if post[:start] + post[start + len(line) :] != text:
        raise ValueError("raw data rename would change other map entries")
    end = text.index("\n", start) + 1 if start < len(text) else start
    return start, end, line + text[start:end]


def _owned_replacements(plan, path, text, source_name, target_name):
    """Return owned rewrite spans in the original text's coordinate space."""
    forward = source_name == plan.old
    if (
        plan.raw_argument
        and not plan.mapped_argument
        and path == map_path(plan.root, plan.target)
    ):
        if not forward or (text and not text.endswith("\n")):
            raise ValueError("unexpected raw data map input")
        return [_raw_map_insertion(plan, text)]
    if plan.target_section and path == plan.root / plan.raw_argument:
        from .raw_data import section_bounds

        first, last = section_bounds(text, plan.target_section)
        return [
            (match.start(), match.end(), target_name)
            for match in _boundary(source_name).finditer(text, first, last)
        ]
    if plan.weak_origin and path == plan.root / plan.weak_origin:
        line = _weak_origin_line(plan)
        if forward and text.endswith("\n") and not _boundary(plan.new).search(text):
            return [(len(text), len(text), line)]
        if not forward and text.endswith(line):
            return [(len(text) - len(line), len(text), "")]
        raise ValueError("unexpected weak origin source for retained function")
    spans = []
    for before, after in plan.renames:
        old_path, new_path = (
            item.relative_to(plan.root).as_posix() for item in (before, after)
        )
        if not forward:
            old_path, new_path = new_path, old_path
        spans.extend(
            (match.start(), match.end(), new_path)
            for match in re.finditer(re.escape(old_path), text)
        )
    if (
        forward
        and plan.source is not None
        and plan.renames
        and path == plan.root / CONFIGURATION_PATH
    ):
        old_key = _unit_key(plan.root, plan.source)
        new_key = _unit_key(plan.root, plan.renames[0][1])
        spans.extend(
            (match.start(), match.end(), new_key)
            for match in re.finditer(re.escape(old_key), text)
        )
    occupied = tuple((first, last) for first, last, _ in spans)
    masked = mask_c_text(text)
    token_spans = list(_boundary(source_name).finditer(text))
    if forward:
        for alias, paths in plan.owned_aliases.items():
            if path in paths:
                token_spans.extend(_boundary(alias).finditer(masked))
    for match in token_spans:
        if not any(
            first < match.end() and match.start() < last for first, last in occupied
        ):
            spans.append((match.start(), match.end(), target_name))
    return sorted(set(spans))


def compose_owned_rename_plans(root: Path, plans: list[RenamePlan]) -> CombinedEdit:
    """Capture exact owned edit spans and move destinations for a combined view."""
    before, replacements, moves = {}, [], []
    additions = {}
    with InputBatch(root) as batch:
        for plan in plans:
            if not plan.passed or plan.root != root:
                raise ValueError(
                    "combined rename includes a refused or foreign-root plan"
                )
            if plan.old == plan.new:
                continue
            # The combined view must cover every edited file, including the
            # foreign consumers whose own-target headers carry the declaration.
            foreign_paths = {
                root / rel for files in plan.foreign.values() for rel in files
            }
            paths = (
                {path for pair in plan.renames for path in pair}
                | set(plan.files)
                | foreign_paths
            )
            for path in sorted(paths):
                name = path.relative_to(root).as_posix()
                _, data = batch.read(path, max_bytes=64 << 20, single_link=True)
                if before.setdefault(name, data) != data:
                    raise ValueError(f"combined owned PRE input changed: {name}")
                if path not in plan.files and path not in foreign_paths:
                    continue
                if data is None:
                    raise ValueError(f"combined owned edit disappeared: {name}")
                text = data.decode("utf-8")
                for first, last, replacement in _owned_replacements(
                    plan, path, text, plan.old, plan.new
                ):
                    if first == last:
                        additions.setdefault(name, []).append(replacement)
                        continue
                    replacements.append(
                        Replacement(
                            name,
                            len(text[:first].encode()),
                            len(text[:last].encode()),
                            text[first:last].encode(),
                            replacement.encode(),
                        )
                    )
            moves.extend(
                tuple(path.relative_to(root).as_posix() for path in pair)
                for pair in plan.renames
            )

        for name, lines in additions.items():
            end = len(before[name])
            replacements.append(
                Replacement(name, end, end, b"", "".join(lines).encode())
            )
        return compose_edits(before, replacements, moves)


def _check_apply_identity(root, reviewed, current):
    """Never downgrade a reviewed foreign plan to the local writer."""
    from .evidence import verify_pre

    if _reviewed_foreign(reviewed):
        raise ValueError("reviewed foreign preview cannot be routed to local apply")
    if reviewed is None:
        return
    if (
        reviewed.get("applied")
        or not reviewed.get("passed")
        or preview_identity(reviewed) != preview_identity(current)
    ):
        raise ValueError("local transaction differs from the reviewed preview")
    if "pre_capture" in reviewed:
        verify_pre(root, reviewed["pre_capture"], reviewed)


def _transaction_records(root, plans, group_start, *, published=None, proofs=None):
    """Check each edited reference at its destination in the combined publication."""
    result = []
    for index, plan in enumerate(plans):
        row = _payload(
            root,
            plan,
            published=published,
            attempted=True,
            proof=proofs.get(id(plan), ()) if proofs else (),
        )
        if group_start is not None and index >= group_start:
            row["action"] = "rename-group"
        check = row["owned_spelling_check"]
        if published is not None and (
            not check["checked"] or check["old_spelling_remaining"]
        ):
            raise ValueError(
                f"combined publication did not pass the owned spelling check: {plan.target} {plan.old}"
            )
        result.append(row)
    return result


def _apply_local_transaction(
    root, resolve, reviewed, *, action="batch", new=None, dropped=(), group_start=None
):
    """Measure and publish one verified byte plan for any local apply route."""
    plans = []
    measured = []
    proofs = {}
    final_records = []
    with stable_sources(root):
        try:
            plans = resolve()
            if not plans or dropped or not all(plan.passed for plan in plans):
                raise ValueError("local batch has refused or missing rows")
            current = [_payload(root, plan, attempted=False) for plan in plans]
            if group_start is not None:
                for row in current[group_start:]:
                    row["action"] = "rename-group"
            preview = {"operation": "naming", "action": action, "refusals": []}
            if action == "rename":
                preview = current[0]
            elif action == "rename-group":
                preview.update(new=new, members=current)
            else:
                preview["records"] = current
            _check_apply_identity(root, reviewed, preview)
            census = _guarded_route(root, plans, resolve=resolve, reviewed=reviewed)
            if any(plan.foreign for plan in plans):
                raise ValueError("guarded batch closure requires atomic foreign apply")
            measured = [
                (plan, _measure(plan, plan.source))
                for plan in plans
                if plan.old != plan.new and not plan.target_section
            ]
            verify_census_current(root, next(iter(census.values())))
            if reviewed and "pre_capture" in reviewed:
                from .evidence import verify_pre

                verify_pre(root, reviewed["pre_capture"], reviewed)
            shared = next(iter(census.values()))
            planned = shared["owned_composition"]
            preservation = shared.get("consumer_proof")
            report = (
                {"consumer_preservation": _preservation_report(preservation)}
                if preservation is not None
                else {}
            )
            _verify_reviewed_composition(root, reviewed, planned)

            def final_check():
                manifests = load_target_manifests(root) if measured else {}
                if plans[0].target_section:
                    proofs[id(plans[0])] = preservation.proofs[plans[0].target][
                        "records"
                    ]
                for plan, before in measured:
                    if plan.old == plan.new:
                        continue
                    plan.manifests = manifests
                    plan.manifest = manifests[plan.target]
                    after = _measure(plan, _source_after(plan))
                    if after != before:
                        raise ValueError(
                            f"local native measurement changed: {plan.target} {plan.old}"
                        )
                    proofs[id(plan)] = (before, after)
                if preservation is not None:
                    preservation.verify_current(root, published=True)
                final_records.extend(
                    _transaction_records(
                        root, plans, group_start, published=planned, proofs=proofs
                    )
                )

            def verify_current():
                _verify_reviewed_composition(root, reviewed, planned)
                if preservation is not None:
                    preservation.verify_current(root)
                verify_census_current(root, next(iter(census.values())))
                _validate_combined_destinations(root, plans, combined=planned)

            publish_combined(
                root, planned, verify_current=verify_current, verify_final=final_check
            )
        except (
            OSError,
            RuntimeError,
            ValueError,
            KeyError,
            TypeError,
            yaml.YAMLError,
        ) as error:
            for plan in plans:
                plan.refuse("guarded-local", str(error))
            return _transaction_records(root, plans, group_start), {}
    return final_records, report


def _reviewed_foreign(preview):
    if preview is None:
        return False
    return bool(
        preview.get("foreign")
        or preview.get("refused_foreign")
        or any(
            _reviewed_foreign(row)
            for key in ("records", "members")
            for row in preview.get(key, ())
        )
    )


def _validate_combined_destinations(root, plans, *, combined=None):
    """Validate target-qualified destinations and the composed owned maps."""
    from harness.domain.symbols import (
        load_target_bindings,
        parse_map,
        parse_weak_symbol_bindings,
    )

    destinations = {}
    for plan in plans:
        key = plan.target, plan.new.casefold()
        if destinations.setdefault(key, plan.address) != plan.address:
            raise ValueError(
                f"combined rename repeats a destination at another address: {plan.target} {plan.new}"
            )
    if combined is None:
        combined = compose_owned_rename_plans(root, plans)
    for name, data in combined.after.items():
        if name.endswith(f"/{TARGET_SYMBOLS_NAME}") and data is not None:
            parse_map(data.decode("utf-8"), source=name)
    from harness.domain.sdk_map import load_sdk_map, project_symbols, sdk_map_path

    shared = load_map(shared_map_path(root))
    sdk = load_sdk_map(sdk_map_path(root))

    def read(name):
        path = root / name
        return path.read_bytes() if path.is_file() else None

    post_manifests, post = load_planned_manifests(root, combined, read)

    def captured(path):
        return post(path.relative_to(root).as_posix())

    for plan in plans:
        if plan.old == plan.new:
            continue
        inherited = shared + project_symbols(
            sdk,
            target=plan.target,
            space=plan.manifest.psyq_space,
            manifests=plan.manifests,
        )
        targets = [(plan.target, inherited)] + [
            (
                owner,
                shared
                + project_symbols(
                    sdk,
                    target=owner,
                    space=plan.manifests[owner].psyq_space,
                    manifests=plan.manifests,
                ),
            )
            for owner in plan.inserts
        ]
        for owner, symbols in targets:
            manifest = plan.manifest if owner == plan.target else plan.manifests[owner]

            for support in manifest.support_sources:
                path = root / support
                if path.suffix == ".c" and support != manifest.psyq_source:
                    current = path.read_bytes() if path.is_file() else None
                    if current is not None:
                        old_bindings = parse_weak_symbol_bindings(
                            current.decode("utf-8")
                        )
                        if any(
                            name.casefold() == plan.new.casefold()
                            and address != plan.address
                            for name, address in old_bindings.items()
                        ):
                            raise ValueError(
                                f"combined destination would override a reviewed support binding: {owner} {plan.new}"
                            )
            effective = load_target_bindings(
                root,
                post_manifests[owner],
                read_file=captured,
                manifests=post_manifests,
            )
            if any(
                name.casefold() == plan.new.casefold() and address != plan.address
                for name, address in effective.items()
            ):
                raise ValueError(
                    f"combined destination conflicts with composed binding: {owner} {plan.new}"
                )
            if any(
                row.canonical_name.casefold() == plan.new.casefold()
                and row.address != plan.address
                for row in symbols
            ):
                raise ValueError(
                    f"combined destination would override an effective binding: {owner} {plan.new}"
                )


def _retained_function(root, plan, layout, boundary, composition, read, peers, units):
    """Prove a map and Splat rename of an unclaimed original function."""
    from harness.common.lexicon import c_preprocessing_tokens
    from harness.domain.claims import collect_manifest_source_addresses
    from harness.domain.functions import parse_function_records
    from harness.domain.layout import parse_splat_text
    from harness.domain.psx import payload_for
    from harness.domain.symbols import (
        load_target_bindings,
        parse_map,
        parse_weak_symbol_bindings,
    )

    from harness.familiars.calls import external_prototype, isolated_prototype

    manifest = plan.manifest
    address = plan.address
    path = map_path(root, plan.target).relative_to(root).as_posix()

    origin = plan.weak_origin
    declaration = False
    references = {}
    owned = {item.relative_to(root).as_posix() for item in plan.files}
    claims = set(manifest.sources + manifest.support_sources)
    if origin is None:
        candidates = [
            name
            for name in manifest.support_sources
            if name.endswith(".c")
            and name != manifest.psyq_source
            and parse_weak_symbol_bindings(mask_c_text(read(name).decode())).get(
                plan.old
            )
            == address
        ]
        if plan.old.startswith("func_"):
            raise ValueError("raw retained function requires a new weak origin")
        if len(candidates) == 1 and candidates[0].endswith("_symbols.c"):
            origin = candidates[0]
        elif not candidates and owned & claims:
            from harness.match.storage import local_alias_claim

            declarations = owned & claims
            origin = min(declarations)
            for source in sorted(declarations):
                text = composition.before[source].decode()
                unit = units.get(source)
                if not unit:
                    raise ValueError("retained prototype has no compiled unit")
                isolated = len(declarations) == 1 and isolated_prototype(
                    unit, text, plan.old, address
                )
                for phase, spelling in (
                    (composition.before, plan.old),
                    (composition.after, plan.new),
                ):
                    content = phase[source].decode()
                    masked = mask_c_text(content)
                    if (
                        len(_boundary(spelling).findall(masked))
                        != (1 if isolated else 2)
                        or external_prototype(content, masked, spelling, address)
                        is None
                        or not parse_function_records(content, validate_progress=False)
                    ):
                        raise ValueError(
                            "retained function lacks a unique tagged prototype"
                        )
                if isolated:
                    continue
                claim = local_alias_claim(
                    root,
                    manifest,
                    source,
                    unit,
                    plan.old,
                    address,
                    read,
                    functions={plan.old: address},
                    require_storage=True,
                )
                if (
                    not claim
                    or claim["kind"] not in {"call", "pointer"}
                    or claim["address"] != address
                ):
                    raise ValueError(f"unverified retained reference: {source}")
                references[source] = claim
            declaration = True
        else:
            raise ValueError("retained function requires one existing origin")
    elif boundary.function_address != address:
        raise ValueError(
            "new weak origin requires an address-labelled assembly boundary"
        )
    additions = [
        peer
        for peer in peers
        if plan.weak_origin
        and peer.target == plan.target
        and peer.weak_origin == plan.weak_origin
    ]
    shared_files = set()
    prototypes = set()
    if additions:
        from harness.domain.tags import parse_declaration_source_tag
        from harness.familiars.calls import local_header_site, has_local_prototype
        from harness.match.members import local_handler_pointer
        from harness.match.storage import local_alias_claim

        for peer in additions:
            shared_files.update(
                item.relative_to(root).as_posix() for item in peer.files
            )
        for source in owned & claims - {origin}:
            text = composition.before[source].decode()
            masked = mask_c_text(text)
            if not _boundary(plan.old).search(masked):
                continue
            unit = units.get(source)
            if (
                unit
                and len(_boundary(plan.old).findall(masked)) == 2
                and (
                    pointer := local_handler_pointer(
                        root, manifest, source, unit, plan.old, address, read
                    )
                )
            ):
                references[source] = pointer
                continue
            claim = unit and local_alias_claim(
                root,
                manifest,
                source,
                unit,
                plan.old,
                address,
                read,
                functions={plan.old: address},
                require_storage=True,
                direct_only=True,
            )
            header = unit and local_header_site(unit, plan.old, manifest)
            if header:
                name, _ = header
                if name not in owned or not has_local_prototype(
                    unit, plan.old, manifest, read, typed_argument=True
                ):
                    raise ValueError(f"unverified retained prototype: {source}")
                for phase, spelling in (
                    (composition.before, plan.old),
                    (composition.after, plan.new),
                ):
                    content = phase[name].decode()
                    if (
                        len(_boundary(spelling).findall(mask_c_text(content))) != 1
                        or parse_declaration_source_tag(content, spelling) != address
                    ):
                        raise ValueError(f"ambiguous retained prototype: {name}")
                prototypes.add(name)
            if (
                not claim
                or claim["kind"] != "call"
                or claim["address"] != address
                or not claim["sites"]
                or len(claim["sites"]) != len(claim["lines"])
                or len(_boundary(plan.old).findall(masked))
                != (
                    2
                    if plan.old in unit.get("expanded_calls", {})
                    else len(claim["sites"]) + (0 if header else 1)
                )
                or (plan.old in unit["external_counts"] and not header)
            ):
                raise ValueError(f"unverified retained call: {source}")
            if plan.old in unit.get("expanded_calls", {}):
                claim["template_argument"] = True
            references[source] = claim
    labels = {path, manifest.splat, origin, *references, *prototypes}
    if (
        boundary.kind != "asm"
        or boundary.virtual_start != address
        or boundary.source is not None
        or boundary.name != plan.old
        or boundary.virtual_end is None
        or (address | boundary.virtual_end) & 3
        or not labels <= owned <= composition.before.keys()
        or not owned - labels <= claims
        or (claims & composition.before.keys()) - owned - shared_files
        # Only owned claim files receive the C text processing below; an
        # unowned assembly support unit (for example a startup .s file) is
        # never edited and must not block the retained rename.
        or not all(name.endswith(".c") for name in owned & claims)
    ):
        raise ValueError("retained function requires an isolated assembly boundary")
    # Each peer proves its own original span, callers and native export.
    entries = {(address, plan.old): plan.new}
    entries.update({(peer.address, peer.old): peer.new for peer in additions})
    if not declaration and not plan.weak_origin:
        for peer in peers:
            if peer is plan or peer.target != plan.target or peer.source is not None:
                continue
            other = layout.find_boundary_at(peer.address)
            if (
                other
                and other.kind == "asm"
                and other.name == peer.old
                and not peer.weak_origin
                and {item.relative_to(root).as_posix() for item in peer.files} == labels
            ):
                entries[peer.address, peer.old] = peer.new
    renames = {old: new for (_, old), new in entries.items()}

    def substitute(text):
        return re.sub(r"\b[A-Za-z_]\w*\b", lambda m: renames.get(m[0], m[0]), text)

    for name in owned:
        before = composition.before[name]
        expected = (
            before + "".join(_weak_origin_line(peer) for peer in additions).encode()
            if name == plan.weak_origin
            else before.replace(plan.old.encode(), plan.new.encode(), 1)
        )
        if name in references:
            expected = substitute(before.decode()).encode()
        elif name == manifest.splat or (
            name != plan.weak_origin and name in labels and len(renames) > 1
        ):
            if name != manifest.splat and any(
                len(_boundary(old).findall(before.decode())) != 1 for old in renames
            ):
                raise ValueError("ambiguous shared retained function label")
            expected = substitute(before.decode()).encode()
        elif name not in labels:
            text = before.decode()
            updated = substitute(text)
            if (
                not _boundary(plan.old).search(text)
                or updated == text
                or c_preprocessing_tokens(text) != c_preprocessing_tokens(updated)
            ):
                raise ValueError(f"retained label would edit active C: {name}")
            expected = updated.encode()
        if read(name) != before or expected != composition.after[name]:
            raise ValueError("unexpected retained function label or origin edit")
    post = parse_splat_text(
        composition.after[manifest.splat].decode(),
        manifest.load_address,
        origin=manifest.splat,
    )

    def renamed(item):
        behavior = item.behavior
        if behavior:
            behavior = substitute(behavior)
        return replace(
            item,
            name=entries.get((item.virtual_start, item.name), item.name)
            if item.kind == "asm"
            else item.name,
            behavior=behavior,
        )

    if post.boundaries != tuple(renamed(item) for item in layout.boundaries):
        raise ValueError("retained function layout changed")
    for phase, spelling in (
        (composition.before, plan.old),
        (composition.after, plan.new),
    ):
        rows = parse_map(phase[path].decode(), source=path)
        bindings = load_target_bindings(
            root,
            manifest,
            read_file=lambda file: (
                phase[relative]
                if (relative := file.relative_to(root).as_posix()) in phase
                else read(relative)
            ),
        )
        if [
            r.name
            for r in rows
            if r.address == address and not r.is_alias and not r.symbol_type
        ] != [spelling] or {
            key for key, value in bindings.items() if value == address
        } != {spelling}:
            raise ValueError("retained function has an ambiguous binding")
    claims = collect_manifest_source_addresses(
        root,
        manifest,
        read_source=lambda file: read(file.relative_to(root).as_posix()).decode(),
    )
    if any(address <= pc < boundary.virtual_end for _, pc in claims):
        raise ValueError("retained function overlaps an authored claim")
    binary = read(manifest.binary)
    payload = payload_for(binary, manifest.load_address, binary_name=manifest.binary)
    digest, size = layout.reviewed_range_identity(payload, binary=binary)[address]
    return {
        "address": address,
        "size": size,
        "original_sha256": digest,
        "origin": origin,
        "declaration": declaration,
        "references": references,
        "members": sorted(f"{plan.target}@{pc:08x}" for _, pc in claims),
    }


def _edited_macro_bodies(root: Path, edits: set[str], old: str) -> dict[str, set[str]]:
    """Token sets of edited-header ``#define`` bodies that contain `old`.

    A call site such as ``WORKAREA_RESET(name)`` expands its header's macro
    body, so the occurrence is rewritten through the definition edit rather
    than at the invocation line. Map each such macro's name to its body
    tokens once for the owned-consumer proof.
    """
    from harness.common.lexicon import mask_c_text
    from harness.macros.facts import parse_macro_file

    bodies: dict[str, set[str]] = {}
    for header in sorted(edits):
        if not header.endswith(".h"):
            continue
        try:
            definitions = parse_macro_file(root / header)
        except (OSError, ValueError, UnicodeDecodeError):
            continue
        for definition in definitions:
            tokens = set(re.findall(r"[A-Za-z_]\w*", mask_c_text(definition.body)))
            if old in tokens:
                bodies.setdefault(definition.name, tokens)
    return bodies


def _macro_occurrences(
    root: Path, source: str, unit: dict, bodies: dict[str, set[str]]
) -> dict[str, set[str]]:
    """Map expanded source lines to selected names inherited from macro bodies."""
    from harness.common.lexicon import mask_c_text

    if not bodies:
        return {}
    try:
        authored = (root / source).read_text(encoding="utf-8").splitlines()
    except (OSError, UnicodeDecodeError):
        return {}
    covered: dict[str, set[str]] = {}
    for line, counts in unit.get("expanded_counts", {}).items():
        number = int(line)
        if not 0 < number <= len(authored):
            continue
        text = mask_c_text(authored[number - 1])
        for invocation in re.findall(r"\b([A-Za-z_]\w*)\s*\(", text):
            tokens = bodies.get(invocation)
            if tokens:
                inherited = tokens & set(counts)
                if inherited:
                    covered.setdefault(line, set()).update(inherited)
    return covered


def _verify_owned_census(
    root, plan, census, *, combined_proof=False, composition=None, peers=()
):
    """Reject native consumers the literal owned write plan does not cover."""
    aliases = {
        name: {path.relative_to(root).as_posix() for path in paths}
        for name, paths in plan.owned_aliases.items()
    }
    edits = {path.relative_to(root).as_posix() for path in plan.files}
    header_edits = {}
    retained = set()
    scratch = None
    scalar_templates = {}
    # A retained_sha256 transfer pins an unchanged assembly range and carries
    # no source attribution: its numeric JAL has no literal for this rename
    # to rewrite, so it stays in the receipt without a caller edit.
    retained_callers = {
        s["site"]
        for s in census.get("owned_sites", ())
        if "retained_sha256" in s and s.get("source") is None
    }
    if combined_proof and composition is not None:
        from harness.match.storage import capture_data_binding, is_external_field

        # Foreign consumers do not drop the supplier's retained-assembly
        # treatment: a weak-origin function still proves its retained caller
        # boundaries and weak declaration through the retained-function path.
        if (
            not plan.foreign
            or plan.weak_origin
            or any("bin_start" in site for site in census.get("owned_sites", ()))
        ):
            from harness.domain.layout import parse_splat_text

            with InputBatch(root) as inputs:

                def read(name):
                    _, data = inputs.read(
                        root / name, max_bytes=64 << 20, single_link=True
                    )
                    state = (
                        None
                        if data is None
                        else {"sha256": hashlib.sha256(data).hexdigest()}
                    )
                    if name in census["inputs"] and census["inputs"][name] != state:
                        raise ValueError(
                            f"data storage input differs from guarded census: {name}"
                        )
                    return data

                manifest = plan.manifest
                layout = parse_splat_text(
                    read(manifest.splat).decode(),
                    manifest.load_address,
                    origin=manifest.splat,
                )
                boundary = layout.find_containing_boundary(plan.address)
                # A raw, unclaimed assembly range contributes original bytes.
                # Require its complete Splat boundary to survive the edit.
                if (
                    boundary is not None
                    and boundary.virtual_start == plan.address
                    and (
                        (boundary.kind == "c" and plan.source is not None)
                        or (boundary.kind == "asm" and plan.source is None)
                    )
                    and manifest.splat in composition.after
                    and any(
                        "retained_sha256" in site
                        for site in census.get("owned_sites", ())
                    )
                ):
                    post_layout = parse_splat_text(
                        composition.after[manifest.splat].decode(),
                        manifest.load_address,
                        origin=manifest.splat,
                    )
                    for site in census["owned_sites"]:
                        if "retained_sha256" not in site:
                            continue
                        start = (
                            site["bin_start"]
                            if "bin_start" in site
                            else site["function"]
                        )
                        caller = layout.find_boundary_at(start)
                        if caller and caller.kind == "asm" and not caller.source:
                            # The caller can have its own verified rename in this batch.
                            for peer in peers:
                                if (
                                    peer.target == plan.target
                                    and peer.address == start
                                    and peer.weak_origin
                                    and peer.old == caller.name
                                ):
                                    caller = replace(caller, name=peer.new)
                                    break
                        if caller is None or caller != post_layout.find_boundary_at(
                            start
                        ):
                            raise ValueError("retained caller boundary changed")
                        retained_callers.add(site["site"])
                if (
                    boundary is not None
                    and boundary.kind == "asm"
                    and plan.source is None
                ):
                    census["retained_function"] = _retained_function(
                        root,
                        plan,
                        layout,
                        boundary,
                        composition,
                        read,
                        peers,
                        census["units"],
                    )
                if (boundary is not None and not boundary.is_function) or (
                    boundary is None and is_external_field(manifest, plan.address, read)
                ):
                    data = capture_data_binding(
                        root,
                        manifest,
                        plan.address,
                        plan.old,
                        read,
                        manifests=plan.manifests,
                        word=census.get("word_views", False),
                    )
                    retained.update(data["aliases"])
                    if data["kind"] == "scratchpad-pointer":
                        scratch = data
                    if data["kind"] == "resident-scalar":
                        scalar_templates = data["template_lines"]
        for span in composition.replacements:
            name = span.original.decode("utf-8")
            if (
                span.path in edits
                and Path(span.path).suffix == ".h"
                and (name == plan.old or span.path in aliases.get(name, ()))
                and span.replacement == plan.new.encode()
            ):
                line = str(
                    composition.before[span.path].count(b"\n", 0, span.start) + 1
                )
                header_edits.setdefault(span.path, {}).setdefault(line, Counter())[
                    name
                ] += 1
    macro_bodies = _edited_macro_bodies(root, edits, plan.old)
    for source, unit in sorted(census["units"].items()):
        if unit["target"] != plan.target:
            continue
        observed = set().union(
            *(
                unit[key]
                for key in (
                    "mentions",
                    "expanded_mentions",
                    "assembly_mentions",
                    "dependency_mentions",
                )
            )
        )
        observed -= retained
        if combined_proof and source in edits:
            from harness.familiars.calls import sibling_hook

            reference = (
                census.get("retained_function", {})
                .get("references", {})
                .get(source, {})
            )
            observed.difference_update(
                name
                for name, claim in census.get("local_aliases", {})
                .get(source, {})
                .items()
                if claim["owner"] == plan.target
                and name != plan.old
                and sibling_hook(claim, reference)
            )
        if combined_proof and source not in edits:
            # The paired native proof checks every local alias in both views.
            observed.difference_update(
                name
                for name, claim in census.get("local_aliases", {})
                .get(source, {})
                .items()
                if name != plan.old
                and claim["owner"] == plan.target
                and claim["address"] != plan.address
                and (
                    claim["kind"] in {"call", "function"}
                    or (
                        claim["kind"] == "pointer"
                        and "slot" in claim
                        and "slot_address" in claim
                    )
                    or (
                        claim["kind"] == "data"
                        and claim.get("storage")
                        and name in unit.get("expanded_tables", ())
                    )
                )
            )
        if not observed:
            continue
        editable = {plan.old} | {
            name for name, paths in aliases.items() if source in paths
        }
        if not combined_proof and (
            plan.source is None or source != plan.source.relative_to(root).as_posix()
        ):
            raise ValueError(
                f"local rename would edit a consumer outside its verified native member: {plan.target} {source}"
            )
        reference = (
            census.get("retained_function", {}).get("references", {}).get(source, {})
        )
        argument = combined_proof and reference.get("template_argument")
        if (
            source in scalar_templates
            and source in edits
            and plan.old in unit["assembly_mentions"]
        ):
            line = scalar_templates[source]
            authored = unit["authored_counts"]
            argument = authored.get(line, {}).get(plan.old) == 1 and all(
                index == line
                or counts.get(plan.old, 0) <= authored.get(index, {}).get(plan.old, 0)
                for index, counts in unit["expanded_counts"].items()
            )
        ranked = observed & editable
        # For pointer macros the combined check pairs every expansion line,
        # original access and native relocation in both compiler views.
        pointer = (
            scratch
            and source in scratch["consumers"]
            and plan.old in unit["assembly_mentions"]
            and (source in edits or source in scratch["indirect"])
        )
        if argument or pointer:
            # The paired proof checks expansions and native references.
            ranked.discard(plan.old)
        authored_counts = unit.get("authored_counts", {})
        # An occurrence inherited from an edited macro body is rewritten
        # through the definition, not at the invocation line.
        macro_occurrences = _macro_occurrences(root, source, unit, macro_bodies)
        if any(
            count > authored_counts.get(line, {}).get(name, 0)
            for line, counts in unit.get("expanded_counts", {}).items()
            for name, count in counts.items()
            if name in ranked and name not in macro_occurrences.get(line, ())
        ):
            raise ValueError(
                f"guarded owned consumer adds an unedited expanded occurrence: {plan.target} {source}"
            )
        external = {
            name: value
            for name, value in unit.get("external_counts", {}).items()
            if name in observed
        }
        covered = {}
        for header, lines in unit.get("expanded_headers", {}).items():
            for line, counts in lines.items():
                reviewed = header_edits.get(header, {}).get(line, {})
                for name, count in counts.items():
                    if name in external and count <= reviewed.get(name, 0):
                        covered[name] = covered.get(name, 0) + count
        direct = observed & (
            set(unit["mentions"])
            | set(unit["assembly_mentions"])
            | set().union(
                *(counts.keys() for counts in unit.get("expanded_counts", {}).values())
            )
        )
        unattributed = set(unit.get("unattributed_expansion", ())) & observed
        if argument or pointer:
            unattributed.discard(plan.old)
        for names in macro_occurrences.values():
            unattributed -= names
        if pointer and source not in edits and plan.old in covered:
            direct.discard(plan.old)
        if (
            combined_proof
            and plan.source is None
            and plan.old in unit.get("expanded_tables", ())
            and plan.old in unit["assembly_mentions"]
        ):
            unattributed.discard(plan.old)
        if (
            plan.source == root / source
            and unit.get("expanded_definitions", {}).get(plan.old) == plan.address
            and plan.old in unit["assembly_mentions"]
        ):
            unattributed.discard(plan.old)
        if (
            covered != external
            or direct
            and source not in edits
            or unattributed
            or unit["dependency_mentions"]
            or not source.endswith((".c", ".s", ".S") if combined_proof else ".c")
            or direct - editable
            or direct - set(unit["mentions"])
            or observed - direct - covered.keys()
        ):
            raise ValueError(
                f"guarded owned consumer has no reviewed literal edit: {plan.target} {source}"
            )
    for transfer in census.get("owned_sites", ()):
        if transfer["site"] in retained_callers:
            continue
        if transfer.get("function") == plan.address and plan.source is not None:
            continue
        if (
            combined_proof
            and transfer["source"] in edits
            and transfer["source"] in census["units"]
        ):
            continue
        raise ValueError(
            f"guarded owned transfer has no reviewed caller edit: {plan.target} 0x{transfer['site']:08X}"
        )


def _verify_reviewed_composition(root, reviewed, owned_pre):
    if not reviewed or "pre_capture" not in reviewed:
        return
    from .evidence import verify_pre

    captured = {
        row["path"]: row.get("sha256") if row["exists"] else None
        for row in reviewed["pre_capture"]["files"]
    }
    for name, data in owned_pre.before.items():
        if name not in captured or captured[name] != (
            None if data is None else hashlib.sha256(data).hexdigest()
        ):
            raise ValueError(f"composed PRE differs from reviewed capture: {name}")
    verify_pre(root, reviewed["pre_capture"], reviewed)


def _verify_planned_expansions(root, plans, census, planned):
    """Refuse old active spellings left behind by a configured planned edit."""
    sources_by_row = {}
    for plan in plans:
        if plan.old == plan.new:
            continue
        view = census[plan.target, plan.address, plan.old]
        owned = {path.relative_to(root).as_posix() for path in plan.files}
        sources = {
            source
            for source, unit in view["units"].items()
            if unit["target"] == plan.target
            and (
                source in owned or owned.intersection(unit.get("expanded_headers", {}))
            )
            and source.endswith(".c")
            and any(
                unit[key]
                for key in ("mentions", "expanded_mentions", "assembly_mentions")
            )
        }
        aliases = {
            path.relative_to(root).as_posix(): set()
            for paths in plan.owned_aliases.values()
            for path in paths
        }
        for spelling, paths in plan.owned_aliases.items():
            for path in paths:
                aliases[path.relative_to(root).as_posix()].add(spelling)
        sources.update(name for name in aliases if name.endswith(".c"))
        sources_by_row[plan.target, plan.address, plan.old] = {
            planned.moves.get(source, source): {
                plan.old,
                *aliases.get(source, ()),
                *(
                    spelling
                    for header in view["units"]
                    .get(source, {})
                    .get("expanded_headers", {})
                    for spelling in aliases.get(header, ())
                ),
            }
            for source in sources
        }
    all_sources = {name for sources in sources_by_row.values() for name in sources}
    if not all_sources:
        return
    from itertools import batched

    # Bound each expanded JSON result while retaining one input census.
    shared = next(iter(census.values()))
    for batch in batched(sorted(all_sources), 384):
        post = preprocess_prospective_sources(root, batch, overrides=planned.after)
        for plan in plans:
            if plan.old == plan.new:
                continue
            key = plan.target, plan.address, plan.old
            references = census[key].get("retained_function", {}).get("references", {})
            for source, spellings in sources_by_row[key].items():
                if source not in post["expanded"]:
                    continue
                expanded = post["expanded"][source]
                reference = references.get(source, {})
                if reference.get("template_argument"):
                    from harness.build.expansion import source_lines
                    from harness.macros.definitions import expanded_argument_calls

                    located = source_lines(root, root / source, expanded)
                    calls = expanded_argument_calls(
                        planned.after[source].decode(), located, {plan.new}
                    )
                    if calls.get(plan.new) != reference["lines"]:
                        raise ValueError(f"planned template calls changed: {source}")
                text = mask_c_text(expanded)
                for spelling in sorted(spellings):
                    if _boundary(spelling).search(text):
                        raise ValueError(
                            f"planned POST still expands {spelling}: {plan.target} {source}"
                        )
        for name, expected in post["inputs"].items():
            if name in planned.after:
                data = planned.after[name]
                actual = (
                    None
                    if data is None
                    else {"sha256": hashlib.sha256(data).hexdigest()}
                )
                if actual != expected:
                    raise ValueError(
                        f"planned expansion does not use the composed input: {name}"
                    )
            else:
                if shared["inputs"].setdefault(name, expected) != expected:
                    raise ValueError(
                        f"planned expansion changed an unedited input: {name}"
                    )
        for name, expected in post["tools"].items():
            if shared["inputs"].setdefault(name, expected) != expected:
                raise ValueError(f"planned expansion tool changed: {name}")
        programs = (*shared["programs"], *post["programs"])
        for view in census.values():
            view["programs"] = programs
    verify_census_current(root, shared)


def _verify_destination_mentions(root, plan, view):
    """Do not classify a destination-only definition as an old-binding consumer."""
    from harness.domain.symbols import load_target_bindings

    binding_views = {}
    owners_written = {plan.target} | plan.inserts.keys() | plan.foreign.keys()
    manifests = load_manifests_for(plan)
    for source, entry in view.get("destination_mentions", {}).items():
        owner = entry["target"]
        if owner not in owners_written:
            continue
        if owner not in binding_views:
            manifest = manifests[owner]
            binding_views[owner] = load_target_bindings(
                root, manifest, manifests=manifests
            )
        if any(
            binding_views[owner].get(name) != plan.address
            for name in entry["spellings"]
        ):
            raise ValueError(
                f"destination occurrence may acquire an unintended binding: {owner} {source}"
            )


def _coordinated_census(root, plans, planned):
    definitions = {(p.target, p.address, p.old): (p.new,) for p in plans if p.source}
    scanned = scan_rename_transaction(
        root, definitions, destination_spellings=definitions, coordinated=True
    )
    result = {}
    for scope, shared in scanned.items():
        group = [p for p in plans if p.address == scope[1]]
        result.update(_binding_views(root, group, shared, planned))
    return result


def _binding_views(root, plans, shared, planned):
    """Partition one complete address scan without inferring foreign suppliers."""
    from harness.domain.symbols import load_map, map_path

    primary, address, _ = shared["scope"]
    sites = {**shared["original_sites"], primary: shared["owned_sites"]}
    owners = {plan.target for plan in plans}
    new = plans[0].new
    if any(
        shared[k]
        for k in (
            "unresolved_sites",
            "independent_calls",
            "independent_functions",
            "destination_mentions",
            "local_aliases",
            "local_data",
            "support_calls",
            "internal_jumps",
            "local_bin_sites",
        )
    ):
        raise ValueError("unexpected binding or unresolved static label transfer")

    spellings = {plan.target: plan.old for plan in plans}
    units = {owner: {} for owner in owners}
    for source, unit in shared["units"].items():
        owner = unit["target"]
        if owner not in units:
            raise ValueError(f"unselected static label consumer: {source}")
        units[owner][source] = unit

    calls = {owner: {} for owner in owners}
    for owner, rows in sites.items():
        labels = [r for r in load_map(map_path(root, owner)) if r.address == address]
        old = spellings.get(owner)
        if owner not in owners:
            if labels or any(s["source"] for s in rows):
                raise ValueError(f"new static label binding in {owner}")
            continue
        if len(labels) != 1 or labels[0].is_alias or labels[0].name != old:
            raise ValueError(f"ambiguous static label binding in {owner}")
        for site in rows:
            source = site["source"]
            if not source:
                continue
            caller = site["function"]
            selector = f"{owner}@{caller:08x}"
            if selector not in calls[owner]:
                unit = units[owner][source]
                lines = mask_c_text(planned.before[source].decode()).splitlines()
                active = unit["expanded_counts"]
                occurrences = [
                    i
                    for i, line in enumerate(lines, 1)
                    if line.strip().split(" = ")[-1] == f"{old}();"
                ]
                declarations = sum(
                    bool(
                        re.fullmatch(
                            rf"(?:extern )?(?:void|u8) {old}\(void\);", line.strip()
                        )
                    )
                    for line in lines
                )
                if (
                    declarations + unit["external_counts"].get(old, 0) != 1
                    or active != unit["authored_counts"]
                    or any(active.get(str(i), {}).get(old) != 1 for i in occurrences)
                    or old not in unit["assembly_mentions"]
                ):
                    raise ValueError(
                        f"unverified static label declaration or call: {source}"
                    )
                calls[owner][selector] = dict(
                    spelling=old,
                    new_spelling=new,
                    destination=address,
                    lines=occurrences,
                    sites=[],
                    shifted_call=True,
                )
            calls[owner][selector]["sites"].append(site["site"])
    if any(
        (not group and owner != primary)
        or any(len(c["lines"]) != len(c["sites"]) for c in group.values())
        for owner, group in calls.items()
    ):
        raise ValueError("incomplete static label caller coverage")

    return {
        (owner, address, spellings[owner]): {
            **shared,
            "scope": (owner, address, spellings[owner]),
            "units": units[owner],
            "binding_calls": calls,
            "original_sites": {},
            "owned_sites": sites[owner],
            "unmapped_sites": {k: v for k, v in sites.items() if k not in owners}
            if owner == primary
            else {},
        }
        for owner in owners
    }


def _paired_retained_callers(scope, view, census, candidates, weak_scopes):
    """Match overlapping raw calls to their own overlay's simultaneous edit."""
    if scope not in weak_scopes:
        return {}
    _, address, spelling = scope
    paired = {}
    for owner, sources in candidates.items():
        peer = owner, address, spelling
        if peer not in weak_scopes:
            continue
        local = census[peer]
        proof = local.get("retained_function")
        sites = view["original_sites"].get(owner)
        if not proof or not sites or sites != local.get("owned_sites"):
            continue
        references = proof["references"]
        if (
            proof["address"] == address
            and set(sources) == references.keys() == {s["source"] for s in sites}
            and all(
                claim["kind"] == "call"
                and claim["address"] == address
                and claim["sites"] == [s["site"] for s in sites if s["source"] == path]
                for path, claim in references.items()
            )
            and all(
                site["kind"] == "jal"
                and references[site["source"]]["caller"] == site["function"]
                for site in sites
            )
        ):
            paired[owner] = sources
    return paired


def _guarded_route(root, plans, *, resolve=None, reviewed=None):
    """Select a writer only after the combined census agrees with each plan."""
    active = [plan for plan in plans if plan.old != plan.new]
    if (
        not active
        or not all(plan.passed for plan in plans)
        or any(plan.address is None for plan in plans)
    ):
        raise ValueError(
            "guarded routing requires a complete set of eligible rename rows"
        )
    owned_pre = compose_owned_rename_plans(root, plans)
    _verify_reviewed_composition(root, reviewed, owned_pre)
    _validate_combined_destinations(root, plans, combined=owned_pre)
    # An unlicensed suffix fails delivery. Check the proposed family together
    # before paying for a complete compiler and assembler census.
    from .map_checks import ordinal_findings

    ordinal_errors = ordinal_findings(
        root,
        sorted({plan.target for plan in active}),
        load_manifests_for(active[0]),
        proposed={(plan.target, plan.old): plan.new for plan in active},
    )
    if ordinal_errors:
        raise ValueError("; ".join(ordinal_errors))
    scopes = [(plan.target, plan.address, plan.old) for plan in plans]
    if len(scopes) != len(set(scopes)):
        raise ValueError("guarded transaction repeats a target-qualified rename row")
    if any(plan.raw_argument for plan in active):
        from .raw_data import verify_raw_argument

        if len(plans) != 1 or active[0].foreign:
            raise ValueError("raw argument requires a single local rename")
        result = verify_raw_argument(root, active[0], owned_pre)
        if (
            resolve is not None
            and compose_owned_rename_plans(root, resolve()) != owned_pre
        ):
            raise ValueError("raw argument inputs changed during native verification")
        return {scopes[0]: result}
    # Reciprocal group members can bind the same old name locally. Require
    # combined native proof for those peers, including C-only groups.
    local_groups = {
        (plan.group, plan.new) for plan in active if plan.source is None and plan.group
    }
    peers = {}
    if not any(plan.foreign for plan in active):
        counts = Counter(
            (plan.group, plan.old, plan.new) for plan in active if plan.group
        )
        local_groups.update(
            (group, new) for (group, _, new), count in counts.items() if count > 1
        )
        # Also pair local C definitions with the same old name at distinct addresses.
        entries = {}
        for plan in active:
            if plan.source and plan.manifest.kind == "emi":
                entries.setdefault(plan.old, {})[plan.target] = plan.address
        peers = {
            name: frozenset(owners)
            for name, owners in entries.items()
            if len(owners) > 1 and len(set(owners.values())) == len(owners)
        }
    from .foreign import binding_group

    coordinated = binding_group(plans)
    if coordinated:
        if (
            not reviewed
            or "pre_capture" not in reviewed
            or any(
                p.group != {q.target for q in plans if q.address == p.address}
                or p.foreign
                or p.inserts
                or p.owned_aliases
                for p in plans
            )
        ):
            raise ValueError("static labels require one complete reviewed group")
        stage_start = time.monotonic()
        census = _coordinated_census(root, plans, owned_pre)
        _stage("census_scan", stage_start)
    else:
        stage_start = time.monotonic()
        census = scan_rename_transaction(
            root,
            scopes,
            destination_spellings={
                scope: (plan.new,) for plan, scope in zip(plans, scopes, strict=True)
            },
            groups={
                scope: plan.group | peers.get(plan.old, set())
                for plan, scope in zip(plans, scopes, strict=True)
                if plan.old != plan.new
                and ((plan.group, plan.new) in local_groups or plan.old in peers)
            },
            anchors={
                scope
                for plan, scope in zip(plans, scopes, strict=True)
                if plan.old == plan.new
            },
        )
        _stage("census_scan", stage_start)
    if census.keys() != set(scopes):
        raise ValueError("guarded census did not establish every rename row")
    shared = next(iter(census.values()))
    verify_census_current(root, shared)
    if resolve is not None:
        fresh = resolve()

        def identities(rows):
            return [
                preview_identity(_payload(root, plan, attempted=False)) for plan in rows
            ]

        if (
            identities(plans) != identities(fresh)
            or compose_owned_rename_plans(root, fresh) != owned_pre
        ):
            raise ValueError(
                "rename plan or owned edit bytes changed across guarded census admission"
            )
    for name, data in owned_pre.before.items():
        state = None if data is None else {"sha256": hashlib.sha256(data).hexdigest()}
        if name in shared["inputs"] and shared["inputs"][name] != state:
            raise ValueError(f"owned PRE does not match guarded census: {name}")
    import json

    evidence = root / shared["evidence_directory"] / "route.jsonl"
    for plan in plans:
        plan.guarded_evidence = evidence.relative_to(root).as_posix()
    if len(plans) == 1:
        plans[0].guarded_pre = {
            root / name: data for name, data in owned_pre.before.items()
        }
        plans[0].guarded_post = {
            root / name: data for name, data in owned_pre.after.items()
        }
    disposition_errors = []
    edited_data = {
        (plan.target, plan.address, plan.old) for plan in active if plan.source is None
    }
    combined_proof = any(
        plan.foreign
        or plan.old in peers
        or (plan.group, plan.new) in local_groups
        or plan.source is None
        or census[plan.target, plan.address, plan.old].get("local_aliases")
        or any(
            site.get("unresolved_supplier")
            for sites in census[plan.target, plan.address, plan.old][
                "original_sites"
            ].values()
            for site in sites
        )
        or any(
            "retained_sha256" in site
            for site in census[plan.target, plan.address, plan.old].get(
                "owned_sites", ()
            )
        )
        or any(
            path != plan.source and path.suffix in {".h", ".c", ".s", ".S"}
            for path in plan.files
        )
        for plan in active
    )
    routes = []
    weak_scopes = {
        (plan.target, plan.address, plan.old)
        for plan in active
        if plan.weak_origin and not plan.foreign
    }
    for plan, scope in zip(plans, scopes, strict=True):
        view = census[scope]
        if plan.old == plan.new:
            with evidence.open("a", encoding="utf-8") as stream:
                stream.write(
                    json.dumps(
                        {
                            "scope": scope,
                            "aliases": view["spellings"],
                            "original_sites": view["original_sites"],
                            "owned_sites": view.get("owned_sites", []),
                            "unresolved_sites": view["unresolved_sites"],
                            "read_only_anchors": view.get("read_only_anchors", ()),
                            "disposition": "read-only-anchor",
                        },
                        sort_keys=True,
                    )
                    + "\n"
                )
            continue
        # A retained-assembly function carries a weak_origin support unit but no
        # owned C source. It is still a function: its foreign headers hold
        # prototypes, not data bindings, so only a genuine data rename (no owned
        # source and no weak origin) may take the header-binding data branch.
        is_data = plan.source is None and plan.weak_origin is None
        if combined_proof and not coordinated:
            view["unused_prototypes"] = unused_header_declarations(
                view,
                plan.manifest,
                owned_pre,
                plan.old,
                plan.new,
                data=is_data,
                manifests=load_manifests_for(plan),
            )
        view["caller_spellings"] = plan.caller_spellings
        candidates, _, blockers = foreign_census_requirements(
            view,
            plan.target,
            plan.old,
            data=is_data,
            edited_data=edited_data,
            prove_local_aliases=combined_proof and not plan.foreign,
        )
        try:
            _verify_owned_census(
                root,
                plan,
                view,
                combined_proof=combined_proof,
                composition=owned_pre,
                peers=active,
            )
            _verify_destination_mentions(root, plan, view)
        except ValueError as error:
            blockers.append((plan.target, "", str(error)))
        routes.append((plan, scope, view, candidates, blockers))
    for plan, scope, view, candidates, blockers in routes:
        paired = _paired_retained_callers(scope, view, census, candidates, weak_scopes)
        candidates = {k: v for k, v in candidates.items() if k not in paired}
        # The census roster covers proven .c call sites. Internal headers and
        # assembly files are declaration artifacts the rename rewrites through
        # the combined view; the census never produces candidates for them.
        census_roster = {
            owner: sorted(name for name in names if name.endswith(".c"))
            for owner, names in plan.foreign.items()
            if any(name.endswith(".c") for name in names)
        }
        with evidence.open("a", encoding="utf-8") as stream:
            stream.write(
                json.dumps(
                    {
                        "scope": scope,
                        "aliases": view["spellings"],
                        "original_sites": view["original_sites"],
                        "owned_sites": view.get("owned_sites", []),
                        "retained_function": view.get("retained_function"),
                        "unmapped_sites": view.get("unmapped_sites", {}),
                        "binding_calls": view.get("binding_calls", {}).get(
                            plan.target, {}
                        ),
                        "independent_functions": view.get("independent_functions", {}),
                        "independent_calls": view.get("independent_calls", {}),
                        "local_bin_sites": view.get("local_bin_sites", {}),
                        "internal_jumps": view.get("internal_jumps", {}),
                        "support_calls": view.get("support_calls", {}),
                        "local_data": view.get("local_data", {}),
                        "local_aliases": view.get("local_aliases", {}),
                        "unresolved_sites": view["unresolved_sites"],
                        "foreign": candidates,
                        "paired_retained_callers": paired,
                        "unused_prototypes": view.get("unused_prototypes", {}),
                        "blockers": blockers,
                        "disposition": "refused"
                        if blockers or candidates != census_roster
                        else "foreign"
                        if candidates
                        else "local",
                    },
                    sort_keys=True,
                )
                + "\n"
            )
        if blockers:
            target, source, reason = blockers[0]
            disposition_errors.append(
                f"guarded rename closure unresolved: {target} {source}: {reason}"
            )
        if candidates != census_roster:
            disposition_errors.append(
                "guarded rename roster differs from the preview; nothing applied"
            )
    if disposition_errors:
        raise ValueError(disposition_errors[0])
    _verify_planned_expansions(root, plans, census, owned_pre)
    verify_census_current(root, shared)
    for view in census.values():
        view["owned_composition"] = owned_pre
    if combined_proof and not any(plan.foreign for plan in active):
        verified, preservation = prepare_combined_plans(root, plans, census=census)
        if verified != owned_pre:
            raise ValueError("local consumer proof differs from reviewed composition")
        shared["consumer_proof"] = preservation
    return census


def _preservation_report(proof):
    return {
        "preservation_passed": True,
        "views": {
            target: {
                key: view[key]
                for key in (
                    "records",
                    "support_images",
                    "data_bindings",
                    "delivery_blockers",
                    "evidence_directory",
                )
            }
            for target, view in proof.proofs.items()
        },
        "delivery_passed": False,
        "delivery_status": "requires separate naming and delivery checks",
    }


def _apply_foreign_transaction(
    root, resolve, reviewed, *, action, new=None, dropped=(), group_start=None
):
    """One lease, one reviewed identity, one composed POST, and one journal."""
    from .evidence import verify_pre

    plans = []
    published = None

    try:
        with stable_sources(root):
            plans = resolve()
            ready = [_payload(root, plan, attempted=False) for plan in plans]
            if group_start is not None:
                for row in ready[group_start:]:
                    row["action"] = "rename-group"
            if action == "rename":
                current = ready[0]
            elif action == "rename-group":
                current = {
                    "operation": "naming",
                    "action": action,
                    "new": new,
                    "members": ready,
                    "refusals": [],
                }
            else:
                current = {
                    "operation": "naming",
                    "action": action,
                    "records": ready,
                    "refusals": [],
                }
            if (
                dropped
                or not plans
                or not all(plan.passed for plan in plans)
                or not any(plan.foreign for plan in plans)
            ):
                raise ValueError(
                    "one or more rows lack a complete atomic foreign preview; nothing applied"
                )
            if (
                reviewed is None
                or reviewed.get("applied")
                or not reviewed.get("passed")
                or "pre_capture" not in reviewed
                or preview_identity(reviewed) != preview_identity(current)
            ):
                raise ValueError(
                    "foreign transaction requires a matching reviewed preview with --capture-pre"
                )
            verify_pre(root, reviewed["pre_capture"], reviewed)
            stage_start = time.monotonic()
            census = _guarded_route(root, plans, resolve=resolve, reviewed=reviewed)
            _stage("guarded_route", stage_start)
            stage_start = time.monotonic()
            planned, proof = prepare_combined_plans(root, plans, census=census)
            _stage("combined_plans", stage_start)

            def verify_current():
                verify_pre(root, reviewed["pre_capture"], reviewed)
                proof.verify_current(root)

            final_records = []

            def verify_final():
                load_target_manifests(root)
                final_records.extend(
                    _transaction_records(root, plans, group_start, published=planned)
                )
                proof.verify_current(root, published=True)

            transaction = _preservation_report(proof)
            publish_combined(
                root, planned, verify_current=verify_current, verify_final=verify_final
            )
            published = final_records, transaction
        return published
    except (
        OSError,
        ValueError,
        RuntimeError,
        KeyError,
        TypeError,
        yaml.YAMLError,
    ) as error:
        import traceback as _tb

        _tb.print_exc()
        if published is not None:
            raise RuntimeError(
                "foreign POST is published but lease exit failed; explicit recovery required"
            ) from error
        if not plans:
            plans = resolve()
        for plan in plans:
            plan.refuse("atomic-foreign", str(error))
        return _transaction_records(root, plans, group_start), None


def prepare_combined_plans(root: Path, plans: list[RenamePlan], *, census):
    """Join owned row edits and candidate foreign spans into one native proof."""
    from harness.domain.functions import parse_function_records
    from harness.domain.symbols import parse_map

    owned = compose_owned_rename_plans(root, plans)
    before = dict(owned.before)
    retained_references = {}
    spans = list(owned.replacements)
    members, authored, names, support, data_rows = {}, {}, {}, {}, {}
    inserts = {}
    requests = []
    with InputBatch(root) as inputs:
        for plan in plans:
            if plan.old == plan.new:
                continue
            if plan.address is None:
                raise ValueError("combined foreign rename has no reviewed address")
            retained = census[plan.target, plan.address, plan.old].get(
                "retained_function"
            )
            if plan.foreign and plan.source is None and not retained:
                raise ValueError(
                    "combined foreign call has no authored supplier function"
                )
            names.setdefault(plan.target, []).append((plan.old, plan.new))
            names[plan.target].extend((alias, plan.new) for alias in plan.owned_aliases)
            manifest = plan.manifest
            claimed = set(manifest.sources + manifest.support_sources)
            sources = {
                path.relative_to(root).as_posix() for path in plan.files
            } & claimed
            selected_members = set()
            for source in sorted(sources):
                if before[source] is None:
                    raise ValueError(f"combined rename source disappeared: {source}")
                rows = (
                    parse_function_records(
                        before[source].decode("utf-8"), validate_progress=False
                    )
                    if source.endswith(".c")
                    else []
                )
                if not rows:
                    support.setdefault(plan.target, set()).add(source)
                    continue
                authored.setdefault(plan.target, set()).add(source)
                selectors = {f"{plan.target}@{row.address:08x}" for row in rows}
                selected_members.update(selectors)
                members.setdefault(plan.target, set()).update(selectors)
            if retained:
                for source, claim in retained["references"].items():
                    retained_references[plan.target, source, plan.old] = (
                        plan.new,
                        claim,
                    )
                # The assembly itself stays uncompiled. Compare every authored
                # member of its image in both native workspaces.
                authored.setdefault(plan.target, set())
                members.setdefault(plan.target, set()).update(retained["members"])
            elif (
                "binding_calls" not in census[plan.target, plan.address, plan.old]
                and f"{plan.target}@{plan.address:08x}" not in selected_members
            ):
                if plan.foreign:
                    raise ValueError(
                        "combined foreign rename omits its authored supplier member"
                    )
                data_rows.setdefault(plan.target, []).append(
                    {"address": plan.address, "old": plan.old, "new": plan.new}
                )
            if plan.foreign:
                requests.append(plan)
            for owner, address in plan.inserts.items():
                name = map_path(root, owner).relative_to(root).as_posix()
                _, data = inputs.read(root / name, max_bytes=64 << 20, single_link=True)
                if data is None or before.setdefault(name, data) != data:
                    raise ValueError(
                        f"combined foreign map input changed or is absent: {name}"
                    )
                rows = parse_map(data.decode("utf-8"), source=name)
                spelling = plan.caller_spellings[owner]
                aliases = [row for row in rows if row.alias_of == spelling]
                existing = [
                    row
                    for row in rows
                    if row.name == spelling and row.address == address
                ]
                if existing and not existing[0].is_alias and not aliases:
                    hits = list(
                        re.finditer(
                            rb"(?m)^[ \t]*("
                            + re.escape(spelling.encode())
                            + rb")[ \t]*=[ \t]*0[xX][0-9a-fA-F]+[ \t]*;",
                            data,
                        )
                    )
                    if len(hits) != 1:
                        raise ValueError(
                            f"foreign map row does not have one reviewed spelling span: {name}"
                        )
                    first, last = hits[0].span(1)
                    spans.append(
                        Replacement(
                            name, first, last, spelling.encode(), plan.new.encode()
                        )
                    )
                elif existing:
                    raise ValueError(
                        f"foreign map row has an unsupported alias: {name}"
                    )
                else:
                    inserts.setdefault(name, []).append((plan.new, address))
        for name, rows in sorted(inserts.items()):
            base = before[name]
            suffix = b"" if not base or base.endswith(b"\n") else b"\n"
            suffix += b"".join(
                f"{spelling} = 0x{address:08X};\n".encode()
                for spelling, address in sorted(rows)
            )
            spans.append(Replacement(name, len(base), len(base), b"", suffix))
            parse_map((base + suffix).decode("utf-8"), source=name)
    edits = []
    foreign_exports = []
    stage_start = time.monotonic()
    for plan in requests:
        for owner, paths in plan.foreign.items():
            imports = set(paths).intersection(plan.manifests[owner].support_sources)
            if imports:
                support.setdefault(owner, set()).update(imports)
                foreign_exports.extend((owner, path, plan) for path in sorted(imports))
            # Every foreign owner references the symbol, so the rename belongs
            # in its symbol-renames set: the combined proof maps it through
            # @behavior comments and emitted symbols, not only support files.
            names.setdefault(owner, []).append((plan.caller_spellings[owner], plan.new))
        edit = prepare_foreign_edit(
            root,
            plan.target,
            plan.address,
            plan.old,
            plan.new,
            plan.foreign,
            {},
            {},
            census=census[plan.target, plan.address, plan.old],
            verify=False,
        )
        for name, data in edit.before.items():
            if before.setdefault(name, data) != data:
                raise ValueError(f"combined source PRE inputs differ: {name}")
        spans.extend(edit.spans)
        edits.append(edit)
    _stage("foreign_prepare", stage_start)
    # owned.replacements and the foreign bind both span the same foreign .c
    # call sites; compose_edits rejects exact duplicates, so keep the first
    # occurrence of each span.
    deduped, seen_spans = [], set()
    for row in spans:
        key = (row.path, row.start, row.end, row.original, row.replacement)
        if key not in seen_spans:
            seen_spans.add(key)
            deduped.append(row)
    planned = compose_edits(before, deduped, list(owned.moves.items()))
    for name, data in planned.after.items():
        if data is not None and name.endswith(f"/{TARGET_SYMBOLS_NAME}"):
            parse_map(data.decode("utf-8"), source=name)
    for plan in requests:
        view = census[plan.target, plan.address, plan.old]
        for owner, sites in view["original_sites"].items():
            if any(site["source"] is None for site in sites):
                manifest = plan.manifests[owner]
                if (
                    manifest.splat in planned.before
                    or manifest.binary in planned.before
                ):
                    raise ValueError(
                        f"retained import requires an unchanged caller layout: {owner}"
                    )
    shared = next(iter(census.values()))
    bindings = combined_calls(census.values())
    stage_start = time.monotonic()
    proof = verify_combined_edit(
        root,
        planned,
        edits,
        authored,
        members,
        names,
        census={**shared, "binding_calls": bindings},
        local_data={
            scope: view["local_data"]
            for scope, view in census.items()
            if view.get("local_data")
        },
        local_aliases={
            scope: view["local_aliases"]
            for scope, view in census.items()
            if view.get("local_aliases")
        },
        support_sources=support,
        weak_origins={
            owner: [
                (plan.weak_origin, plan.new, plan.address)
                for plan in plans
                if plan.target == owner and plan.weak_origin
            ]
            for owner in {plan.target for plan in plans if plan.weak_origin}
        },
        data_rows=data_rows,
        groups={plan.target: plan.group for plan in plans},
        retained_references=retained_references,
        prototypes=[
            (source, *site)
            for view in census.values()
            for source, site in view.get("unused_prototypes", {}).items()
        ],
    )
    _stage("foreign_verify", stage_start)
    for owner, path, plan in foreign_exports:
        image = proof.proofs[owner]["support_images"].get(path)
        if image is None:
            # A full translation unit listed in support_sources carries its own
            # code sections; its foreign binding is proved through member and
            # callsite capture rather than a binding-only weak export.
            continue
        if image["sections"] or image["exports"].get(plan.new) != absolute_weak_export(
            plan.address
        ):
            raise ValueError(f"foreign import lacks a binding-only weak export: {path}")
    for plan in plans:
        view = census[plan.target, plan.address, plan.old]
        if "binding_calls" in view:
            for path in support.get(plan.target, ()):
                image = proof.proofs[plan.target]["support_images"].get(path)
                if image is None:
                    continue
                if image["sections"] or image["exports"].get(
                    plan.new
                ) != absolute_weak_export(plan.address):
                    raise ValueError(f"invalid static label export: {path}")
        for site in view.get("owned_sites", ()):
            if "bin_start" not in site:
                continue
            selector = f"{plan.target}@{plan.address:08x}"
            if not any(
                row["selector"] == selector
                and _retained_bin_callee(plan, planned, site, row)
                for row in proof.proofs[plan.target]["records"]
            ):
                raise ValueError(
                    f"retained BIN transfer lacks preserved callee: {selector}"
                )
        retained = view.get("retained_function")
        if retained and not plan.weak_origin and not retained["declaration"]:
            images = proof.proofs[plan.target]["support_images"]
            image = images[retained["origin"]]
            export = image["exports"].get(plan.new)
            if image["sections"] or export != absolute_weak_export(plan.address):
                raise ValueError(
                    "retained function lacks its native absolute weak export"
                )
    return planned, proof


def _retained_bin_callee(plan, planned, site, row):
    """A retained local JAL can target a preserved partial without becoming exact."""
    images = row["function_images"]
    if row["outcome"] == "exact":
        return all(
            images[phase]["current_sha256"] == site["entry_sha256"]
            for phase in ("pre", "post")
        )
    if (
        row["outcome"] != "preserved-partial"
        or plan.source is None
        or (plan.foreign and plan.manifest.kind != "executable")
        or site["kind"] != "jal"
        or not site["retained_sha256"]
        or images["pre"] != images["post"]
        or images["pre"]["original_sha256"] != site["entry_sha256"]
        or row["pre_measurement"] != row["post_measurement"]
        or row["pre_measurement"]["size_delta"] != 0
        or not row["pre_measurement"]["first_mismatch"]
        or row["pre_claim"] != row["post_claim"]
        or row["pre_progress_text"] != row["post_progress_text"]
    ):
        return False
    from harness.domain.functions import parse_function_records

    source = plan.source.relative_to(plan.root).as_posix()
    before = planned.before[source].decode()
    after = planned.after[planned.moves.get(source, source)]
    records = parse_function_records(before, validate_progress=False)
    if len(records) != 1:
        return False
    record = records[0]
    if (
        record.kind != "function"
        or record.address != plan.address
        or record.spelling != plan.old
        or record.status != "partial"
    ):
        return False
    signature = before[
        record.implementation_start : record.implementation_end
    ].partition("{")[0]
    match = re.search(rf"\b{re.escape(plan.old)}\s*\(", signature)
    if not match:
        return False
    start = record.implementation_start + match.start()
    return (
        after == (before[:start] + plan.new + before[start + len(plan.old) :]).encode()
    )


def _write(
    plan: RenamePlan,
    source_name: str,
    target_name: str,
    journal: _Journal | None = None,
) -> None:
    """Rewrite the owned surface and the foreign spellings, then move the unit.

    With a journal every write is captured first, so a caller can restore the tree
    exactly; without one the caller is responsible for reversing the write.
    """
    if not plan.passed:
        raise ValueError("cannot write a refused rename plan")
    if plan.foreign or plan.inserts:
        raise ValueError(_FOREIGN_WRITE_UNAVAILABLE)
    forward = source_name == plan.old
    if forward:
        # Check every planned unit before touching a file, so a stale plan cannot
        # leave rewritten claims behind a rename that never happened.
        for before, after in plan.renames:
            if not before.is_file():
                raise ValueError(
                    f"planned unit is missing: {before.relative_to(plan.root).as_posix()}"
                )
            if after.exists():
                raise ValueError(
                    f"rename destination already exists: {after.relative_to(plan.root).as_posix()}"
                )
    if not forward:
        # Undo: restore the file name first so its old path carries the content.
        for before, after in plan.renames:
            if after.is_file() and not before.exists():
                after.rename(before)
    alias_proofs = []
    if forward and plan.owned_aliases:
        callers, findings = SourceScan(plan.root, manifests=plan.manifests).consumers(
            plan.target, set(plan.owned_aliases)
        )
        if findings or sorted(callers) != plan.alias_consumers:
            raise ValueError(f"raw alias consumer coverage changed: {findings}")
        for selector in plan.alias_consumers:
            function = parse_function_id(selector)
            resolved = resolve_function(plan.root, function, manifests=plan.manifests)
            if resolved.source is None:
                raise ValueError(f"raw alias caller has no authored body: {selector}")
            caller = plan.model_copy(update={"address": function.address})
            before = _measure(caller, resolved.source)
            if before.get("byte_match") is not True:
                raise ValueError(f"raw alias caller is not exact: {selector}")
            alias_proofs.append((caller, resolved.source, before))
        if not alias_proofs:
            raise ValueError("raw alias references have no measured function consumer")
    for path in plan.files:
        if not path.is_file():
            if plan.guarded_pre is not None and plan.guarded_pre.get(path) is not None:
                raise ValueError(f"guarded rename PRE disappeared: {path}")
            continue
        if plan.guarded_pre is not None:
            raw = path.read_bytes()
            if raw != plan.guarded_pre.get(path):
                raise ValueError(
                    f"guarded rename PRE changed before publication: {path}"
                )
            text = raw.decode("utf-8")
        else:
            text = path.read_text(encoding="utf-8")
        if plan.guarded_post is not None:
            destination = dict(plan.renames).get(path, path)
            rewritten = plan.guarded_post[destination].decode("utf-8")
            if rewritten != text:
                if journal is None:
                    path.write_text(rewritten, encoding="utf-8")
                else:
                    journal.write_text(path, rewritten)
            continue
        rewritten = text
        end = len(text)
        for first, last, replacement in reversed(
            _owned_replacements(plan, path, text, source_name, target_name)
        ):
            if last > end:
                raise ValueError(f"owned rename spans overlap: {path}")
            rewritten = rewritten[:first] + replacement + rewritten[last:]
            end = first
        if rewritten != text:
            if journal is None:
                path.write_text(rewritten, encoding="utf-8")
            else:
                journal.write_text(path, rewritten)
    for caller, source, before in alias_proofs:
        if _measure(caller, source) != before:
            raise ValueError("raw alias caller measurement changed after rewrite")
    if forward:
        seen = set()
        for before, after in plan.renames:
            if (before, after) in seen:
                continue
            seen.add((before, after))
            if journal is None:
                before.rename(after)
            else:
                journal.move(before, after)


def _payload(
    root: Path,
    plan: RenamePlan,
    *,
    attempted: bool,
    published: CombinedEdit | None = None,
    proof=(),
) -> dict:

    residual = []
    unreadable = []
    spelling_files = []
    applied = published is not None
    if published is not None:
        alias_paths = {path for paths in plan.owned_aliases.values() for path in paths}
        for before in sorted(set(plan.files) | alias_paths):
            original = before.relative_to(root).as_posix()
            relative = published.moves.get(original, original)
            path = root / relative
            try:
                text = path.read_text(encoding="utf-8")
                if plan.target_section and relative == plan.raw_argument:
                    from harness.domain.target_units import split_units

                    text = split_units(text)[plan.target_section]
                remaining = bool(_boundary(plan.old).search(text)) or any(
                    before in paths and _boundary(alias).search(mask_c_text(text))
                    for alias, paths in plan.owned_aliases.items()
                )
                spelling_files.append(
                    {
                        "file": relative,
                        "checked": True,
                        "old_spelling_remaining": remaining,
                    }
                )
                if remaining:
                    residual.append(relative)
            except (OSError, UnicodeError) as error:
                spelling_files.append(
                    {"file": relative, "checked": False, "old_spelling_remaining": None}
                )
                unreadable.append({"file": relative, "error": str(error)})
    return {
        "owned_spelling_check": {
            "scope": "planned edit paths only; not a repository-wide absence claim",
            "old_name": plan.old,
            "files": spelling_files,
            "old_spelling_remaining": sorted(residual),
            "unreadable": unreadable,
            "checked": applied and not unreadable,
        },
        "operation": "naming",
        "action": "rename",
        "scope": {"target": plan.target, "old": plan.old, "new": plan.new},
        "address": f"0x{plan.address:08X}" if plan.address is not None else None,
        "source": plan.source.relative_to(root).as_posix() if plan.source else None,
        "alias_consumers": list(plan.alias_consumers),
        "retained_callers": sorted(
            path
            for owner, path in _census(root, load_manifests_for(plan)).mentions.get(
                f"func_{plan.address:08X}", ()
            )
            if owner != plan.target
            and path.endswith(".c")
            and owner not in plan.foreign
        )
        if plan.address is not None and plan.source
        else [],
        "owned_aliases": {
            alias: [path.relative_to(root).as_posix() for path in paths]
            for alias, paths in sorted(plan.owned_aliases.items())
        },
        "applied": applied,
        "edits": [
            (
                {"file": path, "append": _weak_origin_line(plan)}
                if path == plan.weak_origin
                else {"file": path, "insert": _raw_map_line(plan)}
                if plan.raw_argument
                and not plan.mapped_argument
                and root / path == map_path(root, plan.target)
                else {"file": path}
            )
            for path in sorted(
                {path.relative_to(root).as_posix() for path in plan.files}
                | {path for paths in plan.foreign.values() for path in paths}
                | {
                    map_path(root, owner).relative_to(root).as_posix()
                    for owner in plan.inserts
                }
            )
        ],
        "foreign": {
            owner: sorted(paths) for owner, paths in sorted(plan.foreign.items())
        },
        "inserts": {
            owner: f"0x{address:08X}" for owner, address in sorted(plan.inserts.items())
        },
        "caller_spellings": dict(sorted(plan.caller_spellings.items())),
        "refused_foreign": dict(sorted(plan.refused_foreign.items())),
        **(
            {"guarded_evidence": plan.guarded_evidence} if plan.guarded_evidence else {}
        ),
        "renames": [
            {
                "from": before.relative_to(root).as_posix(),
                "to": after.relative_to(root).as_posix(),
            }
            for before, after in plan.renames
        ],
        "proof": list(proof),
        "refusals": list(plan.refusals),
        "shared_with": list(plan.shared_with),
        **({"target_section": plan.target_section} if plan.target_section else {}),
        **({"local_data_consumer": plan.raw_argument} if plan.raw_argument else {}),
        "passed": plan.passed and (applied or not attempted),
    }
