"""Read file operands from the supported GNU MIPS assembly subset."""

from __future__ import annotations

import re
from functools import lru_cache

from harness.common.inputs import relative

# Only directives without file reads or textual substitution are admitted here.
_DIRECTIVES = frozenset(
    "align ascii asciz balign begin bend byte comm data def dim double end endef ent "
    "equ err error extern file fill float fmask frame global globl half hidden "
    "ident lcomm loc local long mask module nan option p2align popsection previous "
    "protected pushsection rdata rodata sbss scl sdata section set short size space "
    "stabd stabn stabs subsection tag text type val verstamp weak word zero bss".split()
)
_INVALID_TEXT = re.compile(r"[^\t\n -~]")
_IDENTIFIER = re.compile(r"[A-Za-z_$][A-Za-z0-9_.$]*")
_QUOTED = re.compile(r'"((?:\\[^\n]|[^"\\\n])*)"')
_TOKEN = re.compile(r'"(?:\\[^\n]|[^"\\\n])*"|/\*[\s\S]*?\*/|#[^\n]*|[;\n]')
_LABEL = re.compile(r"(?:[.A-Za-z_$][.A-Za-z0-9_$]*|[0-9]+):\s*")
_OPERATION = re.compile(r"(\.?[A-Za-z_][A-Za-z0-9_.]*)(?:[ \t]+(.*))?\Z")
_FILE_OPERAND = re.compile(
    r'"([A-Za-z0-9_./-]+)"(?P<range>(?:\s*,\s*(?:[0-9]+|0[xX][0-9a-fA-F]+)){0,2})\Z'
)


def assembler_file_operands(content: bytes, *, source: str) -> set[tuple[str, str]]:
    """Return the file operands of a supported assembler input."""
    return inspect_assembler_text(content, source=source)[0]


def inspect_assembler_text(
    content: bytes, *, source: str
) -> tuple[set[tuple[str, str]], set[str]]:
    """Return file operands and live identifier spellings, or refuse unsupported syntax.

    In particular, GAS macros and repetition are not expanded, and quoted
    operands cannot contain escapes. Debug `.file` names do not read files.
    """

    def unsupported():
        return ValueError(
            f"unsupported preservation assembler dependency syntax: {source}"
        )

    text = content.decode("utf-8").replace("\r\n", "\n")
    if _INVALID_TEXT.search(text):
        raise unsupported()
    operands, identifiers = set(), set()
    parts = []
    end = 0
    for token in _TOKEN.finditer(text + "\n"):
        prefix = text[end : token.start()]
        if (
            '"' in prefix
            or "'" in prefix
            or "\\" in prefix
            or "#" in prefix
            or "/*" in prefix
        ):
            raise unsupported()
        end = token.end()
        value = token.group()
        if value in ("\n", ";"):
            if parts:
                parts.append(prefix)
                line = "".join(parts).strip()
                parts.clear()
            else:
                line = prefix.strip()
        else:
            parts.append(prefix)
            if value[0] == '"':
                parts.append(value)
            elif value[0] == "/":
                parts.append(" ")
            elif value.endswith("\\") or re.match(
                r"#\s*(?:include|include_next|import)\b", value, re.I
            ):
                raise unsupported()
            continue
        if not line:
            continue
        result = _cached_statement(line) if len(line) <= 256 else _statement(line)
        if result is None:
            raise unsupported()
        names, operand = result
        identifiers.update(names)
        if operand is not None:
            operands.add(operand)
    return operands, identifiers


def _statement(line: str) -> tuple[tuple[str, ...], tuple[str, str] | None] | None:
    """Parse one complete statement after comment and separator handling."""
    live = _QUOTED.sub(" ", line) if '"' in line else line
    identifiers = _IDENTIFIER.findall(live)
    if line.startswith('"'):
        return None
    while label := _LABEL.match(line):
        line = line[label.end() :]
    if not line:
        return tuple(identifiers), None
    operation = _OPERATION.fullmatch(line)
    if operation is None:
        return None
    command, arguments = operation.groups()
    symbol_operands = arguments or ""
    if command == ".stabs":
        # Only the first operand is a string. The rest are expressions.
        record = re.fullmatch(r'"(?:\\[^\n]|[^"\\\n])*"\s*,\s*(.+)', symbol_operands)
        if record is None:
            return None
        symbol_operands = record[1]
    if '"' in symbol_operands and command not in {
        ".ascii",
        ".asciz",
        ".file",
        ".ident",
        ".include",
        ".incbin",
    }:
        # GAS accepts quoted symbol operands, not just literal strings.
        # Escaped or expression forms need a reviewed operand grammar.
        for value in _QUOTED.findall(symbol_operands):
            if not _IDENTIFIER.fullmatch(value):
                return None
            identifiers.append(value)
    if not command.startswith("."):
        return tuple(identifiers), None
    directive = command[1:]
    if directive in _DIRECTIVES:
        return tuple(identifiers), None
    operand = _FILE_OPERAND.fullmatch(arguments or "")
    if (
        directive not in {"include", "incbin"}
        or operand is None
        or (directive == "include" and operand["range"])
    ):
        return None
    return tuple(identifiers), (directive, relative(operand[1]))


_cached_statement = lru_cache(maxsize=8192)(_statement)
