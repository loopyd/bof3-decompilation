"""Validation-safe process-local target-manifest cache."""

from __future__ import annotations

from harness.repository.memory import InMemoryCache
import hashlib
import os
import stat
from dataclasses import replace
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path
from types import MappingProxyType
from typing import Any, Callable, Mapping

from harness.common.directory import close_descriptors, open_parent_chain, root_fd
from harness.common.inputs import (
    InputBoundaryError,
    _capture_metadata,
    read_resolved_input,
    relative,
)
from harness.common.links import read_linked_state
from harness.common.paths import TARGETS_ROOT, is_path_within

TargetManifest = Any

ManifestFingerprint = tuple[tuple[str, str], ...]
ValidationFingerprint = tuple[tuple[str, int, str, str], ...]


@dataclass(frozen=True)
class ClaimFiles(HarnessRecord):
    """One canonical metadata pass over all manifest-claimed files."""

    fingerprint: ValidationFingerprint
    canonical: Mapping[str, Path]
    sizes: Mapping[str, int]


_CACHE = InMemoryCache("harness.domain.cache.manifests", maxsize=8)
_VALIDATED = InMemoryCache("harness.domain.cache.validation", maxsize=8)


def has_validation(
    root: Path, manifests: ManifestFingerprint, claims: ValidationFingerprint
) -> bool:
    """Return whether these exact freshly sampled inputs passed validation."""
    return _VALIDATED.get(root) == (manifests, claims)


def store_validation(
    root: Path, manifests: ManifestFingerprint, claims: ValidationFingerprint
) -> None:
    """Retain only the latest successful validation generation."""
    _VALIDATED.set(root, (manifests, claims))


def collect_manifest_paths(root: Path) -> list[str]:
    """Discover the complete repository-relative TOML set consumed by the loader."""
    paths, _ = collect_manifest_inventory(root)
    return paths


def collect_manifest_inventory(root: Path) -> tuple[list[str], list[str]]:
    """Return the manifests and all directories visited, including empty branches."""
    held_root = root_fd(root)
    try:
        return _manifest_inventory(root, held_root)
    finally:
        os.close(held_root)


def _manifest_inventory(root: Path, held_root: int) -> tuple[list[str], list[str]]:
    paths, directories = [], []
    pending = [TARGETS_ROOT]
    seen = set()
    entries_seen = 0
    while pending:
        name = pending.pop()
        try:
            chain, leaf = open_parent_chain(root, name, held_root=held_root)
            try:
                descriptor = os.open(
                    leaf,
                    os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW | os.O_CLOEXEC,
                    dir_fd=chain[-1],
                )
            finally:
                close_descriptors(chain)
        except FileNotFoundError:
            if name == TARGETS_ROOT:
                return [], []
            raise
        try:
            status = os.fstat(descriptor)
            identity = (status.st_dev, status.st_ino)
            if identity in seen or len(seen) >= 16384:
                raise ValueError("manifest directory inventory is aliased or oversized")
            seen.add(identity)
            directories.append(name)
            with os.scandir(descriptor) as entries:
                for entry in entries:
                    entries_seen += 1
                    if entries_seen > 65536:
                        raise ValueError("manifest tree entry count exceeds its bound")
                    relative = f"{name}/{entry.name}"
                    if entry.name.endswith(".toml"):
                        status = entry.stat(follow_symlinks=False)
                        if not (
                            stat.S_ISREG(status.st_mode) or stat.S_ISLNK(status.st_mode)
                        ):
                            raise ValueError(
                                f"manifest is not a regular file: {relative}"
                            )
                        paths.append(relative)
                    elif entry.is_dir(follow_symlinks=False):
                        pending.append(relative)
        finally:
            os.close(descriptor)
    return sorted(paths), sorted(directories)


_MANIFEST_MEMO = InMemoryCache("harness.domain.cache.manifest_memo", maxsize=2048)


def _manifest_stamp(status: os.stat_result) -> tuple[int, ...]:
    return (
        status.st_dev,
        status.st_ino,
        stat.S_IFMT(status.st_mode),
        status.st_size,
        status.st_mtime_ns,
        status.st_ctime_ns,
    )


def read_manifest_inputs(
    root: Path, *, read_manifest: Callable[[str], bytes] | None = None
) -> tuple[ManifestFingerprint, dict[Path, bytes]]:
    """Read each manifest once and return its content-keyed generation."""
    held_root = root_fd(root)
    try:
        return _manifest_inputs(root, read_manifest, held_root)
    finally:
        os.close(held_root)


def _manifest_inputs(root, read_manifest, held_root):
    contents = {}
    digests = {}
    for name in collect_manifest_paths(root):
        path = root / name
        # A regular manifest's own stat proves remembered bytes are still
        # exact, so repeated loads within a process reuse content and digest
        # instead of re-reading and re-hashing. Symlinked manifests read
        # through the confined chain every time; the link stat would not
        # observe target swaps.
        try:
            status = os.lstat(path)
        except OSError:
            status = None
        stamp = None if status is None else _manifest_stamp(status)
        # The memo records one exact disk byte generation per path; an
        # explicit reader supplies a different generation under the same
        # stat, so it must never short-circuit through the memo.
        memoizable = (
            read_manifest is None
            and stamp is not None
            and not stat.S_ISLNK(status.st_mode)
        )
        if memoizable:
            entry = _MANIFEST_MEMO.get(path, fingerprint=stamp)
            if entry is not None:
                digests[path], contents[path] = entry
                continue
        content = (
            read_linked_state(root, name, held_root=held_root)[0]
            if read_manifest is None
            else read_manifest(name)
        )
        if not isinstance(content, bytes):
            raise ValueError(f"manifest reader must return immutable bytes: {name}")
        contents[path] = content
        digests[path] = hashlib.sha256(content).hexdigest()
        if read_manifest is None and memoizable:
            try:
                settled = os.lstat(path)
            except OSError:
                settled = None
            if settled is not None and _manifest_stamp(settled) == stamp:
                _MANIFEST_MEMO.set(path, (digests[path], content), fingerprint=stamp)
    fingerprint = tuple((path.as_posix(), digests[path]) for path in contents)
    return fingerprint, contents


def clone_manifest(manifest: TargetManifest) -> TargetManifest:
    return replace(
        manifest,
        libraries=manifest.libraries.copy(),
        library_confidence=manifest.library_confidence.copy(),
        library_evidence=manifest.library_evidence.copy(),
        section_placements=manifest.section_placements.copy(),
    )


def collect_claim_paths(manifests: Mapping[str, TargetManifest]) -> list[str]:
    """Return every binary, source and header consulted by claim validation."""
    paths = {manifest.binary for manifest in manifests.values() if manifest.binary}
    for manifest in manifests.values():
        paths.update(manifest.sources)
        paths.update(manifest.support_sources)
        paths.update(manifest.headers)
    return sorted(relative(path) for path in paths)


def _observe_claim_parent(path: Path) -> tuple | None:
    try:
        status = path.stat(follow_symlinks=False)
    except (FileNotFoundError, NotADirectoryError):
        return None
    # Identity only. Timestamps change whenever *any* entry is added or removed, which
    # is exactly what concurrent lane writers do in a shared source directory, and the
    # claimed files themselves are hashed below. A replaced or retargeted directory
    # changes device, inode or file type, which is the hazard worth failing on.
    return (
        status.st_dev,
        status.st_ino,
        stat.S_IFMT(status.st_mode),
    )


@dataclass(frozen=True)
class ClaimGeneration(HarnessRecord):
    files: ClaimFiles
    leaves: tuple[tuple[Path, tuple[int, ...]], ...]
    parents: tuple[tuple[Path, tuple], ...]

    def current(self) -> bool:
        try:
            if any(
                _capture_metadata(os.lstat(path)) != stamp
                for path, stamp in self.leaves
            ):
                return False
            return all(
                _observe_claim_parent(path) == observed
                for path, observed in self.parents
            )
        except OSError:
            return False


_CLAIMS = InMemoryCache("harness.domain.claim_generation", maxsize=2)


def collect_claim_files(
    root: Path,
    manifests: dict[str, TargetManifest],
    *,
    read_claim: Callable[[str], bytes | None] | None = None,
    generation: ManifestFingerprint | None = None,
) -> ClaimFiles:
    """Bind claim validation to one exact byte sample per consulted path."""
    cacheable = read_claim is None and generation is not None
    if cacheable:
        prior = _CLAIMS.get(root, fingerprint=generation)
        if prior is not None and prior.current():
            return prior.files
    leaves = []
    rows = []
    canonical = {}
    sizes = {}
    parents = {}
    aliases = {}
    for relative_path in collect_claim_paths(manifests):
        path = root / relative_path
        resolved = path
        if read_claim is not None:
            content = read_claim(relative_path)
        else:
            directory = path.parent
            observation = parents.get(directory)
            if observation is None:
                parent = directory.resolve(strict=False)
                if not is_path_within(parent, root):
                    raise InputBoundaryError(relative_path)
                parents[directory] = (parent, _observe_claim_parent(parent))
            else:
                parent = observation[0]
            resolved = path if parent == directory else parent / path.name
            try:
                leaf = os.lstat(resolved)
            except (FileNotFoundError, NotADirectoryError):
                leaf = None
            if leaf is not None and stat.S_ISLNK(leaf.st_mode):
                leaf = None
                resolved = resolved.resolve(strict=False)
                aliases[path] = resolved
                if not is_path_within(resolved, root):
                    raise InputBoundaryError(relative_path)
                destination = resolved.parent
                if destination != parent and destination not in parents:
                    parents[destination] = (
                        destination,
                        _observe_claim_parent(destination),
                    )
            state, content = read_resolved_input(resolved, before=leaf)
            if leaf is None:
                cacheable = False
            elif cacheable:
                leaves.append((resolved, _capture_metadata(leaf)))
        if content is not None and not isinstance(content, bytes):
            raise ValueError(
                f"claim reader must return immutable bytes or None: {relative_path}"
            )
        if content is not None:
            rows.append(
                (
                    relative_path,
                    len(content),
                    hashlib.sha256(content).hexdigest()
                    if read_claim is not None
                    else state["sha256"],
                    resolved.as_posix(),
                )
            )
            canonical[relative_path] = resolved
            sizes[relative_path] = len(content)
        else:
            rows.append((relative_path, -1, "", ""))
            sizes[relative_path] = -1
    for parent, (expected, observed) in parents.items():
        message = f"manifest claim directory changed during validation: {parent}"
        try:
            current = parent.resolve(strict=False)
        except OSError as error:
            raise ValueError(message) from error
        if current != expected or _observe_claim_parent(current) != observed:
            raise ValueError(message)
    for path, expected in aliases.items():
        if path.resolve(strict=False) != expected:
            raise ValueError(f"manifest claim alias changed during validation: {path}")
    files = ClaimFiles(
        tuple(rows), MappingProxyType(canonical), MappingProxyType(sizes)
    )
    if cacheable:
        directories = {}
        for path, (expected, observed) in parents.items():
            if path != expected or observed is None or observed[2] != stat.S_IFDIR:
                return files
            directories[path] = observed
        for path in parents:
            for ancestor in path.parents:
                if ancestor in directories:
                    break
                observed = _observe_claim_parent(ancestor)
                if observed is None or observed[2] != stat.S_IFDIR:
                    return files
                directories[ancestor] = observed
        _CLAIMS.set(
            root,
            ClaimGeneration(files, tuple(leaves), tuple(directories.items())),
            fingerprint=generation,
        )
    return files


def get_manifests(
    root: Path, fingerprint: ManifestFingerprint
) -> dict[str, TargetManifest] | None:
    hit, cached = _CACHE.lookup(root, fingerprint=fingerprint)
    if not hit:
        cached = None
    if cached is None:
        return None
    return {key: clone_manifest(value) for key, value in cached.items()}


def store_manifests(
    root: Path,
    fingerprint: ManifestFingerprint,
    manifests: dict[str, TargetManifest],
) -> None:
    _CACHE.set(
        root,
        {key: clone_manifest(value) for key, value in manifests.items()},
        fingerprint=fingerprint,
    )
