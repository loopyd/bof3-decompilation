"""Bounded declaration and macro context from explicit local include dependencies."""

from __future__ import annotations

from harness.common.paths import INCLUDE_ROOT

import hashlib
from pathlib import Path
import re

from ..common.lexicon import iter_c_lexemes
from ..domain.c_context import declaration_names, declaration_statements
from ..domain.includes import local_include_files, parse_literal_includes
from ..macros.facts import parse_macro_definitions
from .base import ContextSection


_MAX_FILES = 64
_MAX_FILE_BYTES = 256000
_MAX_TOTAL_BYTES = 2000000
_MAX_EMITTED_BYTES = 32000
_IDENTIFIER = re.compile(r"\b[A-Za-z_]\w*\b")


def _identifiers(text: str) -> set[str]:
    """Ignore comment and literal spellings when following lexical dependencies."""
    parts = []
    start = 0
    for token in iter_c_lexemes(text):
        parts.append(text[start : token.start()])
        parts.append(" " * len(token.group()))
        start = token.end()
    parts.append(text[start:])
    return set(_IDENTIFIER.findall("".join(parts)))


def header_sections(
    root: Path, sources: dict[str, str], declared_headers: tuple[str, ...]
) -> tuple[list[ContextSection], list[dict], list[str]]:
    """Follow only local literal includes, then close used declarations and macros.

    Conditional alternatives remain separate and labelled; this is lexical evidence,
    not preprocessing or a statement that a declaration is active for this target.
    """
    root = root.resolve()
    texts: dict[Path, str] = {}
    total = 0
    gaps = []

    def read(path: Path) -> str:
        nonlocal total
        path = path.resolve()
        if not path.is_relative_to(root):
            raise ValueError(f"header dependency leaves repository: {path}")
        if path not in texts:
            size = path.stat().st_size
            if (
                len(texts) >= _MAX_FILES
                or size > _MAX_FILE_BYTES
                or total + size > _MAX_TOTAL_BYTES
            ):
                raise ValueError(
                    f"header dependency limit reached at {path.relative_to(root)}"
                )
            text = path.read_bytes().decode("utf-8")
            # Validate each node separately so one unsupported dependency does not
            # prevent independent sibling headers from contributing context.
            parse_literal_includes(text, source=str(path.relative_to(root)))
            texts[path] = text
            total += size
        return texts[path]

    def read_available(path: Path) -> str:
        try:
            return read(path)
        except (OSError, UnicodeError, ValueError) as error:
            gaps.append(f"header dependency omitted: {error}")
            return ""

    seeds = [root / rel for rel in sources]
    for rel in declared_headers:
        path = root / rel
        if Path(rel).is_absolute() or not path.resolve().is_relative_to(root):
            gaps.append(f"declared header leaves repository: {rel}")
            continue
        if path.is_file():
            seeds.append(path)
        else:
            gaps.append(f"missing declared header: {rel}")
    try:
        local_include_files(
            root,
            seeds,
            include_angle=True,
            strict=True,
            require_literal=True,
            replacements={root / rel: text for rel, text in sources.items()},
            read_source=read_available,
        )
    except (OSError, UnicodeError, ValueError) as error:
        gaps.append(f"header dependency traversal incomplete: {error}")
    # A seed with no dependencies is still evidence when declared by the manifest.
    for path in seeds:
        if path.relative_to(root).as_posix() not in sources:
            try:
                read(path)
            except (OSError, UnicodeError, ValueError) as error:
                gaps.append(str(error))
    # The include walker omits unresolved external headers. Surface missing quoted
    # dependencies and nonliteral directives rather than implying a closed context.
    for path, text in [(root / rel, text) for rel, text in sources.items()] + list(
        texts.items()
    ):
        try:
            includes = parse_literal_includes(text, source=str(path.relative_to(root)))
        except ValueError as error:
            gaps.append(str(error))
            continue
        for filename, quoted in includes:
            candidates = ([path.parent / filename] if quoted else []) + [
                root / filename,
                root / INCLUDE_ROOT / filename,
            ]
            if quoted and not any(
                candidate.is_file() and candidate.resolve().is_relative_to(root)
                for candidate in candidates
            ):
                gaps.append(
                    f"unresolved local include in {path.relative_to(root)}: {filename}"
                )
    records = []
    pins = []
    for path, text in sorted(texts.items()):
        if path.relative_to(root).as_posix() in sources:
            continue
        relative = path.relative_to(root).as_posix()
        pins.append(
            {"path": relative, "sha256": hashlib.sha256(text.encode()).hexdigest()}
        )
        lines = text.splitlines(keepends=True)
        for macro in parse_macro_definitions(text, relative):
            start = macro.source_line - 1
            end = start + 1
            while end < len(lines) and lines[end - 1].rstrip().endswith("\\"):
                end += 1
            body = "".join(lines[start:end])
            dependencies = (
                _identifiers(macro.body) - set(macro.parameters or ())
            ) | _identifiers(" ".join(macro.conditions))
            condition = "; ".join(macro.conditions) or "unconditional"
            records.append(
                (
                    relative,
                    {macro.name},
                    dependencies,
                    f"/* line {macro.source_line}; condition: {condition} */\n{body}",
                )
            )
        for statement in declaration_statements(text):
            names = set(declaration_names(statement))
            if names:
                records.append(
                    (relative, names, _identifiers(statement) - names, statement + "\n")
                )
    needed = (
        set().union(*(_identifiers(text) for text in sources.values()))
        if sources
        else set()
    )
    selected = set()
    while True:
        newly = {
            index
            for index, (_path, names, _dependencies, _text) in enumerate(records)
            if names & needed
        } - selected
        if not newly:
            break
        selected.update(newly)
        for index in newly:
            needed.update(records[index][2])
    by_path: dict[str, list[str]] = {}
    emitted = 0
    for index in sorted(selected):
        relative, _names, _dependencies, text = records[index]
        size = len(text.encode())
        if emitted + size > _MAX_EMITTED_BYTES:
            gaps.append(
                f"header context output limit reached; inspect required definitions in {relative}"
            )
            continue
        by_path.setdefault(relative, []).append(text)
        emitted += size
    sections = [
        ContextSection(
            f"{path} (lexical declarations/macros; conditional activity unverified)",
            "\n".join(parts),
        )
        for path, parts in by_path.items()
    ]
    return sections, pins, list(dict.fromkeys(gaps))
