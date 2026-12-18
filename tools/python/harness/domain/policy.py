"""Reject artificial allocator and scheduling controls in authored lift inputs."""

from __future__ import annotations

import ast
import re
from pathlib import Path

from harness.common.lexicon import iter_c_lexemes
from harness.common.io import repo_layout
from harness.common.paths import is_path_within, INCLUDE_ROOT, SOURCE_ROOT

from .includes import local_include_files

_AID = re.compile(r"\b(?:(?P<pin>REGISTER_PIN)|CLOBBER_\w*|barrier)\b")
_ASM = re.compile(r"\b(?:asm|__asm|__asm__)\b")
_CONSTRAINTS = re.compile(
    r"\s*(?:(?:volatile|__volatile|__volatile__|inline|goto)\s*)*\([^)]*:"
)
_ASSEMBLY = re.compile(
    r"\s*(?:(?:volatile|__volatile|__volatile__|inline|goto)\s*)*"
    r'\(\s*((?:"[^"\\]*(?:\\.[^"\\]*)*"\s*)+)'
)
_REGISTER = re.compile(r"\$?[A-Za-z_0-9]+")


def assembly_restrictions(name: str, body: str) -> tuple[str, ...]:
    """Report reserved matching aids and assembly operations in a definition."""
    from harness.common.lexicon import c_preprocessing_tokens, mask_c_text

    code = mask_c_text(body)
    aid = _AID.fullmatch(name) or _AID.search(code)
    assembly = _ASM.search(code)
    if (
        aid
        or assembly
        and (
            re.search(r"\bregister\b", code) or _CONSTRAINTS.match(code, assembly.end())
        )
    ):
        pinned = aid["pin"] if aid else re.search(r"\bregister\b", code)
        return (
            "forbidden_matching_aid",
            "allocator_constraint" if pinned else "register_scheduling",
        )
    if not assembly:
        return ()
    tokens = c_preprocessing_tokens(body[assembly.end() :])
    if any(re.match(r'"\s*\.weak\s', token) for token in tokens):
        return ("absolute_symbol_binding",)
    if '""' in tokens:
        return ("forbidden_matching_aid", "register_scheduling")
    return ("inline_assembly",)


def validate_matching_text(text: str) -> None:
    """Reject forbidden aids, including aliases, without reading comment text."""
    text = re.sub(r"\\\r?\n", "", text)
    masked = list(text)
    assembly = list(text)
    for lexeme in iter_c_lexemes(text):
        blank = ["\n" if char == "\n" else " " for char in lexeme.group()]
        masked[lexeme.start() : lexeme.end()] = blank
        if lexeme.group().startswith(("/*", "//")):
            assembly[lexeme.start() : lexeme.end()] = blank
    code = "".join(masked)
    literal_code = "".join(assembly)
    aid = _AID.search(code)
    if aid is not None:
        raise ValueError(f"forbidden matching aid: {aid.group()}")
    for invocation in _ASM.finditer(code):
        if _CONSTRAINTS.match(code, invocation.end()):
            raise ValueError("forbidden asm register constraints or clobbers")
        operand = _ASSEMBLY.match(literal_code, invocation.end())
        try:
            template = ast.literal_eval(f"({operand[1]})") if operand else ""
        except (SyntaxError, ValueError):
            template = ""
        if not template.strip("\x00 \t\n\r\v\f") or _REGISTER.fullmatch(template):
            raise ValueError("forbidden register binding or artificial asm barrier")


def validate_matching_source(
    root: Path, source: Path, *, checked: set[Path] | None = None
) -> None:
    """Check the source and local header/template closure before native/cache use."""
    root = root.resolve()
    source = source.resolve()
    paths = [
        source,
        *local_include_files(
            root,
            [source],
            include_roots=(
                root / SOURCE_ROOT,
                root / INCLUDE_ROOT,
                repo_layout(root).psyq_include_dir,
            ),
            include_angle=True,
            completed=checked,
        ),
    ]
    toolchains = root / "toolchains"
    for path in paths:
        if checked is not None and path in checked:
            continue
        if is_path_within(path, toolchains):
            continue
        try:
            validate_matching_text(path.read_text(encoding="utf-8"))
        except (OSError, UnicodeError, ValueError) as error:
            raise ValueError(f"{path}: {error}") from error
    # A failed header must still invalidate every source that includes it.
    if checked is not None:
        checked.update(paths)
