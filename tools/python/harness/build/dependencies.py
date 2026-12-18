"""Bind source images and conservative literal dependency search generations."""

from __future__ import annotations

from harness.common.io import repo_layout

import copy
from collections.abc import Callable, Mapping
from contextlib import nullcontext
import hashlib
import re
from harness.common.models import HarnessRecord, dataclass
from functools import lru_cache
from pathlib import Path
from types import MappingProxyType

from harness.build.arguments import parse_arguments
from harness.common.inputs import InputBatch, relative
from harness.common.observation import PathWatch
from harness.common.paths import format_relative_path, INCLUDE_ROOT, SOURCE_ROOT
from harness.domain.includes import parse_literal_includes

_FILE_LIMIT = 64 * 1024 * 1024
_TOTAL_LIMIT = 128 * 1024 * 1024
_INPUT_LIMIT = 16384


@dataclass(frozen=True, slots=True)
class SourceImage(HarnessRecord):
    """Bind immutable source bytes to their nominal path, kind and expected digest."""

    source: str
    content: bytes
    kind: str
    sha256: str

    def __post_init__(self) -> None:
        if relative(self.source) != self.source or "\x00" in self.source:
            raise ValueError("source image requires a canonical repository path")
        if self.kind not in ("current", "retained", "prospective"):
            raise ValueError("unsupported source image kind")
        if type(self.content) is not bytes or len(self.content) > _FILE_LIMIT:
            raise ValueError("source image requires bounded immutable bytes")
        if not isinstance(self.sha256, str) or not re.fullmatch(
            r"[0-9a-f]{64}", self.sha256
        ):
            raise ValueError("source image requires an expected SHA-256")
        if hashlib.sha256(self.content).hexdigest() != self.sha256:
            raise ValueError("source image differs from its expected digest")

    def decode_text(self) -> str:
        """Decode this image without reopening its current filesystem spelling."""
        try:
            return self.content.decode("utf-8")
        except UnicodeError as error:
            raise ValueError(f"source image is not UTF-8: {self.source}") from error

    def describe(self) -> dict:
        """Describe seed provenance separately from captured physical inputs."""
        return {
            "source": self.source,
            "kind": self.kind,
            "sha256": self.sha256,
            "size": len(self.content),
        }


@lru_cache(maxsize=4096)
def _search_paths(root: Path, parent: Path | None, filename: str):
    """Cache candidate names only. Each snapshot still reads its own search results."""
    if Path(filename).is_absolute():
        return ()
    roots = (
        root / SOURCE_ROOT,
        root / INCLUDE_ROOT,
        repo_layout(root).psyq_include_dir,
    )
    searches = []
    for directory in roots if parent is None else (parent, *roots):
        candidate = directory / filename
        local = directory / "header.gcc"
        nested = candidate.parent / "header.gcc"
        searches.append((candidate, (local,) if nested == local else (local, nested)))
    return tuple(searches)


class IncludeSnapshot:
    """Keep one bounded search generation and reject later input/lookup mutations."""

    def __init__(
        self,
        root: Path,
        source: Path,
        *,
        image: SourceImage | None = None,
        forced: tuple[Path, ...] = (),
        overrides: Mapping[Path, bytes | None] | None = None,
        watch: PathWatch | None = None,
        sample: Callable[[Path], tuple[dict | None, bytes | None]] | None = None,
    ) -> None:
        self.root = root
        # Replay reads still pin their physical checkout entries, even absence.
        self._overrides = overrides if overrides is not None else {}
        self._watch = watch
        self._owns_watch = watch is None
        if sample is not None and self._owns_watch:
            raise ValueError("shared include samples require an owner watch")
        self._states: dict[Path, dict | None] = {}
        self._content: dict[Path, bytes] = {}
        self._includes: dict[Path, set[Path]] = {}
        self._total = 0
        self._failed = False
        self._active = False
        name = relative(format_relative_path(root, source))
        if image is not None and (
            not isinstance(image, SourceImage) or image.source != name
        ):
            raise ValueError("include source image differs from its nominal path")
        if len(forced) > _INPUT_LIMIT:
            raise ValueError("forced include seeds exceed the input bound")
        with InputBatch(root) if sample is None else nullcontext() as batch:

            def read(path):
                if sample is not None:
                    return sample(path)
                return batch.read(
                    path, max_bytes=_FILE_LIMIT, include_metadata=True, single_link=True
                )

            physical = image is None or image.kind == "current"
            if physical:
                content = self._read(read, source)
                if content is None:
                    raise ValueError(f"missing include source: {source}")
                if image is not None and image.content != content:
                    raise ValueError("current source image differs from captured bytes")
                image = SourceImage(
                    name,
                    content,
                    "retained" if source in self._overrides else "current",
                    hashlib.sha256(content).hexdigest(),
                )
            else:
                self._total += len(image.content)
                if self._total > _TOTAL_LIMIT:
                    raise ValueError("include search exceeds its byte bound")
            self.image = image
            pending = [(source, image.content)]
            scheduled = {source} if physical else set()
            for path in forced:
                content = self._read(read, path)
                if content is None:
                    raise ValueError(f"missing forced include source: {path}")
                if path not in scheduled:
                    scheduled.add(path)
                    pending.append((path, content))
            while pending:
                path, content = pending.pop()
                self._includes.setdefault(path, set())
                try:
                    text = content.decode("utf-8")
                except UnicodeError as error:
                    raise ValueError(f"include source is not UTF-8: {path}") from error
                parent = path.parent
                for filename, quoted in parse_literal_includes(text, source=str(path)):
                    search = _search_paths(root, parent if quoted else None, filename)
                    if not search:
                        raise ValueError(
                            f"external include filename: {path}: {filename}"
                        )
                    for candidate, mappings in search:
                        for mapping in mappings:
                            if self._read(read, mapping) is not None:
                                raise ValueError(
                                    f"unsupported compiler header mapping: {mapping}"
                                )
                        content = self._read(read, candidate)
                        if content is not None:
                            self._includes[path].add(candidate)
                            if candidate not in scheduled:
                                scheduled.add(candidate)
                                pending.append((candidate, content))
                            break
                    else:
                        raise ValueError(
                            f"unresolved literal include: {path}: {filename}"
                        )
        try:
            if self._states and self._owns_watch:
                self._watch = PathWatch(
                    set(self._states),
                    directories={
                        path.parent for path, state in self._states.items() if state
                    },
                )
            self._active = True
            if self._owns_watch:
                self.validate()
        except BaseException:
            self.close()
            raise

    def _read(self, read, path: Path) -> bytes | None:
        if path not in self._states:
            if len(self._states) >= _INPUT_LIMIT:
                raise ValueError("include search exceeds its input bound")
            if not self._owns_watch:
                self._watch.add_paths({path})
            state, content = read(path)
            self._states[path] = state
            content = self._overrides.get(path, content)
            if content is not None:
                self._total += len(content)
                if self._total > _TOTAL_LIMIT:
                    raise ValueError("include search exceeds its byte bound")
                self._content[path] = content
        return self._content.get(path)

    @property
    def content(self):
        return MappingProxyType(self._content)

    @property
    def paths(self) -> frozenset[Path]:
        return frozenset(self._states)

    def depends_on(self, source: Path, dependency: Path) -> bool:
        """Query captured literal edges from one seed without reopening inputs."""
        self.check()
        if source not in self._includes:
            raise ValueError("dependency source was not captured")
        pending, seen = [source], set()
        while pending:
            path = pending.pop()
            if path == dependency:
                return True
            if path not in seen:
                seen.add(path)
                pending.extend(self._includes[path] - seen)
        return False

    def describe_digests(self) -> dict[str, str | None]:
        """Return content pins, including absent search candidates, without copying metadata."""
        return {
            format_relative_path(self.root, path): None
            if state is None
            else state["sha256"]
            for path, state in self._states.items()
        }

    def describe_inputs(self) -> dict:
        """Describe captured present files and negative search candidates."""
        return {
            format_relative_path(self.root, path): copy.deepcopy(state)
            for path, state in sorted(self._states.items())
        }

    def validate(self) -> None:
        """Recheck the original sample without refreshing discovery or content."""
        self.check()
        try:
            with InputBatch(self.root) as batch:
                for path, expected in self._states.items():
                    state, _ = batch.read(
                        path,
                        max_bytes=_FILE_LIMIT,
                        include_metadata=True,
                        single_link=True,
                    )
                    if state != expected:
                        raise ValueError(f"include search input changed: {path}")
            self.check()
        except BaseException:
            self._failed = True
            raise

    def check(self) -> None:
        """Latch events between full endpoint verifications without rereading files."""
        if self._failed or not self._active:
            raise ValueError("include snapshot is closed or failed")
        try:
            if self._watch is not None:
                self._watch.validate()
        except BaseException:
            self._failed = True
            raise

    def close(self) -> None:
        """Release the watch without allowing this snapshot to be revived."""
        self._active = False
        watch, self._watch = self._watch, None
        if watch is not None and self._owns_watch:
            watch.close()


def collect_forced_paths(root: Path, arguments: list[str], cwd: Path) -> set[str]:
    """Bind explicit forced operands to canonical repository paths without reads."""
    if (
        not isinstance(arguments, list)
        or not arguments
        or any(not isinstance(argument, str) for argument in arguments)
    ):
        raise ValueError("profile requires ordered compiler arguments")
    paths = set()
    for argument in parse_arguments(arguments[1:]):
        if argument.role in {"-include", "-imacros"}:
            try:
                name = (cwd / argument.value).relative_to(root).as_posix()
            except ValueError:
                raise ValueError(
                    "profile forced inputs must be repository-local"
                ) from None
            paths.add(relative(name))
    return paths


def validate_include_search(root: Path, arguments: list[str]) -> None:
    """Require the literal include search supported by guarded snapshots."""
    parsed = parse_arguments(arguments[1:])
    roots = [
        str(path)
        for path in (
            root / SOURCE_ROOT,
            root / INCLUDE_ROOT,
            repo_layout(root).psyq_include_dir,
        )
    ]
    if [argument.value for argument in parsed if argument.role == "-I"] != roots or any(
        argument.role
        in {
            "-isystem",
            "-idirafter",
            "-iprefix",
            "-iwithprefix",
            "-iwithprefixbefore",
        }
        or argument.tokens[0] in {"-I-", "-nostdinc", "-nostdinc++"}
        or argument.tokens[0].startswith(
            (
                "-isystem",
                "-idirafter",
                "-iprefix",
                "-iwithprefix",
                "-iquote",
                "-isysroot",
                "-imultilib",
                "-imultiarch",
                "-Wp,",
                "-Xpreprocessor",
                "--",
            )
        )
        for argument in parsed
    ):
        raise ValueError("profile includes require the configured literal search roots")
