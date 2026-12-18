from __future__ import annotations

import json
import struct
from pathlib import Path

from harness.build.prelude import STDINT_PRELUDE
from harness.commands import analysis_machinecode, build_object, build_prelude


def _relocatable_object() -> bytes:
    shstr = b"\0.text\0.symtab\0.strtab\0.shstrtab\0"
    strtab = b"\0main\0"
    text = struct.pack("<II", 0x03E00008, 0)
    symtab = struct.pack("<IIIBBH", 0, 0, 0, 0, 0, 0) + struct.pack(
        "<IIIBBH", 1, 0, 8, 0x12, 0, 1
    )
    offset = 52
    text_off = offset
    offset += len(text)
    sym_off = offset
    offset += len(symtab)
    str_off = offset
    offset += len(strtab)
    shstr_off = offset
    offset += len(shstr)
    shoff = (offset + 3) & ~3
    padding = b"\0" * (shoff - offset)

    def section(
        name, kind, flags, address, file_offset, size, link, info, align, size_entry
    ):
        return struct.pack(
            "<IIIIIIIIII",
            name,
            kind,
            flags,
            address,
            file_offset,
            size,
            link,
            info,
            align,
            size_entry,
        )

    sections = [
        section(0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        section(1, 1, 6, 0, text_off, len(text), 0, 0, 4, 0),
        section(7, 2, 0, 0, sym_off, len(symtab), 3, 1, 4, 16),
        section(15, 3, 0, 0, str_off, len(strtab), 0, 0, 1, 0),
        section(23, 3, 0, 0, shstr_off, len(shstr), 0, 0, 1, 0),
    ]
    header = struct.pack(
        "<16sHHIIIIIHHHHHH",
        b"\x7fELF\x01\x01\x01\x00" + b"\0" * 8,
        1,
        8,
        1,
        0,
        0,
        shoff,
        0,
        52,
        0,
        0,
        40,
        len(sections),
        4,
    )
    return header + text + symtab + strtab + shstr + padding + b"".join(sections)


def test_build_prelude_emits_and_stages(tmp_path: Path, capsys) -> None:
    target = tmp_path / "include" / "stdint.h"
    assert build_prelude.main(["--output", str(target), "--json"]) == 0
    payload = json.loads(capsys.readouterr().out)
    assert payload["path"] == "include/stdint.h"
    assert payload["role"] == "prelude"
    assert payload["bytes"] == len(STDINT_PRELUDE)
    assert payload["text"].encode() == STDINT_PRELUDE
    assert target.read_bytes() == STDINT_PRELUDE


def test_build_object_inspects_extracts_and_refuses(tmp_path: Path, capsys) -> None:
    old = tmp_path / "unit.o"
    old.write_bytes(_relocatable_object())
    assert build_object.main([str(old), "main", "--mode", "inspect", "--json"]) == 0
    inspected = json.loads(capsys.readouterr().out)
    assert inspected["entry_defined"] is True
    assert inspected["entry_section"] == ".text"
    assert inspected["emitted_symbols"] == ["main"]

    assert build_object.main([str(old), "main", "--mode", "extract", "--json"]) == 0
    extracted = json.loads(capsys.readouterr().out)
    assert extracted["data"] == "0800e00300000000"
    assert extracted["relocations"] == []

    assert build_object.main([str(old), "main", "--mode", "sections", "--json"]) == 0
    sections = json.loads(capsys.readouterr().out)
    assert [item["index"] for item in sections] == [0, 1, 2, 3, 4]

    assert build_object.main([str(old), "main", "--mode", "image", "--json"]) == 0
    image = json.loads(capsys.readouterr().out)
    assert image["layout"]["entry"] == 0
    assert len(image["sections"]) == 5

    assert build_object.main([str(old), "missing", "--json"]) == 2


def test_analysis_machinecode_derives_leaf_facts(tmp_path: Path, capsys) -> None:
    empty = tmp_path / "empty.bin"
    empty.write_bytes(struct.pack("<II", 0x03E00008, 0))
    assert (
        analysis_machinecode.main(
            [
                str(empty),
                "--address",
                "0x80010000",
                "--length",
                "8",
                "--kind",
                "empty-return",
                "--json",
            ]
        )
        == 0
    )
    payload = json.loads(capsys.readouterr().out)
    leaf = payload["empty-return"]["leaf"]
    assert leaf["return_pc"] == 0x80010000
    assert leaf["delay_pc"] == 0x80010004

    zero = tmp_path / "zero.bin"
    zero.write_bytes(struct.pack("<II", 0x03E00008, 0x24020000))
    assert (
        analysis_machinecode.main(
            [
                str(zero),
                "--address",
                "0x80020000",
                "--length",
                "8",
                "--kind",
                "zero-return",
                "--json",
            ]
        )
        == 0
    )
    payload = json.loads(capsys.readouterr().out)
    assert payload["zero-return"]["leaf"]["final_constant"] == 0

    assert (
        analysis_machinecode.main(
            [
                str(empty),
                "--address",
                "0x80010000",
                "--length",
                "7",
                "--kind",
                "all",
            ]
        )
        == 0
    )
    text = capsys.readouterr().out
    assert "empty-return:" in text and "zero-return:" in text

    assert (
        analysis_machinecode.main(
            [
                str(empty),
                "--address",
                "0x80010000",
                "--length",
                "9",
            ]
        )
        == 2
    )
