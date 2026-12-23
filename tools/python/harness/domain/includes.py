"""Bounded traversal of repository-local literal include dependencies."""

from __future__ import annotations

from harness.common.paths import INCLUDE_ROOT

from harness.repository.memory import InMemoryCache
import re
from collections.abc import Callable
from functools import lru_cache
from pathlib import Path


_LOCAL_INCLUDE_RE = re.compile(
    r'^\s*#\s*include\s*(?:"([^"]+)"|<([^>]+)>)', re.MULTILINE
)
_COMMENTS_AND_LITERALS = re.compile(
    r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*[\s\S]*?\*/'
)
_DIRECTIVES_CACHE = InMemoryCache("harness.domain.includes.directives", maxsize=512)


def _strip_comments(text: str) -> str:
    return _COMMENTS_AND_LITERALS.sub(
        lambda match: (
            " " + "\n" * match.group().count("\n")
            if match.group().startswith(("//", "/*"))
            else match.group()
        ),
        text,
    )


@lru_cache(maxsize=8192)
def _include_names(text: str, require_literal: bool) -> tuple[tuple[str, str], ...]:
    text = _strip_comments(re.sub(r"\\\r?\n", "", text))
    if require_literal:
        for directive in re.finditer(r"^\s*#\s*include\b[^\n]*", text, re.MULTILINE):
            if _LOCAL_INCLUDE_RE.fullmatch(directive.group().rstrip()) is None:
                raise ValueError("unresolved nonliteral include")
    return tuple(_LOCAL_INCLUDE_RE.findall(text))


@lru_cache(maxsize=8192)
def _include_candidates(
    parent: Path | None, roots: tuple[Path, ...], name: str
) -> tuple[Path, ...]:
    """Share lexical search paths without caching which candidate exists."""
    directories = roots if parent is None else (parent, *roots)
    return tuple(directory / name for directory in directories)


def parse_literal_includes(text: str, *, source: str) -> list[tuple[str, bool]]:
    """Parse conservative literal dependencies, rejecting unsupported directives."""
    if len(text) > 65536:
        return list(_parse_directives(text, source))
    return list(
        _DIRECTIVES_CACHE.get_or_load(
            (text, source), lambda: _parse_directives(text, source)
        )
    )


def _parse_directives(text: str, source: str) -> tuple[tuple[str, bool], ...]:
    if (
        "\x00" in text
        or re.search(r"\?\?[=/'()!<>-]", text)
        or "%:" in text
        or "\r" in text.replace("\r\n", "")
    ):
        raise ValueError(f"unsupported preprocessing spelling in {source}")
    text = re.sub(r"\\\r?\n", "", text)
    for token in _COMMENTS_AND_LITERALS.finditer(text):
        prefix = text[text.rfind("\n", 0, token.start()) + 1 : token.start()]
        if token.group().startswith(("/*", "//")) and re.fullmatch(
            r"\s*#\s*include\s*<[^>]*", _strip_comments(prefix)
        ):
            raise ValueError(f"unsupported angle include spelling in {source}")
        if token.group().startswith("/*") and "\n" in token.group():
            if "#" in prefix:
                raise ValueError(f"unsupported multiline directive comment in {source}")
    result = []
    for directive in re.finditer(r"^\s*#[^\n]*", _strip_comments(text), re.MULTILINE):
        value = directive.group().strip()
        keyword = re.match(r"#\s*([A-Za-z_][A-Za-z_0-9]*)", value)
        if keyword is None:
            if value != "#":
                raise ValueError(f"unsupported preprocessing directive in {source}")
            continue
        name = keyword.group(1)
        if name in {
            "define",
            "undef",
            "if",
            "ifdef",
            "ifndef",
            "elif",
            "else",
            "endif",
            "error",
            "line",
        }:
            continue
        match = _LOCAL_INCLUDE_RE.fullmatch(value)
        if name != "include" or match is None:
            raise ValueError(f"unsupported or nonliteral include directive in {source}")
        quoted, angle = match.groups()
        filename = quoted or angle
        if (
            not filename
            or any(character in filename for character in "\\\r\n")
            or Path(filename).as_posix() != filename
            or ".." in Path(filename).parts
            or (angle is not None and ("/*" in filename or "//" in filename))
        ):
            raise ValueError(f"unsupported include filename in {source}")
        result.append((filename, quoted is not None))
        if len(result) > 16384:
            raise ValueError(f"include directive count exceeds its bound: {source}")
    return tuple(result)


class IncludeResolution:
    """Share canonical search paths only within a single input capture."""

    def __init__(self) -> None:
        self._paths: dict[Path, Path] = {}
        self._regular: dict[Path, bool] = {}

    def resolve(self, path: Path) -> Path:
        if path not in self._paths:
            self._paths[path] = path.resolve()
        return self._paths[path]

    def is_file(self, path: Path) -> bool:
        if path not in self._regular:
            self._regular[path] = path.is_file()
        return self._regular[path]

    def verify(self) -> None:
        for path, present in self._regular.items():
            if path.is_file() != present:
                raise ValueError(f"include candidate changed during capture: {path}")
        for path, resolved in self._paths.items():
            if path.resolve() != resolved:
                raise ValueError(f"include search path changed during capture: {path}")


def local_include_files(
    root: Path,
    seeds: list[Path],
    *,
    include_roots: tuple[Path, ...] | None = None,
    include_angle: bool = False,
    replacements: dict[Path, str] | None = None,
    strict: bool = False,
    require_literal: bool = False,
    read_source: Callable[[Path], str] | None = None,
    completed: set[Path] | None = None,
    resolution: IncludeResolution | None = None,
) -> list[Path]:
    """Follow literal includes once per file, retaining repository containment.

    Defaults preserve quoted local/root/include lookup. Explicit include roots
    and angle lookup support one traversal across compiler search directories;
    angle includes do not search the including file's directory. Completed
    paths must cover their full closure in the same traversal context.
    """
    roots = (root, root / INCLUDE_ROOT) if include_roots is None else include_roots
    replacements = {path.resolve(): text for path, text in (replacements or {}).items()}
    # String prefixes and string identities keep the containment test and the
    # visited set cheap; building Path parents for every candidate dominated
    # whole-tree validation.
    base = root.as_posix().rstrip("/") + "/"
    resolve = (resolution or IncludeResolution()).resolve
    is_file = resolution.is_file if resolution is not None else Path.is_file

    found: list[Path] = []
    pending = list(seeds)
    seen = {path.as_posix() for path in pending}
    while pending:
        path = pending.pop()
        if path not in replacements and not path.is_file():
            continue
        try:
            text = (
                replacements[path]
                if path in replacements
                else read_source(path)
                if read_source is not None
                else path.read_text(encoding="utf-8")
            )
            try:
                names = _include_names(text, require_literal)
            except ValueError as error:
                raise ValueError(f"{error} in {path}") from error
        except (OSError, UnicodeDecodeError):
            if strict:
                raise
            continue
        for quoted, angle in names:
            if not quoted and not include_angle:
                continue
            name = quoted or angle
            candidates = _include_candidates(
                path.parent if quoted else None, roots, name
            )
            resolved = next(
                (
                    candidate
                    for candidate in (resolve(path) for path in candidates)
                    if candidate in replacements or is_file(candidate)
                ),
                None,
            )
            if resolved is None:
                continue
            if completed is not None and resolved in completed:
                continue
            key = resolved.as_posix()
            if key.startswith(base) and key not in seen:
                seen.add(key)
                found.append(resolved)
                pending.append(resolved)
    return found
