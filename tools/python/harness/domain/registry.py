"""Resolved target registry.

Every target identity, path, and mapping fact lives here.  All other
modules receive a ``ResolvedTarget`` instead of independently resolving
paths from a ``TargetManifest``.
"""

from __future__ import annotations

from harness.common.paths import (
    target_manifest_path,
    target_reviewed_path,
    TARGETS_ROOT,
    TARGET_MANIFEST_NAME,
)

import hashlib
from harness.repository.memory import InMemoryCache
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path

from .layout import parse_splat_layout
from .psx import binary_offset_for
from .claims import (
    manifest_header_paths,
    manifest_source_paths,
    collect_manifest_source_addresses,
)
from .ids import FunctionId, TargetId, normalize_target_id, parse_function_id
from .manifests import TargetManifest, load_target_manifests
from .sources import CompiledSymbolError, reviewed_function_name
from .symbols import load_map, map_path


REGISTRY_CACHE: InMemoryCache[tuple, object] = InMemoryCache(
    "harness.domain.registry", maxsize=2048
)


def registry_cache_stats():
    """Return cache-adapter statistics for domain registry lookups."""
    return REGISTRY_CACHE.stats()


def clear_registry_cache() -> None:
    """Invalidate all domain registry cache entries."""
    REGISTRY_CACHE.clear()


def _file_stamp(path: Path) -> tuple[int, ...] | None:
    try:
        status = path.stat()
    except OSError:
        return None
    return (
        status.st_dev,
        status.st_ino,
        status.st_size,
        status.st_mtime_ns,
        status.st_ctime_ns,
    )


def _registry_fingerprint(
    root: Path, target_id: TargetId, manifest: TargetManifest, *, binary: bool = False
) -> tuple:
    claims = []
    for claim in (
        *manifest_source_paths(root, manifest),
        *manifest_header_paths(root, manifest),
    ):
        path = claim if claim.is_absolute() else root / claim
        claims.append((str(claim), _file_stamp(path)))
    paths = [
        root / TARGETS_ROOT / target_id.value / TARGET_MANIFEST_NAME,
        root / manifest.splat,
        map_path(root, target_id.value),
    ]
    if binary:
        paths.append(root / manifest.binary)
    return (
        tuple(_file_stamp(path) for path in paths),
        tuple(sorted(claims)),
        manifest.id.value,
        manifest.load_address,
    )


@dataclass(frozen=True)
class ResolvedTarget(HarnessRecord):
    """A fully resolved target with absolute repository-relative paths."""

    id: TargetId
    manifest_path: Path
    disc_id: str
    kind: str
    source_dir: Path
    binary_path: Path
    splat_path: Path
    reviewed_replay_path: Path
    load_address: int
    # Explicit build inputs and private headers (claim-aware; empty when the
    # target is unmigrated and uses the legacy source_dir inventory).
    source_paths: tuple[Path, ...] = ()
    header_paths: tuple[Path, ...] = ()

    @property
    def binary_end(self) -> int:
        return self.load_address + self.binary_size

    @property
    def binary_size(self) -> int:
        return self.binary_path.stat().st_size

    def function_id(self, address: int) -> str:
        return f"{self.id.value}@{address:08x}"

    def input_hash(self) -> str:
        """Return a composite hash of tracked input files."""

        pieces = [
            self.manifest_path.read_bytes() if self.manifest_path.is_file() else b"",
            self.binary_path.read_bytes() if self.binary_path.is_file() else b"",
            self.splat_path.read_bytes() if self.splat_path.is_file() else b"",
        ]
        return hashlib.sha256(
            b"\x00".join(hashlib.sha256(piece).digest() for piece in pieces)
        ).hexdigest()[:16]


@dataclass(frozen=True)
class ResolvedFunction(HarnessRecord):
    """One target-qualified function and every owned fact about it.

    Composes the existing authorities: manifest identity (target), metadata
    claim (source path), and map/Splat-agreed compiled symbol.  ``source`` is
    None when no authored lift claims the address; ``compiled_symbol`` is None
    when the target-local map/Splat has not yet agreed on a function symbol
    (e.g. a raw Splat boundary not yet owned by the map).
    """

    id: FunctionId
    target: ResolvedTarget
    manifest: TargetManifest
    source: Path | None
    compiled_symbol: str | None


def resolve_function(
    root: Path,
    value: str | FunctionId,
    *,
    manifests: dict[str, TargetManifest] | None = None,
) -> ResolvedFunction:
    """Resolve one ``TARGET@0xADDRESS`` selector (or parsed ID) to a function.

    Shares :func:`resolve_target`'s canonical manifest path/identity
    validation: a missing canonical manifest raises ``FileNotFoundError`` and
    a misplaced manifest whose ``id`` disagrees with its canonical path
    raises ``RuntimeError``.  Unlike :func:`resolve_target`, the target
    binary is intentionally not required.  The compiled symbol is computed
    only when the target-local map/Splat agree on one; the source claim is
    optional.
    """

    function = parse_function_id(value) if isinstance(value, str) else value
    return resolve_target_functions(root, (function,), manifests=manifests)[0]


def resolve_target_functions(
    root: Path,
    functions: tuple[FunctionId, ...],
    *,
    manifests: dict[str, TargetManifest] | None = None,
) -> list[ResolvedFunction]:
    """Resolve an ordered selection from one fresh scan of a single target."""
    if not functions:
        return []
    function = functions[0]
    if any(item.target.value != function.target.value for item in functions):
        raise ValueError("function selection spans multiple targets")
    manifest = (
        manifests.get(normalize_target_id(function.target.value).value)
        if manifests is not None
        else lookup_target_manifest(root, function.target.value)
    )
    if manifest is None:
        raise ValueError(f"unknown target: {function.target.value!r}")
    target_id = normalize_target_id(function.target.value)
    manifest_path = root / TARGETS_ROOT / target_id.value / TARGET_MANIFEST_NAME
    if not manifest_path.is_file():
        raise FileNotFoundError(f"target manifest missing: {manifest_path}")
    _validate_manifest_identity(root, target_id, manifest, manifest_path)
    key = (
        "functions",
        root,
        tuple(str(item) for item in functions),
        id(manifests) if manifests is not None else None,
    )
    fingerprint = _registry_fingerprint(root, target_id, manifest)

    def compute() -> list[ResolvedFunction]:
        target = _resolved_target(root, target_id, manifest)
        sources = {
            address: path
            for path, address in collect_manifest_source_addresses(root, manifest)
        }
        try:
            layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
            symbols = load_map(map_path(root, target.id.value))
        except (CompiledSymbolError, OSError):
            layout = None
        results = []
        for item in functions:
            compiled_symbol = None
            if layout is not None:
                try:
                    compiled_symbol = reviewed_function_name(
                        root,
                        target.id.value,
                        item.address,
                        layout=layout,
                        manifest=manifest,
                        symbols=symbols,
                    )
                except (CompiledSymbolError, OSError):
                    pass
            results.append(
                ResolvedFunction(
                    id=item,
                    target=target,
                    manifest=manifest,
                    source=sources.get(item.address),
                    compiled_symbol=compiled_symbol,
                )
            )
        return results

    return REGISTRY_CACHE.get_or_load(key, compute, fingerprint=fingerprint)


def payload_end_for(root: Path, manifest: TargetManifest) -> int:
    """Reviewed payload end for one target's original binary.

    A PS-X EXE image carries a 0x800 (2048-byte) loader header, so the
    payload that maps at ``load_address`` is the on-disk size minus that
    offset; raw binaries map their full size.
    """
    binary = root / manifest.binary
    if not binary.is_file():
        raise ValueError(f"target binary not found: {manifest.binary}")
    offset = binary_offset_for(binary.read_bytes())
    return manifest.load_address + binary.stat().st_size - offset


def resolve_target(root: Path, value: str) -> ResolvedTarget:
    """Resolve a shipped or canonical ID to a ``ResolvedTarget``.

    Raises ``ValueError`` if the ID is invalid, ``FileNotFoundError`` if
    the manifest or binary is missing, and ``RuntimeError`` if the manifest
    is structurally inconsistent with the canonical identity.
    """

    target_id = normalize_target_id(value)
    manifest_path = root / TARGETS_ROOT / target_id.value / TARGET_MANIFEST_NAME
    key = ("target", root, target_id.value)
    manifest_stamp = _file_stamp(manifest_path)
    if manifest_stamp is not None:
        manifests = load_target_manifests(root)
        manifest = manifests.get(target_id.value)
        if manifest is not None:
            binary = root / manifest.binary
            fingerprint = (manifest_stamp, _file_stamp(binary))
            hit, cached = REGISTRY_CACHE.lookup(key, fingerprint=fingerprint)
            if hit:
                return cached
    manifests = load_target_manifests(root)
    manifest = manifests.get(target_id.value)
    if manifest is None:
        raise ValueError(f"unknown target: {value!r} (canonical: {target_id.value!r})")
    if not manifest_path.is_file():
        raise FileNotFoundError(f"target manifest missing: {manifest_path}")
    _validate_manifest_identity(root, target_id, manifest, manifest_path)
    binary = root / manifest.binary
    if not binary.is_file():
        raise FileNotFoundError(f"target binary missing: {manifest.binary}")
    fingerprint = (manifest_stamp, _file_stamp(binary))
    return REGISTRY_CACHE.get_or_load(
        key,
        lambda: _resolved_target(root, target_id, manifest),
        fingerprint=fingerprint,
    )


def _resolved_target(
    root: Path, target_id: TargetId, manifest: TargetManifest
) -> ResolvedTarget:
    """Build the resolved target record without requiring the binary to exist."""

    return ResolvedTarget(
        id=target_id,
        manifest_path=target_manifest_path(root, target_id.value),
        disc_id=manifest.disc_id,
        kind=manifest.kind,
        source_dir=root / manifest.source_dir,
        binary_path=root / manifest.binary,
        splat_path=root / manifest.splat,
        reviewed_replay_path=target_reviewed_path(root, manifest.id.value),
        load_address=manifest.load_address,
        source_paths=tuple(manifest_source_paths(root, manifest)),
        header_paths=tuple(manifest_header_paths(root, manifest)),
    )


def lookup_target_manifest(root: Path, value: str) -> TargetManifest | None:
    """Return the ``TargetManifest`` for a shipped or canonical selector.

    Unlike :func:`resolve_target`, this never constructs resolved paths and
    never requires a target binary to exist.  Raises ``ValueError`` if the
    selector itself is malformed; returns ``None`` for a valid but unknown
    target.
    """

    target_id = normalize_target_id(value)
    return load_target_manifests(root).get(target_id.value)


def _validate_manifest_identity(
    root: Path, target_id: TargetId, manifest: TargetManifest, manifest_path: Path
) -> None:
    """Catch manifest/identity inconsistencies early."""

    expected_path = root / TARGETS_ROOT / target_id.value / TARGET_MANIFEST_NAME
    if manifest_path != expected_path:
        raise RuntimeError(
            f"manifest path {manifest_path.relative_to(root)} does not match "
            f"target ID {target_id.value!r}"
        )
    if target_id.kind == "executable" and manifest.kind != "executable":
        raise RuntimeError(
            f"ID {target_id.value!r} has executable kind but manifest is {manifest.kind!r}"
        )
    if target_id.kind == "emi" and manifest.kind != "emi":
        raise RuntimeError(
            f"ID {target_id.value!r} has emi kind but manifest is {manifest.kind!r}"
        )


def resolve_all_targets(root: Path) -> dict[str, ResolvedTarget]:
    """Return every promoted target resolved from manifests."""

    manifests = load_target_manifests(root)
    result: dict[str, ResolvedTarget] = {}
    for target_id_str, manifest in sorted(manifests.items()):
        try:
            resolved = resolve_target(root, target_id_str)
        except FileNotFoundError:
            continue
        result[target_id_str] = resolved
    return result


__all__ = [
    "ResolvedFunction",
    "ResolvedTarget",
    "lookup_target_manifest",
    "payload_end_for",
    "resolve_all_targets",
    "resolve_function",
    "resolve_target_functions",
    "resolve_target",
]
