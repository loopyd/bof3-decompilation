"""Immutable canonical repository layout and per-invocation file state."""

from __future__ import annotations

from harness.common.paths import (
    SCALAR_HEADER_RELATIVE,
    SHARED_SYMBOLS_RELATIVE,
    SDK_MAP_RELATIVE,
    TARGETS_ROOT,
    REVIEWED_OVERLAY_NAME,
    TARGET_MANIFEST_NAME,
    TARGET_SYMBOLS_NAME,
    SOURCE_ROOT,
)

import hashlib
import io
import stat
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path
from types import MappingProxyType
from typing import Mapping

import os
from harness.common.directory import root_fd
from harness.common.links import read_linked_state
from harness.common.paths import format_relative_path
from harness.macros.index import MacroInput

from .claims import manifest_header_paths, manifest_source_paths
from .layout import ReviewedSplatLayout, parse_splat_text
from .manifests import TargetManifest, load_manifest_generation


class SnapshotBinaryError(ValueError):
    """Captured binary bytes disagree with the snapshot used to admit sources."""

    def __init__(self, target: str, path: Path):
        self.target = target
        super().__init__(f"stale Rizin snapshot bytes: {path}")


@dataclass(frozen=True)
class RepositoryFiles(HarnessRecord):
    """Immutable contained file state built in one canonical traversal."""

    root: Path
    paths: tuple[Path, ...]
    stats: Mapping[Path, tuple[int, int]]
    contents: Mapping[Path, bytes]
    digests: Mapping[Path, str]
    canonical_paths: Mapping[Path, Path]
    absent_paths: frozenset[Path]

    def canonical(self, path: Path) -> Path:
        """Return a prevalidated repository-owned regular file."""
        lexical = path if path.is_absolute() else self.root / path
        canonical = self.canonical_paths.get(lexical)
        if canonical is None:
            raise ValueError(f"unregistered repository input: {path}")
        return canonical

    def stat(self, path: Path) -> tuple[int, int]:
        """Return precomputed size and nanosecond mtime."""
        return self.stats[self.canonical(path)]

    def read(self, path: Path) -> bytes:
        """Return precomputed repository input bytes."""
        return self.contents[self.canonical(path)]

    def digest(self, path: Path) -> str:
        """Return a precomputed repository input digest."""
        return self.digests[self.canonical(path)]

    def read_optional(self, path: Path) -> bytes | None:
        """Read an owned input or return its explicitly captured absence."""
        lexical = path if path.is_absolute() else self.root / path
        return None if lexical in self.absent_paths else self.read(path)

    def text(self, path: Path, *, errors: str = "strict") -> str:
        """Decode captured UTF-8 with the ordinary universal-newline convention."""
        return io.StringIO(
            self.read(path).decode("utf-8", errors=errors), newline=None
        ).read()


@dataclass(frozen=True)
class RepositoryLayout(HarnessRecord):
    """Parsed targets plus one invocation-local repository file map."""

    manifests: Mapping[str, TargetManifest]
    splats: Mapping[str, ReviewedSplatLayout]
    source_paths: Mapping[str, tuple[Path, ...]]
    header_paths: Mapping[str, tuple[Path, ...]]
    files: RepositoryFiles
    type_input_rows: Mapping[str, tuple[tuple[str, str, str], ...]]
    macro_input_rows: Mapping[str, tuple[tuple[str, str, str, str], ...]]
    selected_map_rows: Mapping[str, tuple[tuple[str, str], ...]]
    macro_sources: Mapping[str, tuple[MacroInput, ...]]
    source_input_rows: Mapping[str, tuple[tuple[str, str], ...]]


def load_repository_layout(
    root: Path, *, targets: frozenset[str] | None = None
) -> RepositoryLayout:
    """Parse each canonical manifest/Splat and discover owned paths once."""
    root = root.resolve()
    descriptor = root_fd(root)
    try:
        return _capture_layout(root, descriptor, targets)
    finally:
        os.close(descriptor)


def _capture_layout(
    root: Path, descriptor: int, targets: frozenset[str] | None
) -> RepositoryLayout:
    from ..analysis.snapshot import (
        read_snapshot,
        snapshot_path,
        validate_snapshot_identity,
    )
    from ..analysis.typeimports import type_headers

    canonical_paths: dict[Path, Path] = {}
    stats: dict[Path, tuple[int, int]] = {}
    contents: dict[Path, bytes] = {}
    digests: dict[Path, str] = {}
    identities: dict[Path, tuple[int, ...]] = {}
    absent: set[Path] = set()

    def capture(
        name: str, *, missing_ok: bool = False, allow_links: bool = True
    ) -> bytes | None:
        path = root / name
        if path in absent:
            if missing_ok:
                return None
            raise FileNotFoundError(f"repository input absent during capture: {name}")
        if path in canonical_paths:
            if not allow_links and canonical_paths[path] != path:
                raise ValueError(f"transaction path is unsafe: {name}")
            return contents[canonical_paths[path]]
        captured = read_linked_state(
            root,
            name,
            missing_ok=missing_ok,
            allow_links=allow_links,
            held_root=descriptor,
        )
        if captured is None:
            absent.add(path)
            return None
        content, metadata, resolved = captured
        identity = tuple(
            stat.S_IFMT(metadata.st_mode)
            if field == "st_mode"
            else getattr(metadata, field)
            for field in (
                "st_dev",
                "st_ino",
                "st_mode",
                "st_nlink",
                "st_uid",
                "st_gid",
                "st_size",
                "st_mtime_ns",
                "st_ctime_ns",
            )
        )
        if resolved in contents and (
            contents[resolved] != content or identities[resolved] != identity
        ):
            raise ValueError(f"repository input changed between aliases: {name}")
        canonical_paths[path] = resolved
        canonical_paths[resolved] = resolved
        stats[resolved] = (metadata.st_size, metadata.st_mtime_ns)
        contents[resolved] = content
        identities[resolved] = identity
        digests[resolved] = hashlib.sha256(content).hexdigest()
        return content

    def capture_claim(name: str) -> bytes | None:
        return capture(name, missing_ok=True)

    generation = load_manifest_generation(
        root, read_manifest=capture, read_claim=capture_claim
    )
    manifests = generation.manifests
    if targets is not None:
        unknown = targets.difference(manifests)
        if unknown:
            raise ValueError(f"unknown target: {', '.join(sorted(unknown))}")
        manifests = {name: manifests[name] for name in sorted(targets)}
    splats = {
        target: parse_splat_text(
            io.StringIO(capture(manifest.splat).decode("utf-8"), newline=None).read(),
            manifest.load_address,
            origin=root / manifest.splat,
        )
        for target, manifest in manifests.items()
    }
    sources = {
        target: tuple(manifest_source_paths(root, manifest))
        if manifest.has_explicit_sources
        else ()
        for target, manifest in manifests.items()
    }
    headers = {
        target: tuple(manifest_header_paths(root, manifest))
        for target, manifest in manifests.items()
    }
    from harness.macros.index import (
        macro_input_rows,
        macro_inputs,
    )

    from .includes import IncludeResolution

    def read_macro_source(path: Path) -> str:
        canonical = canonical_paths.get(path)
        if canonical is not None:
            return contents[canonical].decode("utf-8")
        return capture(format_relative_path(root, path)).decode("utf-8")

    resolution = IncludeResolution()
    macro_sources = {
        target: tuple(
            macro_inputs(
                root,
                target,
                manifest,
                source_paths=sources[target],
                header_paths=headers[target],
                read_source=read_macro_source,
                validate_paths=False,
                resolution=resolution,
            )
        )
        for target, manifest in manifests.items()
    }
    resolution.verify()
    paths = {root / SCALAR_HEADER_RELATIVE}
    paths.update(row.path for rows in macro_sources.values() for row in rows)
    optional_paths = {
        root / SHARED_SYMBOLS_RELATIVE,
    }
    fallback_sources: dict[str, tuple[Path, ...]] = {}
    for target, manifest in manifests.items():
        paths.update(root / relative for relative in splats[target].symbol_map_paths)
        target_config = root / TARGETS_ROOT / target
        paths.update(
            (
                root / manifest.binary,
                root / manifest.splat,
                target_config / TARGET_MANIFEST_NAME,
            )
        )
        # Target and selected PsyQ maps are manifest-owned inputs. Reviewed
        # Splat composition independently owns every selected symbol map.
        paths.add(target_config / TARGET_SYMBOLS_NAME)
        paths.add(root / SDK_MAP_RELATIVE)
        reviewed = target_config / REVIEWED_OVERLAY_NAME
        optional_paths.add(reviewed)
        snapshot = snapshot_path(root, target)
        try:
            capture(manifest.binary)
        except FileNotFoundError as error:
            raise ValueError(f"missing target binary: {manifest.binary}") from error
        try:
            capture(format_relative_path(root, snapshot))
        except FileNotFoundError as error:
            raise ValueError(
                f"missing Rizin snapshot: {snapshot.relative_to(root)}"
            ) from error
        fallback_sources[target] = ()
        if not sources[target]:
            parsed = read_snapshot(
                snapshot,
                read_file=lambda path: capture(format_relative_path(root, path)),
            )
            errors = validate_snapshot_identity(parsed)
            if (
                errors
                or parsed.target != target
                or parsed.engine.get("name") != "rizin"
            ):
                raise ValueError(
                    f"invalid Rizin snapshot identity: {snapshot.relative_to(root)}"
                )
            if (
                parsed.inputs.get("binary_sha256")
                != hashlib.sha256(capture(manifest.binary)).hexdigest()
            ):
                raise SnapshotBinaryError(target, snapshot.relative_to(root))
            discovered = set()
            for function in parsed.functions:
                if function.source is None:
                    continue
                if not isinstance(function.source, str):
                    raise ValueError("invalid snapshot source path")
                source = Path(function.source)
                try:
                    relative = (
                        source.relative_to(root) if source.is_absolute() else source
                    )
                except ValueError as error:
                    raise ValueError(f"unowned snapshot source: {source}") from error
                if (
                    not relative.parts
                    or relative.parts[0] != SOURCE_ROOT
                    or ".." in relative.parts
                    or relative.suffix != ".c"
                ):
                    raise ValueError(f"unowned snapshot source: {source}")
                capture(relative.as_posix(), allow_links=False)
                discovered.add(root / relative)
            fallback_sources[target] = tuple(sorted(discovered))
        paths.add(snapshot)
        paths.update(sources[target])
        paths.update(headers[target])
        paths.update(fallback_sources[target])
    for path in sorted(optional_paths):
        content = capture(format_relative_path(root, path), missing_ok=True)
        if content is not None:
            paths.add(path)
            if path.name == REVIEWED_OVERLAY_NAME:
                paths.update(
                    root / name for name in type_headers(content.decode("utf-8"))
                )
    ordered_paths = tuple(sorted(paths))
    for path in ordered_paths:
        if path in canonical_paths:
            continue
        try:
            capture(format_relative_path(root, path))
        except FileNotFoundError as error:
            if path == root / SCALAR_HEADER_RELATIVE:
                raise ValueError(
                    "missing claimed type input: include/base/types.h"
                ) from error
            raise
    selected = {path: canonical_paths[path] for path in ordered_paths}
    selected.update((resolved, resolved) for resolved in tuple(selected.values()))
    resolved_paths = set(selected.values())
    files = RepositoryFiles(
        root,
        ordered_paths,
        MappingProxyType({path: stats[path] for path in resolved_paths}),
        MappingProxyType({path: contents[path] for path in resolved_paths}),
        MappingProxyType({path: digests[path] for path in resolved_paths}),
        MappingProxyType(selected),
        frozenset(optional_paths & absent),
    )
    from harness.types.inputs import type_input_rows

    type_rows = {
        target: tuple(
            type_input_rows(
                root,
                manifest,
                digest_file=files.digest,
                source_paths=sources[target],
                header_paths=headers[target],
                validate_paths=False,
            )
        )
        for target, manifest in manifests.items()
    }
    macro_rows = {
        target: tuple(
            macro_input_rows(
                root,
                target,
                manifest,
                digest_file=files.digest,
                source_paths=sources[target],
                header_paths=headers[target],
                validate_paths=False,
                inputs=macro_sources[target],
            )
        )
        for target, manifest in manifests.items()
    }
    selected_maps = {
        target: tuple(
            (path, files.digest(root / path))
            for path in splats[target].symbol_map_paths
        )
        for target in manifests
    }
    return RepositoryLayout(
        MappingProxyType(dict(generation.manifests)),
        MappingProxyType(splats),
        MappingProxyType(sources),
        MappingProxyType(headers),
        files,
        MappingProxyType(type_rows),
        MappingProxyType(macro_rows),
        MappingProxyType(selected_maps),
        MappingProxyType(macro_sources),
        MappingProxyType(
            {
                target: tuple(
                    (format_relative_path(root, path), files.digest(path))
                    for path in sorted(
                        set(sources[target]) | set(fallback_sources[target])
                    )
                )
                for target in manifests
            }
        ),
    )
