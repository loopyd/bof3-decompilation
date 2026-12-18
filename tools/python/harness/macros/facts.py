"""Lexical records for C preprocessor macro definitions."""

from __future__ import annotations

import re
from bisect import bisect_right
from functools import lru_cache
from dataclasses import replace
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path

from harness.common.lexicon import mask_c_text
from harness.domain.policy import assembly_restrictions

_DIRECTIVE = re.compile(r"^\s*#\s*([A-Za-z_]\w*)")
_NAME = re.compile(r"[A-Za-z_]\w*")
_GENERATED = re.compile(
    r"(?:generated\s+by|auto[- ]?generated|do\s+not\s+edit|@generated)", re.IGNORECASE
)


@dataclass(frozen=True)
class MacroDefinition(HarnessRecord):
    """One source-ordered macro definition and its lexical context."""

    name: str
    parameters: tuple[str, ...] | None
    body: str
    conditions: tuple[str, ...]
    source_line: int
    classification: str
    restrictions: tuple[str, ...]
    generated: bool
    diagnostic: str | None = None


@dataclass(frozen=True)
class MacroUse(HarnessRecord):
    """One lexical use of a known macro spelling."""

    name: str
    arguments: str | None
    conditions: tuple[str, ...]
    source_line: int
    source_column: int
    context: str
    generated: bool


@lru_cache(maxsize=128)
def _use_pattern(names: frozenset[str]) -> re.Pattern[str]:
    return re.compile(r"\b(?:" + "|".join(map(re.escape, sorted(names))) + r")\b")


def _continued(line: str) -> tuple[str, bool]:
    stripped = line.rstrip()
    if not stripped.endswith("\\"):
        return line, False
    return line[: len(stripped) - 1].rstrip(), True


def _logical_directive(
    lines: list[str], masks: list[str], start: int
) -> tuple[str, str, int, bool]:
    raw_rows: list[str] = []
    mask_rows: list[str] = []
    index = start
    malformed = False
    while index < len(lines):
        raw, raw_continues = _continued(lines[index])
        masked, mask_continues = _continued(masks[index])
        continues = raw_continues and mask_continues
        raw_rows.append(raw if continues else lines[index])
        mask_rows.append(masked if continues else masks[index])
        if not continues:
            break
        index += 1
        if index == len(lines):
            malformed = True
            break
    return "\n".join(raw_rows), "\n".join(mask_rows), index, malformed


def _condition(keyword: str, value: str) -> str:
    value = " ".join(value.split())
    if keyword == "ifdef":
        return f"defined({value})"
    if keyword == "ifndef":
        return f"!defined({value})"
    return value


def _closing_parenthesis(text: str, start: int) -> int | None:
    depth = 0
    for index in range(start, len(text)):
        if text[index] == "(":
            depth += 1
        elif text[index] == ")":
            depth -= 1
            if depth == 0:
                return index
    return None


def _classification(parameters, body_mask, restrictions) -> str:
    if "absolute_symbol_binding" in restrictions:
        return "generated_binding"
    if "forbidden_matching_aid" in restrictions:
        return "forbidden_matching_aid"
    if "inline_assembly" in restrictions:
        return "matching_helper"
    if parameters is not None and "{" in body_mask:
        # A macro whose body declares a function is a template wherever it lives;
        # an extension-based rule misses templates that live in a header.
        return "body_emitting_template"
    return "object_like" if parameters is None else "function_like"


def _parse_definition(
    raw: str,
    masked: str,
    *,
    conditions: tuple[str, ...],
    source_line: int,
    generated: bool,
    malformed: bool,
) -> MacroDefinition | None:
    directive = _DIRECTIVE.match(masked)
    if directive is None or directive.group(1) != "define":
        return None
    name_match = _NAME.search(masked, directive.end())
    if name_match is None:
        return None
    name = name_match.group()
    body_start = name_match.end()
    parameters: tuple[str, ...] | None = None
    diagnostic = "unterminated macro continuation" if malformed else None
    if body_start < len(masked) and masked[body_start] == "(":
        close = _closing_parenthesis(masked, body_start)
        if close is None:
            parameters = ()
            body_start += 1
            diagnostic = diagnostic or "unterminated macro parameter list"
        else:
            parameter_text = masked[body_start + 1 : close].strip()
            parameters = (
                tuple(item.strip() for item in parameter_text.split(","))
                if parameter_text
                else ()
            )
            body_start = close + 1
    body = raw[body_start:].strip()
    body_mask = masked[body_start:].strip()
    restrictions = assembly_restrictions(name, body)
    if generated:
        restrictions += ("generator_owned",)
    return MacroDefinition(
        name=name,
        parameters=parameters,
        body=body,
        conditions=conditions,
        source_line=source_line,
        classification=_classification(parameters, body_mask, restrictions),
        restrictions=restrictions,
        generated=generated,
        diagnostic=diagnostic,
    )


def parse_macro_definitions(
    text: str, source: str | Path = "<memory>"
) -> tuple[MacroDefinition, ...]:
    """Parse source-ordered ``#define`` records without expanding them."""

    lines = text.splitlines()
    masks = mask_c_text("\n".join(lines)).split("\n") if lines else []
    conditions: list[str] = []
    definitions: list[MacroDefinition] = []
    generated = _GENERATED.search(text) is not None
    index = 0
    while index < len(lines):
        directive = _DIRECTIVE.match(masks[index])
        if directive is None:
            index += 1
            continue
        keyword = directive.group(1)
        value = masks[index][directive.end() :].strip()
        if keyword in {"if", "ifdef", "ifndef"}:
            conditions.append(_condition(keyword, value))
        elif keyword == "elif" and conditions:
            conditions[-1] = _condition(keyword, value)
        elif keyword == "else" and conditions:
            conditions[-1] = "else"
        elif keyword == "endif" and conditions:
            conditions.pop()
        elif keyword == "define":
            raw, masked, end, malformed = _logical_directive(lines, masks, index)
            definition = _parse_definition(
                raw,
                masked,
                conditions=tuple(conditions),
                source_line=index + 1,
                generated=generated,
                malformed=malformed,
            )
            if definition is not None:
                definitions.append(definition)
            index = end
        index += 1
    # Empty conditional stubs share the active definition's assembly restrictions.
    roles = {
        row.name: row
        for row in definitions
        if row.body
        and row.restrictions
        and row.classification
        in {"matching_helper", "generated_binding", "forbidden_matching_aid"}
    }
    return tuple(
        replace(
            row,
            classification=roles[row.name].classification,
            restrictions=roles[row.name].restrictions,
        )
        if not row.body and row.conditions and row.name in roles
        else row
        for row in definitions
    )


def _line_conditions(masks: list[str]) -> list[tuple[str, ...]]:
    conditions: list[str] = []
    result: list[tuple[str, ...]] = []
    for line in masks:
        directive = _DIRECTIVE.match(line)
        if directive is not None:
            keyword = directive.group(1)
            value = line[directive.end() :].strip()
            if keyword in {"if", "ifdef", "ifndef"}:
                conditions.append(_condition(keyword, value))
            elif keyword == "elif" and conditions:
                conditions[-1] = _condition(keyword, value)
            elif keyword == "else" and conditions:
                conditions[-1] = "else"
            elif keyword == "endif" and conditions:
                conditions.pop()
        result.append(tuple(conditions))
    return result


def parse_macro_uses(
    text: str, names: set[str] | frozenset[str]
) -> tuple[MacroUse, ...]:
    """Find lexical uses of known macro names without preprocessing C."""

    if not names:
        return ()
    lines = text.splitlines()
    masks = mask_c_text("\n".join(lines)).split("\n") if lines else []
    definition_lines: set[int] = set()
    for start, masked in enumerate(masks):
        directive = _DIRECTIVE.match(masked)
        if directive is None or directive.group(1) != "define":
            continue
        name = _NAME.search(masked, directive.end())
        if name is not None:
            masks[start] = (
                masked[: name.start()] + " " * len(name.group()) + masked[name.end() :]
            )
        index = start
        while index < len(lines):
            definition_lines.add(index)
            _row, continued = _continued(lines[index])
            if not continued:
                break
            index += 1
    conditions = _line_conditions(masks)
    generated = _GENERATED.search(text) is not None
    pattern = _use_pattern(frozenset(names))
    masked_text = "\n".join(masks)
    raw_text = "\n".join(lines)
    offsets: list[int] = []
    offset = 0
    for line in lines:
        offsets.append(offset)
        offset += len(line) + 1
    uses: list[MacroUse] = []
    for match in pattern.finditer(masked_text):
        line_index = bisect_right(offsets, match.start()) - 1
        column = match.start() - offsets[line_index]
        cursor = match.end()
        while cursor < len(masked_text) and masked_text[cursor].isspace():
            cursor += 1
        arguments = None
        if cursor < len(masked_text) and masked_text[cursor] == "(":
            close = _closing_parenthesis(masked_text, cursor)
            if close is not None:
                arguments = raw_text[cursor + 1 : close].strip()
        uses.append(
            MacroUse(
                name=match.group(),
                arguments=arguments,
                conditions=conditions[line_index],
                source_line=line_index + 1,
                source_column=column + 1,
                context="definition_body"
                if line_index in definition_lines
                else "expansion",
                generated=generated,
            )
        )
    return tuple(uses)


def parse_macro_file(path: str | Path) -> tuple[MacroDefinition, ...]:
    """Parse macro records from one UTF-8 source file."""

    source = Path(path)
    return parse_macro_definitions(source.read_text(encoding="utf-8"), source=source)


__all__ = [
    "MacroDefinition",
    "MacroUse",
    "parse_macro_definitions",
    "parse_macro_file",
    "parse_macro_uses",
]
