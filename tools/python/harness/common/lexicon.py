"""Ordered C comments and literals for lexical source inspection."""

from __future__ import annotations

import re
from collections.abc import Iterator

_LEXEME = re.compile(
    r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
    re.DOTALL,
)


def iter_c_lexemes(text: str) -> Iterator[re.Match[str]]:
    """Yield comments/literals in source order without interpreting their contents."""

    return _LEXEME.finditer(text)


_C_PP_TOKEN = re.compile(
    r'(?:L)?(?:"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\')'
    r"|[A-Za-z_]\w*|(?:\d|\.\d)(?:[eEpP][+-]|[\w.])*"
    r"|%:%:|>>=|<<=|\.\.\.|->|\+\+|--|&&|\|\||<<|>>|<=|>=|==|!="
    r"|[+*/%&|^!-]=|##|<:|:>|<%|%>|%:|[^\s]"
)


def c_preprocessing_tokens(text: str) -> tuple[str, ...]:
    """Ignore comments and spacing while retaining literal and operator tokens."""
    parts = []
    start = 0
    for match in iter_c_lexemes(text):
        parts.append(text[start : match.start()])
        value = match.group()
        parts.append(" " if value.startswith(("/*", "//")) else value)
        start = match.end()
    parts.append(text[start:])
    return tuple(_C_PP_TOKEN.findall("".join(parts)))


_IDENTIFIER = re.compile(r"\b[A-Za-z_][A-Za-z0-9_]*\b")


def c_identifiers(text: str) -> set[str]:
    """Collect distinct C identifiers outside comments and literals."""
    return set(_IDENTIFIER.findall(_LEXEME.sub(" ", text)))


def mask_c_text(text: str) -> str:
    """Blank C comments and literals while preserving offsets and newlines."""
    parts: list[str] = []
    start = 0
    for match in iter_c_lexemes(text):
        parts.append(text[start : match.start()])
        value = match.group()
        if "\n" in value:
            parts.append("\n".join(" " * len(line) for line in value.split("\n")))
        else:
            parts.append(" " * len(value))
        start = match.end()
    return "".join(parts) + text[start:]


def statement_at(lines: list[str], line: int) -> str:
    """Read masked C from a one-based line through the whole terminating line."""
    if line < 1:
        return ""
    for end in range(line, len(lines) + 1):
        if any(token in lines[end - 1] for token in ";{}"):
            return " ".join(lines[line - 1 : end])
    return ""


def expression_end(tokens: tuple[str, ...], start: int) -> int | None:
    """Return the offset after a balanced C argument list or index expression."""
    pairs = {"(": ")", "[": "]"}
    if start >= len(tokens) or tokens[start] not in pairs:
        return None
    stack = []
    for i in range(start, len(tokens)):
        token = tokens[i]
        if token in pairs:
            stack.append(pairs[token])
        elif token in (")", "]"):
            if stack.pop() != token:
                return None
            if not stack:
                return i + 1
        elif token in (";", "{", "}", "#", "##"):
            return None
    return None


def direct_call_name(tokens: tuple[str, ...]) -> str | None:
    """Identify a standalone call through a unique literal identifier."""
    if (
        len(tokens) >= 4
        and tokens[0].isidentifier()
        and tokens[1] == "("
        and tokens[-1] == ";"
        and tokens.count(tokens[0]) == 1
        and expression_end(tokens, 1) == len(tokens) - 1
    ):
        return tokens[0]
    return None
