"""Bind literal function names to supported configured macro expansions."""

from __future__ import annotations

from harness.common.models import HarnessRecord, dataclass

from harness.common.lexicon import (
    c_preprocessing_tokens,
    direct_call_name,
    expression_end,
)
from harness.domain.functions import parse_function_records
from harness.domain.c_context import declaration_records


def expanded_argument_calls(source, located, names):
    """Trace a literal template argument to each parenthesized direct call."""
    records = parse_function_records(source, validate_progress=False)
    if len(records) != 1 or records[0].kind != "template":
        return {}
    record = records[0]
    invocation = source[record.implementation_start : record.implementation_end]
    arguments = literal_arguments(invocation)
    last = record.line + invocation.count("\n")
    tokens = []
    lines = []
    for line in range(record.line, last + 1):
        part = c_preprocessing_tokens("".join(located.get(line, ())))
        tokens.extend(part)
        lines.extend([line] * len(part))
    declarations = declaration_records(source)
    calls = {}
    for name in names:
        prototypes = [row for row in declarations if name in row.names]
        if (
            len(prototypes) != 1
            or prototypes[0].kind != "prototype"
            or prototypes[0].diagnostic
            or name not in arguments
        ):
            continue
        positions = [i for i, token in enumerate(tokens) if token == name]
        if positions and all(
            i > 0 and tokens[i - 1 : i + 3] == ["(", name, ")", "("] for i in positions
        ):
            # The compiler marks the start of the callee expression. Its opening
            # parenthesis can be on the preceding preprocessor line.
            calls[name] = [lines[i - 1] for i in positions]
    return calls


def literal_arguments(invocation: str) -> set[str]:
    """Return unique, unmodified identifier arguments of one invocation."""
    tokens = c_preprocessing_tokens(invocation)
    if len(tokens) < 3 or tokens[1] != "(":
        return set()
    start, depth = 2, 0
    names = set()
    for i in range(start, len(tokens)):
        token = tokens[i]
        if not depth and token in (",", ")"):
            if i == start + 1 and tokens[start].isidentifier():
                names.add(tokens[start])
            if token == ")":
                return {name for name in names if tokens.count(name) == 1}
            start = i + 1
        elif token == "(":
            depth += 1
        elif token == ")":
            depth -= 1
    return set()


def _cast_arguments(invocation, replacement):
    """Match a complete parenthesized pointer cast preserved as one operand."""
    start = 2
    depth = 0
    for i, token in enumerate(invocation[2:], 2):
        if token in {"(", "[", "{"}:
            depth += 1
        elif token in {")", "]", "}"} and depth:
            depth -= 1
            continue
        if depth or token not in {",", ")"}:
            continue
        cast = invocation[start:i]
        start = i + 1
        if len(cast) != 7:
            continue
        name = cast[5]
        if (
            cast[:2] == ("(", "(")
            and cast[2].isidentifier()
            and cast[3:5] == ("*", ")")
            and name.isidentifier()
            and cast[6] == ")"
            and invocation.count(name) == replacement.count(name) == 1
        ):
            pos = replacement.index(name)
            if pos >= 6 and replacement[pos - 6 : pos + 3] == ("(", *cast, ")"):
                yield name


def _expanded_arguments(before, after):
    """Pair disjoint invocations with balanced expressions in the same context."""
    from collections import Counter

    i = j = 0
    matched = Counter()
    while i < len(before) and j < len(after):
        if before[i] == after[j]:
            i += 1
            j += 1
            continue
        if (
            not before[i].isidentifier()
            or before[i + 1 : i + 2] != ("(",)
            or after[j] != "("
        ):
            return set()
        end = expression_end(before, i + 1)
        stop = expression_end(after, j)
        if not end or not stop:
            return set()
        replacement = after[j:stop]
        matched.update(_cast_arguments(before[i:end], replacement))
        for name in literal_arguments(" ".join(before[i:end])):
            if replacement.count(name) == 1:
                k = replacement.index(name)
                if replacement[k - 1 : k + 2] == ("(", name, ")"):
                    matched[name] += 1
        i, j = end, stop
    if i != len(before) or j != len(after):
        return set()
    return {
        name
        for name, count in matched.items()
        if before.count(name) == after.count(name) == count
    }


def literal_operands(
    before: tuple[str, ...],
    after: tuple[str, ...],
    *,
    condition_continues: bool = False,
) -> set[str]:
    """Track literal operands around substituted expressions."""
    names = set()
    callee = direct_call_name(before)
    if callee and direct_call_name(after) == callee:
        names.add(callee)
    start = 0
    for left, right in zip(before, after):
        if left != right:
            break
        start += 1
    # A later argument may expand independently. Only count a unique operand
    # whose argument, including the separating comma, is unchanged.
    if callee in names:
        i = 2
        while i < start:
            if before[i] in {"(", "["}:
                i = expression_end(before, i)
                if i is None:
                    break
                continue
            if before[i] == "," and i > 2:
                name = before[i - 1]
                if (
                    name.isidentifier()
                    and before[i - 2] in {"(", ")", ","}
                    and before.count(name) == after.count(name) == 1
                ):
                    names.add(name)
            i += 1
    if start == len(before) or not before[start].isidentifier():
        return names
    end = start + 1
    if before[end : end + 1] == ("(",):
        end = expression_end(before, end)
        if end is None:
            return names
    stop = len(after) - (len(before) - end)
    if stop <= start or before[end:] != after[stop:]:
        return names | _expanded_arguments(before, after)
    replacement = after[start:stop]
    if any(token in {";", "{", "}", "#", "##"} for token in replacement):
        return names
    # A single literal argument can become the address of an indexed base.
    # Require a pointer cast, the same operand and the unchanged subscript.
    if (
        end == start + 4
        and before[start + 1] == "("
        and before[start + 2].isidentifier()
        and before[end : end + 1] == ("[",)
        and len(replacement) >= 10
        and replacement[:2] == ("(", "(")
        and replacement[2].isidentifier()
        and all(token == "*" for token in replacement[3:-6])
        and replacement[-6:] == (")", "&", "(", before[start + 2], ")", ")")
        and before.count(before[start + 2]) == after.count(before[start + 2]) == 1
    ):
        names.add(before[start + 2])
    # A selector macro can change the index without changing the table.
    if (
        start == 4
        and before[0].isidentifier()
        and before[1] == "="
        and before[2].isidentifier()
        and before[3] == "["
        and before[end:] == ("]", ";")
        and expression_end(after, 3) == len(after) - 1
        and before.count(before[2]) == after.count(before[2]) == 1
    ):
        names.add(before[2])
    # A substituted lvalue leaves the right-hand operand intact.
    tail = before[end:]
    if tail[:1] == ("[",) and expression_end(tail, 0):
        if (
            len(tail) > 2
            and tail[1].isidentifier()
            and tail[2] == "["
            and before.count(tail[1]) == after.count(tail[1]) == 1
        ):
            names.add(tail[1])
    if start == 0 and tail[:1] == ("=",) and tail[-1:] == (";",):
        rhs = tail[1:-1]
        if len(rhs) >= 4 and rhs[0] == "(" and rhs[1].isidentifier() and rhs[2] == ")":
            rhs = rhs[3:]
        if (
            rhs
            and rhs[0].isidentifier()
            and before.count(rhs[0]) == after.count(rhs[0]) == 1
        ):
            index_end = expression_end(rhs, 1) if rhs[1:2] == ("[",) else None
            if len(rhs) == 1 or (
                index_end
                and (
                    index_end == len(rhs)
                    or (
                        index_end == len(rhs) - 2
                        and rhs[-2] == "."
                        and rhs[-1].isidentifier()
                    )
                )
            ):
                names.add(rhs[0])
    for i, name in enumerate(before):
        if not name.isidentifier() or before.count(name) != 1 or after.count(name) != 1:
            continue
        if start <= i < end:
            continue
        # Require literal expression context, excluding callees and declarations.
        if (
            i
            and before[i - 1] == "+"
            and before[i + 1 : i + 2] == ("->",)
            or i
            and before[i - 1] in {"(", "[", "-=", "+=", "&", "|"}
            and before[i + 1 : i + 2] in (("]",), ("&",), ("|",), (";",), (")",))
        ):
            names.add(name)
    if end > start + 1 and expression_end(replacement, 0) == len(replacement):
        if (
            replacement[0] == "("
            and (
                (start == 2 and condition_continues)
                or (start == 4 and before[:2] == ("if", "("))
            )
            and before[start - 1] == "=="
            and before[end:] == (")", "{")
            and before[start - 2].isidentifier()
            and before.count(before[start - 2]) == after.count(before[start - 2]) == 1
        ):
            names.add(before[start - 2])
        for name in literal_arguments(" ".join(before[start:end])):
            if replacement.count(name) == 1:
                i = replacement.index(name)
                if replacement[i - 1 : i + 2] == ("(", name, ")"):
                    names.add(name)
    return names


def _indexed_call(tokens: tuple[str, ...]) -> str | None:
    """Recognize a single indexed, zero-argument call statement."""
    if len(tokens) < 7 or not tokens[0].isidentifier() or tokens[1] != "[":
        return None
    end = expression_end(tokens, 1)
    if end and end > 3 and tokens[end:] == ("(", ")", ";"):
        return tokens[0]
    return None


def expanded_table_call(line: str, expansion: str) -> str | None:
    """Require the same unique literal table outside the expanded index."""
    authored = c_preprocessing_tokens(line)
    table = _indexed_call(authored)
    if table and authored.count(table) == 1:
        emitted = c_preprocessing_tokens(expansion)
        if emitted.count(table) == 1 and _indexed_call(emitted) == table:
            return table
    return None


@dataclass(frozen=True)
class ExpandedDefinition(HarnessRecord):
    name: str
    address: int
    line: int
    end_line: int
    table: str | None


def _definition_names(record, implementation):
    if record.kind == "template":
        return literal_arguments(implementation)
    return {record.spelling}


def definition_candidate(source: str, name: str, address: int) -> bool:
    """Reject references that cannot name an expanded function at this address."""
    return any(
        record.address == address
        and name
        in _definition_names(
            record, source[record.implementation_start : record.implementation_end]
        )
        for record in parse_function_records(source, validate_progress=False)
    )


def expanded_definitions(
    source: str, located: dict[int, list[str]]
) -> tuple[ExpandedDefinition, ...]:
    """Bind literal names to single functions emitted at their metadata spans."""
    from harness.build.expansion import expanded_function

    rows = []
    for record in parse_function_records(source, validate_progress=False):
        implementation = source[record.implementation_start : record.implementation_end]
        last = record.line + implementation.count("\n")
        fragment = "".join(
            part
            for number in range(record.line, last + 1)
            for part in located.get(number, ())
        )
        if not fragment.strip():
            continue
        try:
            name, body = expanded_function(fragment, record)
        except ValueError:
            continue
        names = _definition_names(record, implementation)
        if name not in names:
            continue
        table = None
        if record.kind == "template":
            tokens = c_preprocessing_tokens(body)
            start = tokens.index("{") + 1
            if ";" in tokens[start:]:
                call = _indexed_call(tokens[start : tokens.index(";", start) + 1])
                if call in names and tokens.count(call) == 1:
                    table = call
        rows.append(ExpandedDefinition(name, record.address, record.line, last, table))
    return tuple(rows)
