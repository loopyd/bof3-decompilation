"""Unit tests for the self-contained clone generator (harness.match.clone)."""

from __future__ import annotations

import pytest

from harness.match.clone import (
    CloneUnsupported,
    byte_identity,
    generate_clone_source,
    parse_symbol_map,
    raw_spelling,
    wire_manifest_text,
    wire_splat_text,
    wire_symbols_text,
)

REPRESENTATIVE = """#include "bof3/bof3.h"

/* @source 0x801AAAAA
 * @behavior clears a shared work byte.
 */
extern u8 D_80143FC8[];
void helperThing(void);

void clearSharedWorkCells(void) {
  D_80143FC8[0] = 0;
  helperThing();
}
"""

SYMBOLS = {
    "clearSharedWorkCells": 0x801AAAAA,
    "D_80143FC8": 0x80143FC8,
    "helperThing": 0x80161FDC,
}
FUNCTIONS = frozenset({"clearSharedWorkCells", "helperThing"})


def _plan():
    return generate_clone_source(
        REPRESENTATIVE,
        clone_address=0x801F0A28,
        symbols=SYMBOLS,
        function_names=FUNCTIONS,
    )


def test_parse_symbol_map_reads_rows() -> None:
    assert parse_symbol_map("foo = 0x801F0A28;\nbar=0x80123456;\n") == {
        "foo": 0x801F0A28,
        "bar": 0x80123456,
    }


def test_parse_symbol_map_ignores_non_rows() -> None:
    assert parse_symbol_map("/* foo = 0x801F0A28; */\nnot a row\n") == {}


@pytest.mark.parametrize(
    ("is_function", "expected"),
    [(True, "func_80096AB0"), (False, "D_80096AB0")],
)
def test_raw_spelling_prefixes_by_kind(is_function: bool, expected: str) -> None:
    assert raw_spelling("whatever", 0x80096AB0, is_function=is_function) == expected


def test_byte_identity_requires_equal_size_and_bytes() -> None:
    assert byte_identity(b"\x01\x02", b"\x01\x02") is True
    assert byte_identity(b"\x01\x02", b"\x01\x03") is False
    assert byte_identity(b"\x01\x02", b"\x01\x02\x03") is False


def test_generate_clone_source_renames_and_speaks_raw_addresses() -> None:
    plan = _plan()
    assert plan.clone_name == "func_801F0A28"
    assert "@source 0x801F0A28" in plan.source_text
    assert "func_801F0A28(void)" in plan.source_text
    assert "func_80161FDC();" in plan.source_text
    assert "0x801AAAAA" not in plan.source_text
    assert ("helperThing", "func_80161FDC") in plan.rewrites


def test_generate_clone_source_honours_an_explicit_name() -> None:
    plan = generate_clone_source(
        REPRESENTATIVE,
        clone_address=0x801F0A28,
        clone_name="clearQueuedSlotBytes",
        symbols=SYMBOLS,
        function_names=FUNCTIONS,
    )
    assert plan.clone_name == "clearQueuedSlotBytes"
    assert "clearQueuedSlotBytes(void)" in plan.source_text


def test_generate_clone_source_declines_target_local_header() -> None:
    text = REPRESENTATIVE.replace(
        '#include "bof3/bof3.h"', '#include "bof3/ui/game00_internal.h"'
    )
    with pytest.raises(CloneUnsupported, match="target-local"):
        generate_clone_source(text, clone_address=0x801F0A28)


def test_generate_clone_source_declines_unresolved_external() -> None:
    text = REPRESENTATIVE.replace("helperThing();", "mysteryCall();")
    with pytest.raises(CloneUnsupported, match="unresolved external"):
        generate_clone_source(text, clone_address=0x801F0A28)


def test_generate_clone_source_requires_a_source_tag() -> None:
    with pytest.raises(CloneUnsupported, match="@source"):
        generate_clone_source("void f(void) {\n}\n", clone_address=0x801F0A28)


def test_generate_clone_source_rejects_a_non_identifier_name() -> None:
    with pytest.raises(CloneUnsupported, match="C identifier"):
        generate_clone_source(
            REPRESENTATIVE, clone_address=0x801F0A28, clone_name="1bad"
        )


def test_wire_splat_text_flips_asm_to_c_and_renames() -> None:
    text = "  - - 11304\n    - asm\n    - func_801D3828\n"
    assert wire_splat_text(text, 11304, "clearQueuedSlot") == (
        "  - - 11304\n    - c\n    - clearQueuedSlot\n"
    )


def test_wire_splat_text_requires_exactly_one_matching_row() -> None:
    with pytest.raises(CloneUnsupported, match="asm subsegment"):
        wire_splat_text("  - - 9\n    - asm\n    - func_9\n", 11304, "x")


def test_wire_symbols_text_renames_the_row() -> None:
    assert (
        wire_symbols_text(
            "func_801D3978 = 0x801D3978;\n", 0x801D3978, "clearQueuedSlot"
        )
        == "clearQueuedSlot = 0x801D3978;\n"
    )


def test_wire_symbols_text_requires_the_row() -> None:
    with pytest.raises(CloneUnsupported, match="map row"):
        wire_symbols_text("func_1 = 0x1;\n", 0x801D3978, "clearQueuedSlot")


def test_wire_manifest_text_prefers_a_nonempty_sources_list() -> None:
    text = 'sources = [\n    "a.c",\n]\nsupport_sources = [\n]\n'
    out = wire_manifest_text(text, "src/bof3/battle/x.c")
    assert out.startswith('sources = [\n    "src/bof3/battle/x.c",')


def test_wire_manifest_text_falls_back_to_support_sources() -> None:
    text = 'sources = []\nsupport_sources = [\n    "a.c",\n]\n'
    out = wire_manifest_text(text, "src/bof3/battle/x.c")
    assert "sources = []" in out
    assert 'support_sources = [\n    "src/bof3/battle/x.c",' in out


def test_wire_manifest_text_is_idempotent() -> None:
    text = 'support_sources = [\n    "src/bof3/battle/x.c",\n]\n'
    assert wire_manifest_text(text, "src/bof3/battle/x.c") == text


def test_wire_manifest_text_requires_a_source_list() -> None:
    with pytest.raises(CloneUnsupported, match="source list"):
        wire_manifest_text('id = "x"\n', "src/bof3/battle/x.c")


def test_apply_restores_every_wired_file_on_gate_failure(tmp_path, monkeypatch) -> None:
    """The keep-or-revert guarantee: a failed gate must leave the tree untouched."""

    import argparse
    import types

    import harness.commands.clone as cli
    from harness.match.clone import ClonePlan

    target = "emi/test/00"
    config = tmp_path / "config" / "targets" / target
    config.mkdir(parents=True)
    splat = config / "splat.yaml"
    symbols = config / "symbols.txt"
    manifest = config / "target.toml"
    splat.write_text("  - - 16\n    - asm\n    - func_80000010\n")
    symbols.write_text("func_80000010 = 0x80000010;\n")
    manifest.write_text('sources = []\nsupport_sources = [\n    "a.c",\n]\n')

    representative = tmp_path / "src" / "bof3" / "x" / "rep.c"
    representative.parent.mkdir(parents=True)
    representative.write_text("void rep(void) {\n}\n")

    class _Manifest:
        binary = "out/binaries/t.bin"
        load_address = 0x80000000

    plan = ClonePlan(
        source_text="void func_80000010(void) {\n}\n",
        clone_name="func_80000010",
        rewrites=(),
    )
    args = argparse.Namespace(
        selector=f"{target}@0x80000010",
        json=False,
        apply=True,
        name=None,
        source=str(representative),
        root=tmp_path,
        output=None,
    )
    monkeypatch.setattr(
        cli.subprocess,
        "run",
        lambda *a, **k: types.SimpleNamespace(returncode=1, stdout="DIFFER", stderr=""),
    )
    report: dict = {}
    assert (
        cli._apply(
            tmp_path,
            representative,
            target,
            _Manifest(),
            0x80000010,
            plan,
            report,
            args,
        )
        == 1
    )
    assert report["status"] == "reverted"
    assert splat.read_text() == "  - - 16\n    - asm\n    - func_80000010\n"
    assert symbols.read_text() == "func_80000010 = 0x80000010;\n"
    assert manifest.read_text() == 'sources = []\nsupport_sources = [\n    "a.c",\n]\n'
    assert not (representative.parent / "func_80000010.c").exists()


def test_apply_keeps_the_wiring_when_the_gate_passes(tmp_path, monkeypatch) -> None:
    import argparse
    import types

    import harness.commands.clone as cli
    from harness.match.clone import ClonePlan

    target = "emi/test/00"
    config = tmp_path / "config" / "targets" / target
    config.mkdir(parents=True)
    (config / "splat.yaml").write_text("  - - 16\n    - asm\n    - func_80000010\n")
    (config / "symbols.txt").write_text("func_80000010 = 0x80000010;\n")
    (config / "target.toml").write_text(
        'sources = []\nsupport_sources = [\n    "a.c",\n]\n'
    )
    representative = tmp_path / "src" / "bof3" / "x" / "rep.c"
    representative.parent.mkdir(parents=True)
    representative.write_text("void rep(void) {\n}\n")

    class _Manifest:
        binary = "out/binaries/t.bin"
        load_address = 0x80000000

    plan = ClonePlan(
        source_text="void func_80000010(void) {\n}\n",
        clone_name="func_80000010",
        rewrites=(),
    )
    args = argparse.Namespace(
        selector=f"{target}@0x80000010",
        json=False,
        apply=True,
        name=None,
        source=str(representative),
        root=tmp_path,
        output=None,
    )
    monkeypatch.setattr(
        cli.subprocess,
        "run",
        lambda *a, **k: types.SimpleNamespace(returncode=0, stdout="PASS", stderr=""),
    )
    report: dict = {}
    assert (
        cli._apply(
            tmp_path,
            representative,
            target,
            _Manifest(),
            0x80000010,
            plan,
            report,
            args,
        )
        == 0
    )
    assert report["status"] == "exact"
    assert "func_80000010 = 0x80000010;" in (config / "symbols.txt").read_text()
    assert (representative.parent / "func_80000010.c").is_file()
    assert "src/bof3/x/func_80000010.c" in (config / "target.toml").read_text()
