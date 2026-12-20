"""Lift/symbol metadata tag parsers: the single authority for @source/@behavior.

Comment-syntax agnostic (`/* */` or `//`); hex is case-insensitive and the
`0x` prefix optional (legacy forms accepted, tree writes `0x` uppercase).
"""

from __future__ import annotations

import re

from harness.common.lexicon import iter_c_lexemes
from harness.repository.memory import InMemoryCache

SOURCE_TAG_RE = re.compile(r"@source\s+(?:0x)?([0-9A-Fa-f]{8})\b")
BEHAVIOR_TAG_RE = re.compile(r"@behavior (?:UNKNOWN: .+|[^\n]+)")
STATUS_TAG_RE = re.compile(r"@status\s+(exact|partial|invalid)\b")
MATCH_TAG_RE = re.compile(r"@match\s+([0-9]+(?:\.[0-9]+)?|unavailable)\b")
RESIDUAL_TAG_RE = re.compile(r"@residual\s+([^\n]+)")
KIND_TAG_RE = re.compile(r"@kind\s*:?\s*([A-Za-z_][A-Za-z0-9_]*)\b")
_TAG_OCCURRENCES = {
    "status": re.compile(r"@status\b"),
    "match": re.compile(r"@match\b"),
    "residual": re.compile(r"@residual\b"),
}
_COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.DOTALL)
_STRING_RE = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
DECLARATION_KINDS = frozenset(
    {"bss", "data", "function", "rodata", "string", "table", "unknown"}
)

# Raw address-encoding symbol names; conflicts resolve by a different name or
# a suffix, never an overlay-name prefix (`SCENA16_D_*` ban).
RAW_SYMBOL_NAME_RE = re.compile(r"^(?:func|D|T)_[0-9A-Fa-f]{8}$")
PREFIXED_RAW_NAME_RE = re.compile(r"(?:^|_)(?:func|D)_[0-9A-Fa-f]{8}\b")


def function_source_addresses(text: str) -> tuple[int, ...]:
    """List function tag leads without requiring complete lift metadata."""
    addresses = []
    for comment in iter_c_lexemes(text):
        body = comment.group()
        if not body.startswith(("/*", "//")) or "@source" not in body:
            continue
        if "@behavior" not in body and is_declaration_metadata(text, *comment.span()):
            continue
        addresses.extend(int(value, 16) for value in SOURCE_TAG_RE.findall(body))
    return tuple(addresses)


def count_function_metadata(text: str) -> int:
    """Count function metadata groups, including incomplete leading source tags."""

    groups: list[tuple[int, int, int]] = []
    for match in iter_c_lexemes(text):
        if not match.group().startswith(("/*", "//")):
            continue
        start, end = match.span()
        body = match.group()
        behaviors = len(re.findall(r"@behavior\b", body))
        sources = len(re.findall(r"@source\b", body))
        if not behaviors and is_declaration_metadata(text, start, end):
            sources = 0
        if groups and not text[groups[-1][0] : start].strip():
            _previous_end, previous_sources, previous_behaviors = groups[-1]
            groups[-1] = (
                end,
                sources + previous_sources,
                behaviors + previous_behaviors,
            )
        else:
            groups.append((end, sources, behaviors))
    return sum(max(sources, behaviors) for _end, sources, behaviors in groups)


def require_single_function(text: str) -> None:
    """Reject ambiguous file-level readers/editors until their record migration."""

    if (
        text.count("@behavior") > 1 or text.count("@source") > 1
    ) and count_function_metadata(text) > 1:
        raise ValueError(
            "multiple function metadata blocks require address-scoped access"
        )


def parse_source_tag(text: str) -> int | None:
    """Return the lift file's function address from its @source tag, or None.

    A tag in the same comment block as a `@behavior` identifies the file's
    function and wins immediately. Tags attached to data declarations
    (trailing on, or directly above, a declaration/definition) record a symbol's
    origin address without identifying the function and are skipped.
    """

    require_single_function(text)
    fallback = None
    comments = [
        comment
        for comment in iter_c_lexemes(text)
        if comment.group().startswith(("/*", "//"))
    ]
    for match in SOURCE_TAG_RE.finditer(text):
        comment = next(
            (
                comment
                for comment in comments
                if comment.start() <= match.start() < match.end() <= comment.end()
            ),
            None,
        )
        if comment is not None:
            if "@behavior" in comment.group():
                return int(match.group(1), 16)
            if is_declaration_metadata(text, comment.start(), comment.end()):
                continue
        if fallback is None:
            fallback = int(match.group(1), 16)
    return fallback


def parse_behavior_tag(text: str) -> str | None:
    """Return the @behavior tag text, or None when absent."""

    require_single_function(text)
    match = BEHAVIOR_TAG_RE.search(text)
    return match.group(0) if match is not None else None


def set_tag_line(text: str, tag: str, value: str) -> tuple[str, bool]:
    pattern = re.compile(
        rf"^([ \t]*(?:/\*|\*)?[ \t]*@){tag}\b[^\r\n]*",
        re.MULTILINE,
    )
    match = pattern.search(text)
    if match is None:
        return text, False
    return pattern.sub(rf"{match.group(1)}{tag} {value}", text, count=1), True


def _set_single_tag_line(text: str, tag: str, value: str) -> tuple[str, bool]:
    """Normalize one tag and preserve semicolon annotations as comment text."""

    pattern = re.compile(
        rf"^([ \t]*(?:/\*|\*|//)?[ \t]*)@{tag}\b((?:(?!\*/)[^\r\n])*)",
        re.MULTILINE,
    )
    matches = list(pattern.finditer(text))
    if not matches:
        return text, False
    comments = [
        comment
        for comment in iter_c_lexemes(text)
        if comment.group().startswith(("/*", "//"))
    ]
    for match in matches:
        tag_start = match.start() + len(match.group(1))
        comment = next(
            (
                comment
                for comment in comments
                if comment.start() <= tag_start < match.end() <= comment.end()
            ),
            None,
        )
        if comment is None or re.search(r"\\(?:\r?\n|\r?$)", comment.group()):
            raise ValueError("progress edits require unspliced C comment lines")
    fixed = text
    for index, match in reversed(list(enumerate(matches))):
        prefix = match.group(1)
        annotation = match.group(2).partition(";")[2].strip()
        replacement = f"{prefix}@{tag} {value}" if index == 0 else prefix
        if annotation:
            if re.search(r"@(status|match|residual)\b", annotation):
                raise ValueError("progress annotation contains another progress tag")
            note_prefix = prefix.replace("/*", " *", 1).rstrip() + " "
            newline = "\r\n" if "\r\n" in match.string else "\n"
            replacement += f"{newline}{note_prefix}{annotation}"
        fixed = fixed[: match.start()] + replacement + fixed[match.end() :]
    return fixed, True


def canonical_exact_progress(text: str) -> tuple[str, bool]:
    """Canonicalize an existing progress block without touching C syntax."""
    require_single_function(text)
    if not STATUS_TAG_RE.search(text):
        return text, False
    if not exact_progress_repair_candidate(text):
        raise ValueError("exact progress repair requires noncontradictory metadata")
    fixed, _ = _set_single_tag_line(text, "status", "exact")
    for tag, value, anchor in (
        ("match", "100.00", STATUS_TAG_RE),
        ("residual", "none", MATCH_TAG_RE),
    ):
        fixed, present = _set_single_tag_line(fixed, tag, value)
        if not present:
            match = anchor.search(fixed)
            if match is None:
                raise ValueError(f"{tag} insertion requires a preceding progress tag")
            comment = next(
                (
                    comment
                    for comment in iter_c_lexemes(fixed)
                    if comment.group().startswith(("/*", "//"))
                    and comment.start() <= match.start() < match.end() <= comment.end()
                ),
                None,
            )
            if comment is None or re.search(r"\\(?:\r?\n|\r?$)", comment.group()):
                raise ValueError(f"{tag} insertion requires an unspliced C comment")
            line_end = fixed.find("\n", match.start())
            line_end = len(fixed) if line_end < 0 else line_end
            if line_end and fixed[line_end - 1] == "\r":
                line_end -= 1
            line_start = fixed.rfind("\n", 0, match.start()) + 1
            prefix = fixed[line_start : match.start()]
            if not re.fullmatch(r"[ \t]*(?:/\*|\*|//)?[ \t]*", prefix):
                raise ValueError(f"{tag} insertion requires a progress comment line")
            if comment.group().startswith("/*"):
                prefix = prefix.replace("/*", " *", 1)
                if comment.end() - 2 < line_end:
                    line_end = comment.end() - 2
            newline = "\r\n" if "\r\n" in fixed else "\n"
            fixed = (
                fixed[:line_end] + f"{newline}{prefix}@{tag} {value}" + fixed[line_end:]
            )
    parse_progress_tags(fixed)
    return fixed, fixed != text


def parse_progress_tags(text: str) -> tuple[str, float | None, str] | None:
    """Return validated lift status, live match percentage, and residual."""

    require_single_function(text)
    occurrences = {
        name: len(pattern.findall(text)) for name, pattern in _TAG_OCCURRENCES.items()
    }
    if not any(occurrences.values()):
        return None
    if any(count == 0 for count in occurrences.values()):
        raise ValueError(
            "partial progress metadata requires @status, @match, and @residual"
        )
    if any(count != 1 for count in occurrences.values()):
        raise ValueError("progress metadata tags must occur exactly once")
    statuses = STATUS_TAG_RE.findall(text)
    matches = MATCH_TAG_RE.findall(text)
    residuals = [
        value.strip().removesuffix("*/").strip()
        for value in RESIDUAL_TAG_RE.findall(text)
    ]
    if not statuses or not matches or not residuals:
        raise ValueError(
            "partial progress metadata requires @status, @match, and @residual"
        )
    if len(statuses) != 1 or len(matches) != 1 or len(residuals) != 1:
        raise ValueError("progress metadata tags must occur exactly once")
    status = statuses[0]
    value = matches[0]
    match = None if value == "unavailable" else float(value)
    residual = residuals[0]
    if match is not None and not 0.0 <= match <= 100.0:
        raise ValueError("@match must be between 0 and 100")
    if status == "exact" and (match != 100.0 or residual != "none"):
        raise ValueError("exact progress requires @match 100 and @residual none")
    if status == "partial" and (match == 100.0 or residual == "none"):
        raise ValueError("partial progress requires a non-100 match and residual")
    return status, match, residual


def exact_progress_repair_candidate(text: str) -> bool:
    """Classify missing exact metrics without treating the claim as live proof."""

    candidate = text
    for tag, value in (("match", "100.00"), ("residual", "none")):
        if not _TAG_OCCURRENCES[tag].search(text):
            candidate += f"\n/* @{tag} {value} */"
    try:
        return parse_progress_tags(candidate) == ("exact", 100.0, "none")
    except ValueError:
        return False


def lift_lifecycle(text: str | None) -> str:
    """Derive the indexed lift status from one lift's progress tags.

    Consumes :func:`parse_progress_tags` so the exact/partial/invalid
    lifecycle never diverges from the domain tag authority:

    - ``None`` text (no claimed source) is ``unlifted``;
    - incomplete progress metadata (the parser requires @status, @match,
      and @residual together) is ``invalid``;
    - a claimed lift with no progress tags at all is unproven, so it is
      ``partial``, never ``exact``;
    - ``@status exact`` counts as ``exact`` only with a 100% live match;
      an exact claim without it is ``invalid``.
    """

    if text is None:
        return "unlifted"
    try:
        progress = parse_progress_tags(text)
    except ValueError:
        return "invalid"
    if progress is None:
        return "partial"
    status, match, _residual = progress
    if status == "partial":
        return "partial"
    if status == "invalid":
        return "invalid"
    if status == "exact" and match is not None and match == 100.0:
        return "exact"
    return "invalid"


def _classify_declaration_line(text: str, name: str | None = None) -> str | None:
    """Distinguish declaration starts from functions without parsing initializers."""

    code = _COMMENT_RE.sub("", text).strip()
    if not code or code.startswith("*"):
        return None
    named = re.search(rf"\b{re.escape(name)}\b", code) if name is not None else None
    if name is not None and named is None:
        return None
    if re.match(r"extern\b[^;{}]*\([^;{}]*\)\s*\{", code):
        return "function"
    if re.match(r"(?:extern|typedef)\b|#\s*define\b", code):
        return "declaration"
    if re.match(r"(?:return|if|while|for|switch|goto|else|do)\b", code):
        return None
    data = re.match(
        r"(?:(?:static|const|volatile|signed|unsigned|short|long)\s+)*"
        r"(?:struct\s+\w+|union\s+\w+|enum\s+\w+|[A-Za-z_]\w*)"
        r"(?:\s+|\s*\*+\s*)(?P<name>[A-Za-z_]\w*)"
        r"(?:\s*\[[^]]*\])*\s*(?:=|;)",
        code,
    )
    if data is not None:
        return "declaration" if name is None or data.group("name") == name else None
    if name is None and re.match(
        r"(?:[A-Za-z_]\w*\s+)+\**\s*[A-Za-z_]\w*\s*\([^;{}]*\)\s*;", code
    ):
        return "declaration"
    if (named is not None and code[named.end() :].lstrip().startswith("(")) or (
        re.search(r"\b[A-Za-z_]\w*\s*\([^;{}]*\)\s*[;{]", code)
    ):
        return "function"
    return None


def is_declaration_metadata(text: str, start: int, end: int) -> bool:
    """Identify origin metadata attached to data, macros or non-body declarations."""

    before = text[text.rfind("\n", 0, start) + 1 : start]
    return (
        before.rstrip().endswith(";")
        or _classify_declaration_line(before) == "declaration"
        or _classify_declaration_line(text[end:]) == "declaration"
    )


def _attached_comment_start(lines: list[str], declaration_index: int) -> int:
    start = declaration_index
    in_block = False
    for index in range(declaration_index - 1, -1, -1):
        stripped = lines[index].strip()
        if not stripped:
            break
        if in_block:
            start = index
            if "/*" in stripped:
                in_block = False
            continue
        if stripped.startswith("//"):
            start = index
            continue
        if stripped.startswith(("/*", "*")) and stripped.endswith("*/"):
            start = index
            in_block = "/*" not in stripped
            continue
        break
    return start


def _kind_tags_by_line(text: str) -> dict[int, list[str]]:
    tags: dict[int, list[str]] = {}
    cursor = line = 0
    for comment in _COMMENT_RE.finditer(text):
        body = comment.group(0)
        occurrences = len(re.findall(r"@kind\b", body))
        matches = KIND_TAG_RE.findall(body)
        if occurrences != len(matches):
            raise ValueError("malformed @kind tag")
        line += text.count("\n", cursor, comment.start())
        cursor = comment.start()
        for value in matches:
            value = value.lower()
            if value not in DECLARATION_KINDS:
                raise ValueError(f"unknown @kind value: {value}")
            tags.setdefault(line, []).append(value)
    code_without_comments = _STRING_RE.sub("", _COMMENT_RE.sub("", text))
    if re.search(r"@kind\b", code_without_comments):
        raise ValueError("@kind tag outside a comment")
    return tags


class DeclarationKinds:
    """Validate attachment once per content generation, then resolve names locally."""

    def __init__(self, text: str) -> None:
        self.text = text
        self.lines = text.splitlines()
        self.tags = _kind_tags_by_line(text)
        self.attached: dict[int, str] = {}
        self.occurrences: dict[str, list[int]] = {}
        self.conflict = False
        for index, line in enumerate(self.lines):
            code = _COMMENT_RE.sub("", line)
            for identifier in set(re.findall(r"\b\w+\b", code)):
                self.occurrences.setdefault(identifier, []).append(index)
            if _classify_declaration_line(line) is None:
                continue
            start = _attached_comment_start(self.lines, index)
            candidates = [i for i in range(start, index + 1) if i in self.tags]
            origins = [i for i in candidates if "@source" in self.lines[i]]
            if len(origins) > 1:
                candidates = [origins[-1], index]
            values = {value for i in candidates for value in self.tags.get(i, ())}
            if len(values) > 1:
                self.conflict = True
            elif values:
                self.attached[index] = values.pop()

    def resolve(self, name: str) -> str | None:
        if self.conflict:
            raise ValueError(f"conflicting @kind tags for {name}")
        indexes = [
            i
            for i in self.occurrences.get(name, ())
            if _classify_declaration_line(self.lines[i], name) is not None
        ]
        if not self.attached and len(self.tags) == 1 and indexes:
            tag = next(iter(self.tags))
            if tag < indexes[0] and any(
                not line.strip() for line in self.lines[tag + 1 : indexes[0]]
            ):
                raise ValueError(f"free-floating @kind tag for {name}")
        values = {self.attached[i] for i in indexes if i in self.attached}
        if len(values) > 1:
            raise ValueError(f"conflicting @kind tags for {name}")
        if "function" in values:
            from harness.domain.c_context import declaration_records

            rows = [row for row in declaration_records(self.text) if name in row.names]
            if (
                len(rows) != 1
                or rows[0].diagnostic
                or len(rows[0].declarators) != 1
                or rows[0].declarators[0].kind != "prototype"
            ):
                raise ValueError(
                    f"@kind function requires a unique prototype for {name}"
                )
        return next(iter(values), None)


_KINDS = InMemoryCache("domain.declaration_kinds", maxsize=32)


def parse_declaration_kind_tag(text: str, name: str) -> str | None:
    """Return the validated kind attached to a declaration in this exact text."""
    if len(text) > 256 * 1024:
        return DeclarationKinds(text).resolve(name)
    return _KINDS.get_or_load(text, lambda: DeclarationKinds(text)).resolve(name)


def parse_declaration_source_tag(text: str, name: str) -> int | None:
    """Return the @source address attached to `name`'s declaration, or None.

    Considers scalar/array declaration and definition starts, `#define name`,
    and function declarations/definitions. Initializers may span lines. Tags are
    accepted trailing on the declaration line or in the comment block directly above
    it (blank/comment lines only between tag and declaration; the nearest
    tag wins).
    """

    for match in re.finditer(rf"\b{re.escape(name)}\b", text):
        line_start = text.rfind("\n", 0, match.start()) + 1
        line_end = text.find("\n", match.end())
        line = text[line_start : line_end if line_end != -1 else len(text)]
        if _classify_declaration_line(line, name) is None:
            continue
        trailing = SOURCE_TAG_RE.search(line, match.end() - line_start)
        if trailing is not None:
            return int(trailing.group(1), 16)
        if ";" not in line[line.find(name) :]:
            # A declaration may be wrapped: the tag then trails its closing line,
            # which is where a multi-line extern in this repository carries it.
            rest = text[line_end if line_end != -1 else len(text) :]
            for follow in rest.splitlines()[:6]:
                if ";" in follow:
                    wrapped = SOURCE_TAG_RE.search(follow, follow.find(";"))
                    if wrapped is not None:
                        return int(wrapped.group(1), 16)
                    break
                if SOURCE_TAG_RE.search(follow):
                    return int(SOURCE_TAG_RE.search(follow).group(1), 16)
        tags: list[str] = []
        pos = line_start
        while pos > 0:
            prev_end = pos - 1
            prev_start = text.rfind("\n", 0, prev_end) + 1
            prev = text[prev_start:prev_end].strip()
            comment = (
                prev == ""
                or prev.startswith(("/*", "*", "//"))
                or (prev.endswith("*/") and "/*" not in prev)
            )
            if not comment:
                break
            tags = SOURCE_TAG_RE.findall(prev) + tags
            pos = prev_start
        if tags:
            return int(tags[-1], 16)
    return None


__all__ = [
    "BEHAVIOR_TAG_RE",
    "DECLARATION_KINDS",
    "KIND_TAG_RE",
    "MATCH_TAG_RE",
    "PREFIXED_RAW_NAME_RE",
    "RAW_SYMBOL_NAME_RE",
    "RESIDUAL_TAG_RE",
    "SOURCE_TAG_RE",
    "STATUS_TAG_RE",
    "parse_behavior_tag",
    "parse_declaration_kind_tag",
    "parse_declaration_source_tag",
    "lift_lifecycle",
    "parse_progress_tags",
    "parse_source_tag",
]
