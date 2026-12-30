"""Disposable content-addressed summaries for target decompilation audits."""

from __future__ import annotations

from harness.common.paths import (
    COMPILER_CONFIG_ROOT,
    COMPILER_FLAGS_RELATIVE,
    COMPILER_VARIANTS_RELATIVE,
    INCLUDE_ROOT,
    SDK_MAP_RELATIVE,
    shared_symbols_path,
    target_manifest_path,
    target_symbols_path,
)

import hashlib
import json
from contextlib import ExitStack, closing
from dataclasses import asdict
from pathlib import Path
from time import perf_counter_ns
from typing import Iterable

from harness.common import profiling

from harness.build.compiler import (
    CONFIGURATION_PATH,
    build_compiler_arguments,
    parse_compiler_configuration,
    resolve_compiler_settings,
)
from harness.build.dependencies import IncludeSnapshot
from harness.build.dependencies import collect_forced_paths, validate_include_search
from harness.common.files import read_file
from harness.common.observation import PathWatch
from harness.common.digests import digest
from harness.common.process import ProcessCleanupError

from ..common.io import file_sha256
from ..domain.manifests import TargetManifest
from ..repository.status_cache import StatusCacheRepository
from .status_programs import StatusPrograms

_SCHEMA = "harness.decomp-status-cache/v12"
_CONFIGURATION = (
    COMPILER_FLAGS_RELATIVE,
    COMPILER_VARIANTS_RELATIVE,
)
_LIMIT = 4 * 1024 * 1024


def _paths(root: Path, manifest: TargetManifest) -> Iterable[Path]:
    yield root / "CMakeLists.txt"
    for name in _CONFIGURATION:
        yield root / name
    yield target_manifest_path(root, manifest.id.value)
    yield root / manifest.splat
    yield target_symbols_path(root, manifest.id.value)
    yield shared_symbols_path(root)
    yield root / SDK_MAP_RELATIVE
    for directory in (
        root / COMPILER_CONFIG_ROOT,
        root / INCLUDE_ROOT,
        root / manifest.source_dir,
    ):
        if directory.is_dir():
            yield from sorted(
                path
                for path in directory.rglob("*")
                if path.is_file() and path.suffix in {".cmake", ".h", ".inc"}
            )
    if manifest.headers:
        # Explicitly claimed private headers (may live outside source_dir).
        from ..domain.claims import manifest_header_paths

        for path in manifest_header_paths(root, manifest):
            if path.is_file() and path.suffix in {".cmake", ".h", ".inc"}:
                yield path
    # Explicit claim identity is part of the target fingerprint: adding or
    # removing a claimed source/support path invalidates the whole target
    # cache even when the files live outside source_dir.  Content of claimed
    # sources is covered per-source by source_fingerprint.
    for claimed in manifest.sources + manifest.support_sources:
        yield root / claimed


def target_fingerprint(root: Path, manifest: TargetManifest) -> str:
    """Bind the supplied target model, configuration and enumerated audit inputs."""

    started = perf_counter_ns()
    with closing(PathWatch({root / name for name in _CONFIGURATION})) as watch:
        fingerprint = _capture_target_fingerprint(root, manifest)
        watch.validate()
    if work := profiling.active:
        work.elapsed("target_fingerprint_ns", started)
        work.add("target_fingerprints")
    return fingerprint


def _capture_target_fingerprint(root: Path, manifest: TargetManifest) -> str:
    digest = hashlib.sha256(_SCHEMA.encode())
    digest.update(b"\0")
    digest.update(
        json.dumps(
            asdict(manifest), sort_keys=True, separators=(",", ":"), allow_nan=False
        ).encode()
    )
    digest.update(b"\0")
    configuration = None
    for path in dict.fromkeys(_paths(root, manifest)):
        relative = path.relative_to(root).as_posix()
        digest.update(relative.encode())
        digest.update(b"\0")
        if relative in _CONFIGURATION:
            content = read_file(root, relative, missing_ok=True, max_bytes=_LIMIT)
            if relative == CONFIGURATION_PATH:
                configuration = content
            fingerprint = (
                hashlib.sha256(content).hexdigest().encode()
                if content is not None
                else b"missing"
            )
        else:
            fingerprint = file_sha256(path).encode() if path.is_file() else b"missing"
        digest.update(fingerprint)
        digest.update(b"\0")
    seeds = tuple(
        root / name
        for name in dict.fromkeys(
            manifest.sources + manifest.support_sources + manifest.headers
        )
    )
    if seeds:
        flags, compilers = parse_compiler_configuration(
            (configuration or b"").decode("utf-8")
        )
        with ExitStack() as stack:
            snapshot = stack.enter_context(
                closing(IncludeSnapshot(root, seeds[0], forced=seeds[1:]))
            )
            snapshots = [snapshot]
            forced = set()
            for name in dict.fromkeys(manifest.sources + manifest.support_sources):
                if Path(name).suffix != ".c":
                    continue
                settings = resolve_compiler_settings(
                    name,
                    snapshot.content[root / name].decode("utf-8"),
                    flags,
                    compilers,
                )
                arguments = build_compiler_arguments(root, settings.flags)
                validate_include_search(root, arguments)
                forced.update(collect_forced_paths(root, arguments, Path.cwd()))
            if forced:
                paths = tuple(root / name for name in sorted(forced))
                snapshots.append(
                    stack.enter_context(
                        closing(IncludeSnapshot(root, paths[0], forced=paths[1:]))
                    )
                )
            for captured in snapshots:
                for name, state in captured.describe_inputs().items():
                    digest.update(name.encode())
                    digest.update(b"\0")
                    digest.update(state["sha256"].encode() if state else b"missing")
                    digest.update(b"\0")
                captured.validate()
            if (
                read_file(root, CONFIGURATION_PATH, missing_ok=True, max_bytes=_LIMIT)
                != configuration
            ):
                raise ValueError("compiler configuration changed during status capture")
            for captured in snapshots:
                captured.check()
    binary = root / manifest.binary
    digest.update(manifest.binary.encode())
    digest.update(b"\0")
    digest.update(file_sha256(binary).encode() if binary.is_file() else b"missing")
    return digest.hexdigest()


def source_fingerprint(source: Path, target_fingerprint: str) -> str:
    digest = hashlib.sha256(target_fingerprint.encode())
    digest.update(b"\0")
    digest.update(file_sha256(source).encode())
    return digest.hexdigest()


class MatchStatusCache(StatusCacheRepository):
    """SQLite-backed, throwaway cache whose misses are always safe to recompute."""

    def __init__(
        self,
        root: Path,
        *,
        read_only: bool = False,
        cached_inspections_only: bool = False,
    ) -> None:
        self.cached_inspections_only = cached_inspections_only
        self.programs: StatusPrograms | None = None
        super().__init__(root, read_only=read_only)

    def _programs(self) -> StatusPrograms:
        if self.programs is None:
            self.programs = StatusPrograms(self.root, inspections=self)
        return self.programs

    def prefetch(self, sources: list[Path]) -> None:
        if len(sources) < 2:
            return
        try:
            self._programs().prefetch(sources)
        except ProcessCleanupError:
            raise
        except (OSError, RuntimeError, ValueError, KeyError, TypeError):
            return

    def _tool_fingerprint(self, source: Path) -> str:
        return self._programs().fingerprint(source)

    def fingerprint(self, source: Path, target_key: str) -> str:
        """Unsupported or absent producer identity disables lookup and insertion."""
        try:
            tools = self._tool_fingerprint(source)
        except ProcessCleanupError:
            raise
        except (OSError, RuntimeError, ValueError, KeyError, TypeError):
            return ""
        return digest([source_fingerprint(source, target_key), tools])

    def validate(self) -> None:
        if self.programs is not None:
            self.programs.validate()

    def close(self) -> None:
        try:
            if self.programs is not None:
                self.programs.close()
        finally:
            super().close()


__all__ = [
    "MatchStatusCache",
    "source_fingerprint",
    "target_fingerprint",
]
