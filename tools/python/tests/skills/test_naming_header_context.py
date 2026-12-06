from __future__ import annotations

import hashlib
from pathlib import Path

import pytest

from harness.context import headers


def put(root: Path, relative: str, content: str | bytes) -> Path:
    path = root / relative
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(content.encode() if isinstance(content, str) else content)
    return path


def render(root: Path, source: str, declared: tuple[str, ...] = ()):
    sections, pins, gaps = headers.header_sections(
        root, {"src/unit.c": source}, declared
    )
    return "\n".join(section.text for section in sections), pins, gaps


def test_relative_and_angle_includes_follow_dependencies_once_with_cycles(tmp_path):
    put(tmp_path, "src/own.h", "#include <parts/value.h>\n#define APPLY(x) VALUE(x)\n")
    put(tmp_path, "include/own.h", "#define APPLY(x) wrongHeader\n")
    put(
        tmp_path,
        "include/parts/value.h",
        '#include "cycle.h"\n#define VALUE(x) ((x) + 3)\n',
    )
    put(tmp_path, "include/parts/cycle.h", '#include "value.h"\n')

    text, pins, gaps = render(
        tmp_path, '#include "own.h"\nint f(void) { return APPLY(2); }'
    )

    assert "#define APPLY(x) VALUE(x)" in text
    assert "#define VALUE(x) ((x) + 3)" in text
    assert "wrongHeader" not in text
    assert len(pins) == 3
    assert len({pin["path"] for pin in pins}) == 3
    assert gaps == []


def test_multiline_macros_close_dependencies_but_not_parameter_names(tmp_path):
    put(
        tmp_path,
        "include/arbitrary.h",
        """#define UNUSED(x) hiddenName
#define parameter 999
#define OFFSET 7
#define LEAF(x) ((x) + OFFSET)
#define WRAP(parameter) \\
    LEAF(parameter)
extern unsigned value;
""",
    )
    text, _, gaps = render(
        tmp_path, '#include "arbitrary.h"\nint f(void) { return WRAP(value); }'
    )

    assert "#define WRAP(parameter) \\\n    LEAF(parameter)" in text
    assert "#define LEAF(x) ((x) + OFFSET)" in text
    assert "#define OFFSET 7" in text
    assert "extern unsigned value;" in text
    assert "#define parameter" not in text
    assert "UNUSED" not in text
    assert gaps == []


def test_conditional_alternatives_are_kept_with_condition_dependencies(tmp_path):
    put(
        tmp_path,
        "include/variants.h",
        """#define FEATURE 1
#if FEATURE
#define CHOOSE(x) ((x) + 1)
#else
#define CHOOSE(x) ((x) + 2)
#endif
""",
    )
    text, _, gaps = render(
        tmp_path, '#include "variants.h"\nint f(void) { return CHOOSE(0); }'
    )

    assert "#define CHOOSE(x) ((x) + 1)" in text
    assert "#define CHOOSE(x) ((x) + 2)" in text
    assert "condition: FEATURE" in text
    assert "condition: else" in text
    assert "#define FEATURE 1" in text
    assert gaps == []


def test_multiline_typedef_struct_and_function_pointer_declarations(tmp_path):
    put(
        tmp_path,
        "include/types.h",
        """typedef unsigned short Count;
typedef struct Record {
    Count count;
} Record;
extern Record
    activeRecord;
extern Count (*callback)(
    Record *record);
extern int unusedObject;
""",
    )
    text, _, gaps = render(
        tmp_path,
        '#include "types.h"\nCount f(void) { return callback(&activeRecord); }',
    )

    assert "typedef unsigned short Count;" in text
    assert "typedef struct Record" in text
    assert "Count count;" in text
    assert "extern Record activeRecord;" in text
    assert "extern Count (*callback)( Record *record);" in text
    assert "unusedObject" not in text
    assert gaps == []


def test_comment_and_literal_mentions_do_not_select_macro_or_declaration(tmp_path):
    put(
        tmp_path,
        "include/notes.h",
        "#define COMMENT_ONLY 7\nextern int literalOnly;\nextern int actual;\n",
    )
    text, _, gaps = render(
        tmp_path,
        """#include "notes.h"
/* COMMENT_ONLY */
const char *s = "literalOnly";
int f(void) { return actual; }
""",
    )
    assert "extern int actual;" in text
    assert "COMMENT_ONLY" not in text
    assert "literalOnly" not in text
    assert gaps == []


def test_variadic_token_pasting_and_stringification_keep_original_body(tmp_path):
    put(
        tmp_path,
        "include/operators.h",
        """#define LABEL(x) #x
#define JOIN(a, b) a ## b
#define EMIT(value, ...) JOIN(output, value)(__VA_ARGS__, LABEL(value))
""",
    )
    text, _, gaps = render(
        tmp_path, '#include "operators.h"\nvoid f(void) { EMIT(Item, 1, 2); }'
    )
    assert "#define LABEL(x) #x" in text
    assert "#define JOIN(a, b) a ## b" in text
    assert (
        "#define EMIT(value, ...) JOIN(output, value)(__VA_ARGS__, LABEL(value))"
        in text
    )
    assert gaps == []


def test_commented_includes_are_ignored_and_spliced_include_is_followed(tmp_path):
    put(tmp_path, "include/real.h", "extern int actual;\n")
    source = '/* #include "missing.h" */\n#include \\\n "real.h"\nint f(void) { return actual; }'
    text, pins, gaps = render(tmp_path, source)
    assert "extern int actual;" in text
    assert [pin["path"] for pin in pins] == ["include/real.h"]
    assert gaps == []


def test_macro_dependency_cycle_terminates(tmp_path):
    put(tmp_path, "include/cyclic.h", "#define FIRST SECOND\n#define SECOND FIRST\n")
    text, _, gaps = render(
        tmp_path, '#include "cyclic.h"\nint f(void) { return FIRST; }'
    )
    assert text.count("#define FIRST") == text.count("#define SECOND") == 1
    assert gaps == []


def test_missing_local_and_declared_headers_are_explicit_gaps(tmp_path):
    _, _, gaps = render(
        tmp_path, '#include "missing.h"\n#include <stdio.h>\n', ("include/absent.h",)
    )
    assert any("missing declared header: include/absent.h" in gap for gap in gaps)
    assert any("unresolved local include" in gap and "missing.h" in gap for gap in gaps)
    assert not any("stdio.h" in gap for gap in gaps)


def test_nonliteral_include_does_not_claim_closed_context(tmp_path):
    _, _, gaps = render(tmp_path, '#define HEADER "unknown.h"\n#include HEADER\n')
    assert any("nonliteral" in gap for gap in gaps)


def test_header_symlink_cannot_read_outside_repository(tmp_path):
    root = tmp_path / "repo"
    root.mkdir()
    outside = put(tmp_path, "outside.h", "extern int forbidden;\n")
    link = root / "include/escape.h"
    link.parent.mkdir()
    link.symlink_to(outside)
    text, pins, gaps = render(
        root, '#include "escape.h"\nint f(void) { return forbidden; }'
    )
    assert "forbidden" not in text
    assert not pins
    assert any("escape.h" in gap for gap in gaps)


@pytest.mark.parametrize(
    "limit", ["_MAX_FILES", "_MAX_FILE_BYTES", "_MAX_TOTAL_BYTES", "_MAX_EMITTED_BYTES"]
)
def test_limits_report_gaps_without_claiming_complete_context(
    tmp_path, monkeypatch, limit
):
    put(tmp_path, "include/first.h", '#include "second.h"\nextern int firstValue;\n')
    put(tmp_path, "include/second.h", "extern int secondValue;\n")
    monkeypatch.setattr(headers, limit, 1)
    _, _, gaps = render(
        tmp_path, '#include "first.h"\nint f(void) { return firstValue + secondValue; }'
    )
    assert any("limit" in gap for gap in gaps)


def test_declared_header_and_crlf_bytes_are_pinned_without_filename_exceptions(
    tmp_path,
):
    raw = b"#define CUSTOM(value) \\\r\n    ((value) + 1)\r\nextern int actual;\r\n"
    put(tmp_path, "include/renamed-special.h", raw)
    text, pins, gaps = render(
        tmp_path,
        "int f(void) { return CUSTOM(actual); }",
        ("include/renamed-special.h",),
    )
    assert "#define CUSTOM(value) \\\r\n    ((value) + 1)\r\n" in text
    assert pins == [
        {"path": "include/renamed-special.h", "sha256": hashlib.sha256(raw).hexdigest()}
    ]
    assert gaps == []


@pytest.mark.parametrize(
    "bad_contents", [b"x" * 256001, b"\xff\xfe", b"#include NONLITERAL\n"]
)
def test_bad_dependency_does_not_hide_independent_sibling(tmp_path, bad_contents):
    put(tmp_path, "include/bad.h", bad_contents)
    put(tmp_path, "include/good.h", "extern int useful;\n")
    text, pins, gaps = render(
        tmp_path, '#include "good.h"\n#include "bad.h"\nint f(void) { return useful; }'
    )
    assert "extern int useful;" in text
    assert [pin["path"] for pin in pins] == ["include/good.h"]
    assert gaps


def test_absolute_declared_header_outside_repository_is_a_gap(tmp_path):
    root = tmp_path / "repo"
    root.mkdir()
    outside = put(tmp_path, "outside.h", "extern int forbidden;\n")
    text, pins, gaps = render(
        root, "int f(void) { return forbidden; }", (str(outside),)
    )
    assert text == "" and pins == []
    assert any("leaves repository" in gap for gap in gaps)


def test_invalid_header_encoding_is_a_gap(tmp_path):
    put(tmp_path, "include/bad.h", b"\xff\xfe")
    text, pins, gaps = render(tmp_path, '#include "bad.h"\n')
    assert text == "" and pins == []
    assert any("decode" in gap for gap in gaps)
