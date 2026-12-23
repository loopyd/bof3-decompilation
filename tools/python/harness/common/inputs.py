"""Conservative native build input closure shared by type, macro and naming gates."""

from __future__ import annotations

import hashlib
import os
import stat
from functools import lru_cache
from pathlib import Path

from harness.common.observation import PathWatch, capture_directory_identity
from harness.repository.memory import InMemoryCache

_INPUT_FIELDS = (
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
_DIRECTORY_FLAGS = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW | os.O_CLOEXEC
_DIRECTORY_CACHE_SIZE = 256


class InputBoundaryError(ValueError):
    """A claimed input resolves outside the repository boundary."""

    def __init__(self, path: str):
        self.path = path
        super().__init__(f"claimed path escapes repository: {path}")


def _capture_metadata(status: os.stat_result) -> tuple[int, ...]:
    return (
        status.st_dev,
        status.st_ino,
        stat.S_IFMT(status.st_mode),
        status.st_nlink,
        status.st_uid,
        status.st_gid,
        status.st_size,
        status.st_mtime_ns,
        status.st_ctime_ns,
    )


@lru_cache(maxsize=8192)
def _ancestor_names(path: Path) -> tuple[str, ...]:
    """Cache lexical ancestry only; callers still observe every path component."""
    return tuple(map(os.fspath, (path, *path.parents)))


_OBSERVED: InMemoryCache[Path, tuple[str, bytes]] = InMemoryCache(
    "repository.inputs", maxsize=16384
)


def _check_ancestors(path: Path) -> None:
    for part in reversed(_ancestor_names(path.parent)):
        try:
            status = os.lstat(part)
        except (FileNotFoundError, NotADirectoryError):
            continue
        if stat.S_ISLNK(status.st_mode):
            raise ValueError(f"symlink input: {path}")


def observed_text(path: Path) -> str | None:
    """Return the memoized text of an unchanged regular input, else None.

    The bytes come from the same stat-proven sample that read_input caches,
    so a repeated read of an unchanged input costs a dict lookup instead of a
    fresh read. Inputs containing CR fall through to the caller's own
    universal-newline read; anything not currently memoized returns None.
    """
    try:
        observed = path.stat(follow_symlinks=False)
    except (FileNotFoundError, NotADirectoryError):
        return None
    if not stat.S_ISREG(observed.st_mode):
        return None
    _check_ancestors(path)
    entry = _OBSERVED.get(path, fingerprint=_capture_metadata(observed))
    if entry is None:
        return None
    content = entry[1]
    if b"\r" in content:
        return None
    return content.decode("utf-8")


def read_input(path: Path) -> tuple[dict | None, bytes | None]:
    """Bind input state to the exact bytes read between stable metadata samples."""
    _check_ancestors(path)
    return read_resolved_input(path)


def read_resolved_input(
    path: Path, *, before: os.stat_result | None = None
) -> tuple[dict | None, bytes | None]:
    """Read a leaf using the caller's immediate lstat and verified canonical parent."""
    if before is None:
        try:
            before = path.stat(follow_symlinks=False)
        except (FileNotFoundError, NotADirectoryError):
            before = None
    if before is not None and stat.S_ISLNK(before.st_mode):
        raise ValueError(f"symlink input: {path}")
    if before is None:
        try:
            path.stat(follow_symlinks=False)
        except (FileNotFoundError, NotADirectoryError):
            return None, None
        raise ValueError(f"input appeared during observation: {path}")
    if not stat.S_ISREG(before.st_mode):
        raise ValueError(f"not a regular input: {path}")
    # The key binds identity, file type and mutation metadata, so a changed file is
    # always re-read; repeated stable reads of the same input reuse the hash.
    metadata = _capture_metadata(before)
    digest, content = _OBSERVED.get_or_load(
        path, lambda: _read_stable_input(path, metadata), fingerprint=metadata
    )
    return {"sha256": digest}, content


def _read_stable_input(path: Path, metadata: tuple[int, ...]) -> tuple[str, bytes]:
    flags = os.O_RDONLY | os.O_NOFOLLOW | os.O_CLOEXEC | os.O_NONBLOCK
    descriptor = os.open(path, flags)
    try:
        opened = os.fstat(descriptor)
        if metadata != _capture_metadata(opened):
            raise ValueError(f"moving input: {path}")
        content = os.read(descriptor, min(opened.st_size + 1, 1 << 20))
        if len(content) != opened.st_size:
            with os.fdopen(descriptor, "rb", closefd=False) as stream:
                content += stream.read()
        if metadata != _capture_metadata(os.fstat(descriptor)):
            raise ValueError(f"moving input: {path}")
    finally:
        os.close(descriptor)
    _check_ancestors(path)
    if metadata != _capture_metadata(path.stat(follow_symlinks=False)):
        raise ValueError(f"moving input: {path}")
    return hashlib.sha256(content).hexdigest(), content


class InputBatch:
    """Reuse confined directory traversal within one verified input-reading pass."""

    def __init__(self, root: Path):
        self.root = Path(root)
        if self.root.anchor != "/" or Path(os.path.abspath(root)) != self.root:
            raise ValueError("input batch root must be canonical and absolute")
        self._directories: dict[Path, int] = {}
        self._children: dict[Path, int] = {}
        self._metadata: dict[Path, tuple[int, ...]] = {}
        self._chains: dict[Path, tuple[tuple[Path, Path], ...]] = {}
        self._missing: set[Path] = set()
        self._watch: PathWatch | None = None
        self._active = False
        self._closed = False
        self._failed = False
        self._first_failure: str | None = None

    def __enter__(self) -> InputBatch:
        if self._active or self._closed:
            raise ValueError("input batch cannot be reused")
        self._active = True
        try:
            self._watch = PathWatch({self.root})
            if self._open_directory(self.root) is None:
                raise ValueError("input batch root is missing")
        except BaseException:
            self._failed = True
            self._close()
            raise
        return self

    def __exit__(self, error_type, error, traceback) -> None:
        try:
            if error_type is None:
                self._verify()
        finally:
            self._close()

    def _require_active(self) -> None:
        if not self._active or self._closed or self._failed:
            detail = "" if self._first_failure is None else f": {self._first_failure}"
            raise ValueError(f"input batch is inactive or failed{detail}")

    def _note_failure(self, path: Path, error: BaseException) -> None:
        """Mark the batch failed and keep the first cause for later readers."""
        self._failed = True
        if self._first_failure is None:
            self._first_failure = f"{path}: {type(error).__name__}: {error}"

    def _release_directory(self, protected: Path) -> None:
        if len(self._directories) < _DIRECTORY_CACHE_SIZE:
            return
        for path in self._directories:
            if self._children.get(path) or protected.is_relative_to(path):
                continue
            descriptor = self._directories.pop(path)
            os.close(descriptor)
            parent = path.parent
            if path != parent:
                remaining = self._children.get(parent, 0) - 1
                if remaining > 0:
                    self._children[parent] = remaining
                else:
                    self._children.pop(parent, None)
            return

    def _open_directory(self, path: Path) -> int | None:
        self._require_active()
        if path in self._directories:
            descriptor = self._directories.pop(path)
            self._directories[path] = descriptor
            return descriptor
        parent = None
        if path != path.parent:
            parent = self._open_directory(path.parent)
            if parent is None:
                return None
        name = str(path) if parent is None else path.name
        try:
            before = os.stat(name, dir_fd=parent, follow_symlinks=False)
        except FileNotFoundError:
            if path in self._metadata:
                raise ValueError(
                    f"previously observed input parent disappeared: {path}"
                )
            try:
                os.stat(name, dir_fd=parent, follow_symlinks=False)
            except FileNotFoundError:
                return None
            raise ValueError(f"input parent appeared during observation: {path}")
        if stat.S_ISLNK(before.st_mode):
            raise ValueError(f"symlink input parent: {path}")
        if not stat.S_ISDIR(before.st_mode):
            if path in self._metadata:
                raise ValueError(f"previously observed input parent changed: {path}")
            return None
        self._release_directory(path)
        descriptor = os.open(name, _DIRECTORY_FLAGS, dir_fd=parent)
        try:
            expected = capture_directory_identity(before)
            if (
                capture_directory_identity(os.fstat(descriptor)) != expected
                or capture_directory_identity(
                    os.stat(name, dir_fd=parent, follow_symlinks=False)
                )
                != expected
                or self._metadata.get(path, expected) != expected
            ):
                raise ValueError(f"input parent changed during observation: {path}")
            self._metadata[path] = expected
            self._directories[path] = descriptor
            parent_path = path.parent
            if path != parent_path:
                self._children[parent_path] = self._children.get(parent_path, 0) + 1
        except BaseException:
            os.close(descriptor)
            raise
        return descriptor

    def _verify_chain(self, path: Path) -> None:
        chain = self._chains.get(path)
        if chain is None:
            chain = tuple(
                (ancestor, ancestor.parent)
                for ancestor in reversed((path, *path.parents))
            )
            self._chains[path] = chain
        for ancestor, parent in chain:
            linked = (
                os.stat(ancestor, follow_symlinks=False)
                if ancestor == parent
                else os.stat(
                    ancestor.name,
                    dir_fd=self._directories[parent],
                    follow_symlinks=False,
                )
            )
            if capture_directory_identity(linked) != self._metadata[ancestor]:
                raise ValueError(f"input parent detached or changed: {ancestor}")
        if (
            capture_directory_identity(os.fstat(self._directories[path]))
            != self._metadata[path]
        ):
            raise ValueError(f"input parent descriptor changed: {path}")

    def _observe_missing(self, parent: int, path: Path) -> None:
        try:
            os.stat(path.name, dir_fd=parent, follow_symlinks=False)
        except FileNotFoundError:
            self._missing.add(path)
            return
        raise ValueError(f"input appeared during observation: {path}")

    def _prepare_parent(self, path: Path) -> int | None:
        self._require_active()
        if (
            path.anchor != "/"
            or ".." in path.parts
            or path.parts[: len(self.root.parts)] != self.root.parts
        ):
            raise ValueError("input batch path must be canonical and confined")
        self._watch.add_paths({path})
        directory = path.parent
        parent = self._open_directory(directory)
        if parent is not None:
            self._verify_chain(directory)
        return parent

    def validate_path(self, path: Path) -> None:
        """Reject noncanonical components before a caller observes the input path."""
        try:
            parent = self._prepare_parent(path)
            if parent is not None:
                try:
                    status = os.stat(path.name, dir_fd=parent, follow_symlinks=False)
                except FileNotFoundError:
                    return
                if stat.S_ISLNK(status.st_mode):
                    raise ValueError(f"symlink input: {path}")
        except BaseException as error:
            self._note_failure(path, error)
            raise

    def _read(
        self,
        path: Path,
        *,
        max_bytes: int | None = None,
        include_metadata: bool = False,
        single_link: bool = False,
    ) -> tuple[dict | None, bytes | None]:
        if max_bytes is not None and (type(max_bytes) is not int or max_bytes < 0):
            raise ValueError("invalid input batch byte limit")
        if type(include_metadata) is not bool:
            raise ValueError("invalid input batch metadata selection")
        if type(single_link) is not bool:
            raise ValueError("invalid input batch link policy")
        parent = self._prepare_parent(path)
        if parent is None:
            self._missing.add(path)
            return None, None
        try:
            before = os.stat(path.name, dir_fd=parent, follow_symlinks=False)
        except FileNotFoundError:
            self._observe_missing(parent, path)
            return None, None
        if not stat.S_ISREG(before.st_mode):
            raise ValueError(f"not a regular input: {path}")
        if single_link and before.st_nlink != 1:
            raise ValueError(f"input has multiple links: {path}")
        if max_bytes is not None and before.st_size > max_bytes:
            raise ValueError(f"input exceeds batch byte limit: {path}")
        descriptor = os.open(
            path.name,
            os.O_RDONLY | os.O_NOFOLLOW | os.O_CLOEXEC | os.O_NONBLOCK,
            dir_fd=parent,
        )
        try:
            expected = _capture_metadata(before)
            if _capture_metadata(os.fstat(descriptor)) != expected:
                raise ValueError(f"moving input: {path}")
            with os.fdopen(descriptor, "rb", closefd=False) as stream:
                content = (
                    stream.read() if max_bytes is None else stream.read(max_bytes + 1)
                )
            if max_bytes is not None and len(content) > max_bytes:
                raise ValueError(f"input exceeds batch byte limit: {path}")
            if (
                _capture_metadata(os.fstat(descriptor)) != expected
                or _capture_metadata(
                    os.stat(path.name, dir_fd=parent, follow_symlinks=False)
                )
                != expected
            ):
                raise ValueError(f"moving input: {path}")
            state = {
                "sha256": hashlib.sha256(content).hexdigest(),
            }
            if include_metadata:
                state["metadata"] = dict(zip(_INPUT_FIELDS, expected, strict=True))
            return state, content
        finally:
            os.close(descriptor)

    def read(
        self,
        path: Path,
        *,
        max_bytes: int | None = None,
        include_metadata: bool = False,
        single_link: bool = False,
    ) -> tuple[dict | None, bytes | None]:
        """Read fresh bytes, optionally requiring one link before content access.

        Content, absence and successful validation are never cached.
        """
        try:
            return self._read(
                path,
                max_bytes=max_bytes,
                include_metadata=include_metadata,
                single_link=single_link,
            )
        except BaseException as error:
            self._note_failure(path, error)
            raise

    def _verify(self) -> None:
        self._require_active()
        self._watch.validate()
        for path in self._missing:
            parent = self._open_directory(path.parent)
            if parent is not None:
                self._observe_missing(parent, path)
        for path, expected in self._metadata.items():
            descriptor = self._open_directory(path)
            if descriptor is None:
                raise ValueError(f"input parent disappeared: {path}")
            linked = (
                os.stat(path, follow_symlinks=False)
                if path == path.parent
                else os.stat(
                    path.name,
                    dir_fd=self._directories[path.parent],
                    follow_symlinks=False,
                )
            )
            if (
                capture_directory_identity(linked) != expected
                or capture_directory_identity(os.fstat(descriptor)) != expected
            ):
                raise ValueError(f"input parent detached or changed: {path}")
        self._watch.validate()

    def _close(self) -> None:
        descriptors = tuple(self._directories.values())
        self._directories.clear()
        self._children.clear()
        self._chains.clear()
        self._active = False
        self._closed = True
        failure = None
        if self._watch is not None:
            try:
                self._watch.close()
            except OSError as error:
                failure = error
        for descriptor in reversed(descriptors):
            try:
                os.close(descriptor)
            except OSError as error:
                failure = error
        if failure is not None:
            raise failure


def file_state(path: Path):
    return read_input(path)[0]


def relative(value: str) -> str:
    if (
        not isinstance(value, str)
        or not value
        or value.startswith("/")
        or "\\" in value
        or any(p in {"", ".", ".."} for p in value.split("/"))
    ):
        raise ValueError("noncanonical repository input path")
    return value
