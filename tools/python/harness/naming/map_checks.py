"""Mechanical symbol-map, source-claim, binding and naming-debt checks."""

from __future__ import annotations

from functools import cache
import re
from pathlib import Path

from harness.domain.claims import (
    collect_manifest_source_addresses,
    manifest_header_paths,
    manifest_source_paths,
)
from harness.domain.identity import (
    collision_findings,
    composed_map_findings,
    reviewed_function_identities,
    splat_source_findings,
)
from harness.domain.layout import parse_splat_layout
from harness.domain.symbols import MapSymbol
from harness.match._asm_resolve import extract_original_bytes
from harness.domain.manifests import TargetManifest, load_target_manifests
from harness.domain.sources import (
    LiftMetadataError,
    SourceAddressCollision,
    expected_lift_sources,
)
from harness.domain.sdk_map import load_sdk_map, project_symbols, sdk_map_path
from harness.domain.symbols import (
    format_map,
    load_map,
    load_target_symbols,
    map_path,
    parse_weak_symbol_bindings,
    shared_map_path,
)
from harness.domain.tags import (
    PREFIXED_RAW_NAME_RE,
    RAW_SYMBOL_NAME_RE,
    parse_declaration_source_tag,
)
from harness.familiars.shape import same_shape
from harness.familiars.siblings import source_parents


def _sdk_symbols(root: Path, manifest, manifests=None) -> list[MapSymbol]:
    """Project the combined SDK map onto this target's image."""
    return project_symbols(
        load_sdk_map(sdk_map_path(root)),
        target=manifest.id.value,
        space=manifest.psyq_space,
        manifests=load_target_manifests(root) if manifests is None else manifests,
    )


# A position claim takes two forms: a short digit run, or the single capital letter
# this tree used for twins before the rule existed. Both are refusals until a
# same-shape sibling licenses the family they belong to.
_ORDINAL = re.compile(r"^(?P<stem>.*?[a-z])(?P<number>\d{1,3}|[A-Z])$")


def ordinal_findings(root: Path, targets, manifests, *, proposed=None) -> list[str]:
    """Check the current maps or just the destinations of a proposed transaction."""

    if proposed is not None and not any(
        _ORDINAL.match(name) for name in proposed.values()
    ):
        return []

    def spelling(owner, symbol):
        if proposed is None:
            return symbol.name
        return proposed.get((owner, symbol.name), symbol.name)

    @cache
    def layout_for(owner):
        manifest = manifests[owner]
        try:
            return parse_splat_layout(root / manifest.splat, manifest.load_address)
        except (OSError, ValueError):
            return None

    @cache
    def symbols_for(owner):
        return load_map(map_path(root, owner))

    @cache
    def parents(owner):
        return source_parents(root, manifests[owner])

    @cache
    def family_for(directories):
        return [
            (owner, symbol)
            for owner in manifests
            if not parents(owner).isdisjoint(directories)
            for symbol in symbols_for(owner)
        ]

    findings: list[str] = []
    for target in targets:
        manifest = manifests[target]
        layout = layout_for(target)
        binary = root / manifest.binary
        if layout is None or not binary.is_file():
            continue
        own = {
            spelling(target, symbol): symbol.address
            for symbol in symbols_for(target)
            if (proposed is None or (target, symbol.name) in proposed)
            and _ORDINAL.match(spelling(target, symbol))
        }
        for name, address in own.items():
            match = _ORDINAL.match(name)
            stem = match.group("stem")
            boundary = layout.find_boundary_at(address)
            if boundary is None or boundary.virtual_end is None:
                continue
            size = boundary.virtual_end - boundary.virtual_start
            try:
                body = extract_original_bytes(
                    binary,
                    address=address,
                    size=size,
                    load_address=manifest.load_address,
                )
            except (OSError, ValueError):
                continue
            licensed = False
            for owner, other in family_for(parents(target)):
                if owner == target and other.address == address:
                    continue
                if not spelling(owner, other).startswith(stem):
                    continue
                other_manifest = manifests[owner]
                other_layout = layout_for(owner)
                boundary = (
                    None
                    if other_layout is None
                    else other_layout.find_boundary_at(other.address)
                )
                if boundary is None or boundary.virtual_end is None:
                    continue
                other_size = boundary.virtual_end - boundary.virtual_start
                if other_size != size:
                    continue
                try:
                    sibling = extract_original_bytes(
                        root / other_manifest.binary,
                        address=other.address,
                        size=other_size,
                        load_address=other_manifest.load_address,
                    )
                except (OSError, ValueError):
                    continue
                if same_shape(body, sibling):
                    licensed = True
                    break
            if not licensed:
                findings.append(
                    f"ordinal without shape licence: {target} 0x{address:08X} {name} "
                    "has no sibling of the same shape"
                )
    return findings


def duplicate_name_findings(maps: dict[str, list[MapSymbol]]) -> list[str]:
    """Report names that more than one map layer defines.

    Per-address precedence makes a lower layer's binding legal, but ``splat``
    rejects a repeated symbol name outright, so a composed map the harness accepts
    must not carry one. Only names are reported: two names at one address are
    distinct aliases and remain legal.
    """

    seen: dict[str, list[tuple[str, int]]] = {}
    for layer, symbols in maps.items():
        for symbol in symbols:
            seen.setdefault(symbol.name.casefold(), []).append((layer, symbol.address))
    findings: list[str] = []
    for name, places in sorted(seen.items()):
        if len(places) < 2:
            continue
        detail = ", ".join(f"{layer} 0x{address:08X}" for layer, address in places)
        findings.append(f"duplicate symbol {name}: {detail}")
    return findings


def symbol_findings(
    root: Path,
    selected_target: str | None = None,
    *,
    reviewed: bool = False,
    manifests: dict[str, TargetManifest] | None = None,
) -> list[str]:
    manifests = load_target_manifests(root) if manifests is None else manifests

    def read_input(path):
        return (root / path).read_bytes()

    @cache
    def resident_digest(address, name):
        from harness.match.members import resident_image
        from harness.match.storage import capture_data_binding

        supplier, _, _ = resident_image(root, address, read_input, manifests=manifests)
        if supplier.id.value not in manifests:
            return None
        storage = capture_data_binding(
            root, supplier, address, name, read_input, manifests=manifests
        )
        return storage["original_sha256"] if storage.get("scalar_export") else None

    errors: list[str] = []
    for target in sorted(manifests) if selected_target is None else [selected_target]:
        manifest = manifests[target]
        path = map_path(root, target)
        if not path.is_file():
            errors.append(f"missing target map: {path.relative_to(root)}")
            continue
        try:
            symbols = load_map(path)
            if path.read_text(encoding="utf-8") != format_map(symbols):
                errors.append(f"unnormalized map: {path.relative_to(root)}")
        except ValueError as exc:
            errors.append(str(exc))
            continue
        addresses = {symbol.address for symbol in symbols}
        # Bindings may reference shared engine globals and PSX SDK symbols, not
        # just the target-local map; validate them against the composed set.
        composed = load_target_symbols(
            root, target, psyq_space=manifest.psyq_space, manifests=manifests
        )
        sdk = _sdk_symbols(root, manifest, manifests)
        errors.extend(
            duplicate_name_findings(
                {
                    "shared": load_map(shared_map_path(root)),
                    "sdk": sdk,
                    "local": symbols,
                }
            )
        )
        by_address: dict[int, set[str]] = {}
        for symbol in composed:
            by_address.setdefault(symbol.address, set()).add(symbol.canonical_name)
        source_dir = root / manifest.source_dir
        try:
            layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
            expected = expected_lift_sources(layout, source_dir)
        except (OSError, ValueError):
            layout = None
            expected = {}
        try:
            lift_rows = collect_manifest_source_addresses(
                root, manifest, expected_lifts=expected
            )
        except LiftMetadataError as exc:
            errors.append(str(exc))
            lift_rows = []
        except SourceAddressCollision as exc:
            errors.append(str(exc))
            lift_rows = []
        lift_addresses = {address for _source, address in lift_rows}
        for source, address in lift_rows:
            if address not in addresses:
                errors.append(
                    f"source/map drift: {source.relative_to(root)} "
                    f"(0x{address:08X}) has no map address"
                )
        # Generated bindings (strict: name must equal the composed map) and
        # hand-maintained top-level bindings (lenient: only addresses no map
        # owns; a different name at a mapped address is a deliberate typed
        # alias).  Migrated targets name their support files explicitly: the
        # generated PsyQ source is the strict set and every other claimed
        # support ``.c`` is hand-maintained.  Legacy targets (and migrated
        # targets keeping the legacy support layout unclaimed) fall back to
        # ``source_dir/symbols/*.c`` plus ``source_dir/symbols.c``.
        if manifest.has_explicit_sources and any(
            Path(claimed).suffix == ".c" for claimed in manifest.support_sources
        ):
            psyq = Path(manifest.psyq_source) if manifest.psyq_source else None
            claimed_c = [
                root / claimed
                for claimed in manifest.support_sources
                if Path(claimed).suffix == ".c"
            ]
            strict_files = (
                [root / psyq] if psyq is not None and (root / psyq) in claimed_c else []
            )
            lenient_files = [path for path in claimed_c if path not in strict_files]
        else:
            bindings_dir = source_dir / "symbols"
            strict_files = (
                sorted(bindings_dir.rglob("*.c")) if bindings_dir.is_dir() else []
            )
            lenient_files = []
            top_level = source_dir / "symbols.c"
            if top_level.is_file():
                lenient_files.append(top_level)
        support_texts = {}
        for binding in strict_files:
            text = binding.read_text(encoding="utf-8")
            support_texts[binding] = text
            for name, address in parse_weak_symbol_bindings(text).items():
                if name not in by_address.get(address, ()):
                    errors.append(
                        f"binding/map drift: {binding.relative_to(root)} "
                        f"has {name} at 0x{address:08X}"
                    )
        for top_level in lenient_files:
            text = top_level.read_text(encoding="utf-8")
            support_texts[top_level] = text
            for name, address in parse_weak_symbol_bindings(text).items():
                if address not in by_address:
                    errors.append(
                        f"binding/map drift: {top_level.relative_to(root)} "
                        f"has {name} at 0x{address:08X}"
                    )
        # Naming rule: raw hex names must be the whole name; conflicts resolve
        # by a different name or a suffix, never an overlay-name prefix.
        for symbol in symbols:
            name = symbol.canonical_name
            if not RAW_SYMBOL_NAME_RE.fullmatch(name) and (
                PREFIXED_RAW_NAME_RE.search(name)
            ):
                errors.append(f"prefixed raw name: {path.relative_to(root)} has {name}")
        # Tracking rule: every non-address-named game symbol (SDK exempt)
        # needs a definition carrying its origin address: a lift file with a
        # matching @source tag, a tagged header declaration, or a matching
        # WEAK_SYMBOL_AT binding. A retained string needs its own Splat
        # boundary and a reference in the original image.
        sdk_names = {symbol.canonical_name for symbol in sdk}
        header = source_dir / "internal.h"
        header_text = header.read_text(encoding="utf-8") if header.is_file() else ""
        weak = parse_weak_symbol_bindings("\n".join(support_texts.values()))
        declaration_texts = None
        for symbol in symbols:
            name = symbol.canonical_name
            if RAW_SYMBOL_NAME_RE.fullmatch(name) or name in sdk_names:
                continue
            if symbol.address in lift_addresses:
                continue
            span = layout.find_boundary_at(symbol.address) if layout else None
            if span and span.kind == "textbin" and span.name == name:
                from harness.match.members import retained_string_sites
                from harness.match.storage import capture_data_binding

                try:
                    storage = capture_data_binding(
                        root,
                        manifest,
                        symbol.address,
                        name,
                        read_input,
                        manifests=manifests,
                    )
                    if retained_string_sites(manifest, storage, name, read_input):
                        continue
                except (OSError, ValueError) as exc:
                    errors.append(f"unverified retained string {name}: {exc}")
                    continue
            if (
                weak.get(name) == symbol.address
                or parse_declaration_source_tag(header_text, name) == symbol.address
            ):
                continue
            if declaration_texts is None:
                sources = manifest_header_paths(root, manifest) + sorted(
                    path
                    for path in manifest_source_paths(root, manifest)
                    if path.suffix == ".c"
                )
                declaration_texts = [
                    support_texts[source]
                    if source in support_texts
                    else source.read_text(encoding="utf-8")
                    for source in sources
                    if source != header
                ]
            if any(
                name in text
                and parse_declaration_source_tag(text, name) == symbol.address
                for text in declaration_texts
            ):
                continue
            from harness.match.members import resident_scalar
            from harness.match.storage import capture_data_binding

            if manifest.kind == "emi" and resident_scalar(
                manifest, symbol.address, read_input
            ):
                try:
                    if digest := resident_digest(symbol.address, name):
                        storage = capture_data_binding(
                            root,
                            manifest,
                            symbol.address,
                            name,
                            read_input,
                            manifests=manifests,
                        )
                        if (
                            storage.get("map_only")
                            and storage["original_sha256"] == digest
                        ):
                            continue
                except (OSError, ValueError) as exc:
                    errors.append(f"unverified resident binding {name}: {exc}")
                    continue
            errors.append(
                f"untracked symbol: {path.relative_to(root)} has {name} = "
                f"0x{symbol.address:08X} with no @source-tagged definition"
            )
    if selected_target is None or reviewed:
        from .debt import (
            collect_naming_debt,
            load_naming_baseline,
            naming_debt_regressions,
        )

        selected_manifests = (
            manifests
            if selected_target is None
            else {selected_target: manifests[selected_target]}
        )
        debt = collect_naming_debt(
            root, selected_manifests, claimed_only=selected_target is not None
        )
        errors.extend(naming_debt_regressions(debt, load_naming_baseline(root)))
        identities = [
            identity
            for target, manifest in selected_manifests.items()
            for identity in reviewed_function_identities(root, target, manifest)
        ]
        if selected_target is not None:
            names = {
                identity.folded_name
                for identity in identities
                if identity.compiled_name
                and not identity.compiled_name.startswith(("func_", "D_"))
            }
            for target, manifest in manifests.items():
                if target == selected_target:
                    continue
                if any(
                    symbol.canonical_name.casefold() in names
                    for symbol in load_map(map_path(root, target))
                ):
                    identities.extend(
                        identity
                        for identity in reviewed_function_identities(
                            root, target, manifest
                        )
                        if identity.folded_name in names
                    )
        errors.extend(
            str(finding)
            for finding in collision_findings(identities)
            if finding.verdict == "reject"
            and (
                selected_target is None
                or selected_target in {finding.left_target, finding.right_target}
            )
        )
        for target, manifest in selected_manifests.items():
            layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
            errors.extend(
                str(finding)
                for finding in splat_source_findings(root, target, manifest, layout)
                if finding.verdict == "reject"
            )
            layers = {
                "shared": load_map(shared_map_path(root)),
                "sdk": _sdk_symbols(root, manifest, manifests),
                "local": load_map(map_path(root, target)),
            }
            errors.extend(
                str(finding)
                for finding in composed_map_findings(layers)
                if finding.verdict == "reject"
            )
    ordinal_scope = (
        manifests
        if selected_target is None
        else {selected_target: manifests[selected_target]}
    )
    errors.extend(ordinal_findings(root, ordinal_scope, manifests))
    return errors
