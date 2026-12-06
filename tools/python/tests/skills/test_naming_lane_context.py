from __future__ import annotations

import hashlib
import json
from pathlib import Path
import struct

import pytest

from harness.context.bof3_cleanup import parse_cleanup_request
from harness.context.naming import naming_lane_sections


TARGET = "emi/test/sample/00"
BASE = 0x80100000


def fixture(root: Path, *, bad_hash: bool = False) -> tuple[str, str]:
    config = root / "config/targets" / TARGET
    config.mkdir(parents=True)
    source = root / "src/unit.c"
    source.parent.mkdir()
    source.write_text(
        "/* @source 0x80100004 */\nvoid first(void) {}\n/* @source 0x8010000C */\nvoid second(void) {}\n"
    )
    binary = b"\x00" * 4 + struct.pack("<IIII", 0x03E00008, 0, 0x03E00008, 0)
    (root / "own.bin").write_bytes(binary)
    (config / "target.toml").write_text(f'''id = "{TARGET}"
source_dir = "src"
binary = "own.bin"
splat = "config/targets/{TARGET}/splat.yaml"
load_address = {BASE}
sources = ["src/unit.c"]
''')
    (config / "symbols.txt").write_text(
        "first = 0x80100004;\nfirstRole = first;\nsecond = 0x8010000C;\n"
    )
    digest = "0" * 40 if bad_hash else hashlib.sha1(binary).hexdigest()
    (config / "splat.yaml").write_text(f"""sha1: {digest}
segments:
  - [0, bin, header]
  - name: code
    type: code
    start: 4
    vram: {BASE + 4}
    subsegments:
      - [4, c, first]
      - [12, c, second]
  - [20]
""")
    return f"{TARGET}@0x80100004", f"{TARGET}@0x8010000C"


def facts(sections):
    return json.loads(sections[0].text)


def test_lane_route_and_packet_use_canonical_parsers_and_order(tmp_path):
    first, second = fixture(tmp_path)
    request = parse_cleanup_request(
        ("naming-lane", TARGET, second, first), root=tmp_path
    )
    assert request.selected_skill.name == "bof3-naming"
    assert len(request.selected_skill.direct_references) == 3
    packet = naming_lane_sections(tmp_path, TARGET, request.arguments)
    reverse = naming_lane_sections(tmp_path, TARGET, (first, second))
    assert packet == reverse
    data = facts(packet)
    assert [row["address"] for row in data["selectors"]] == ["0x80100004", "0x8010000C"]
    assert data["selectors"][0]["map_names"] == ["first", "firstRole"]
    assert data["selectors"][0]["name"] == "firstRole"
    assert data["selectors"][0]["original_span"]["little_endian_words"] == [
        "03E00008",
        "00000000",
    ]
    assert data["selectors"][1]["original_span"]["bytes"] == 8
    assert data["shape_pairs"][0]["comparisons"][0]["different_byte_offsets"] == []
    assert len(data["source_members"][0]["members"]) == 2
    assert data["gaps"] == []


@pytest.mark.parametrize(
    ("first_word", "second_word", "matches"),
    [
        (0x90420001, 0x90420003, True),
        (0x11000001, 0x11000002, False),
        (0x90420001, 0x90620001, False),
        (0x0C040000, 0x0C040100, True),
    ],
)
def test_packet_shape_uses_ordinal_comparator(
    tmp_path, first_word, second_word, matches
):
    selectors = fixture(tmp_path)
    binary = b"\x00" * 4 + struct.pack("<IIII", first_word, 0, second_word, 0)
    (tmp_path / "own.bin").write_bytes(binary)
    splat = tmp_path / "config/targets" / TARGET / "splat.yaml"
    lines = splat.read_text().splitlines()
    lines[0] = "sha1: " + hashlib.sha1(binary).hexdigest()
    splat.write_text("\n".join(lines) + "\n")
    data = facts(naming_lane_sections(tmp_path, TARGET, selectors))
    assert bool(data["shape_pairs"]) is matches
    assert (
        "another address in this target"
        in data["ordinal_check_contract"]["eligible_siblings"]
    )
    if matches:
        comparison = data["shape_pairs"][0]["comparisons"][0]
        assert comparison["same_shape"] is True
        assert comparison["different_words"] == [
            {"offset": 0, "anchor": f"{first_word:08X}", "member": f"{second_word:08X}"}
        ]


def test_naming_route_uses_installed_layout_parser_without_changing_other_profiles(
    monkeypatch,
):
    from harness.commands import agent

    commands = []
    monkeypatch.setattr(
        agent, "exec_tool", lambda executable, args: commands.append(args)
    )
    agent.main(["cleanup", "naming-lane", TARGET, f"{TARGET}@0x80100004"])
    agent.main(["worker"])
    assert commands[0][:2] == ["-m", "harness.commands.agent_context"]
    assert commands[1][:3] == ["-S", "-m", "harness.commands.agent_context"]


def test_packet_rejects_payload_identity_mismatch(tmp_path):
    selectors = fixture(tmp_path, bad_hash=True)
    with pytest.raises(ValueError, match="SHA-1"):
        naming_lane_sections(tmp_path, TARGET, selectors)


def test_packet_rejects_malformed_map_instead_of_dropping_it(tmp_path):
    selectors = fixture(tmp_path)
    path = tmp_path / "config/targets" / TARGET / "symbols.txt"
    path.write_text("this is not a symbol row\n")
    with pytest.raises(ValueError):
        naming_lane_sections(tmp_path, TARGET, selectors)


@pytest.mark.parametrize(
    "tokens, message",
    [
        (
            ("naming-lane", TARGET, "80100004"),
            "naming-lane requires one target-qualified selector",
        ),
        (
            ("naming-lane", TARGET, "emi/test/other/00@0x80100004"),
            "target does not match",
        ),
        (
            ("naming-lane", TARGET, f"{TARGET}@0x80100004", f"{TARGET}@0x80100004"),
            "unique",
        ),
    ],
)
def test_lane_route_rejects_bad_scope(tmp_path, tokens, message):
    fixture(tmp_path)
    with pytest.raises(ValueError, match=message):
        parse_cleanup_request(tokens, root=tmp_path)


def test_packet_rejects_claims_outside_repository(tmp_path):
    selectors = fixture(tmp_path)
    path = tmp_path / "config/targets" / TARGET / "target.toml"
    path.write_text(
        path.read_text().replace('binary = "own.bin"', 'binary = "../foreign.bin"')
    )
    with pytest.raises(ValueError, match="leaves repository"):
        naming_lane_sections(tmp_path, TARGET, selectors)


def test_explicit_canonical_lead_resolves_source_without_reading_its_payload(tmp_path):
    selectors = fixture(tmp_path)
    foreign = tmp_path / "config/targets/emi/test/lead/00"
    foreign.mkdir(parents=True)
    (foreign / "target.toml").write_text("""id = "emi/test/lead/00"
source_dir = "src"
binary = "forbidden.bin"
splat = "unused.yaml"
load_address = 2148532224
sources = ["src/lead.c"]
""")
    (foreign / "symbols.txt").write_text("canonicalRole = 0x80100004;\n")
    (tmp_path / "src/lead.c").write_text(
        "/* @source 0x80100004 */\nvoid canonicalRole(void) {}\n"
    )
    # A directory would fail read_bytes: the lead route must never open it.
    (tmp_path / "forbidden.bin").mkdir()
    request = parse_cleanup_request(
        ("naming-lane", TARGET, selectors[0], "--lead", "emi/test/lead/00@0x80100004"),
        root=tmp_path,
    )
    packet = naming_lane_sections(
        tmp_path, TARGET, request.arguments, leads=request.leads
    )
    data = facts(packet)
    assert data["canonical_source_leads"][0]["map_names"] == ["canonicalRole"]
    assert data["canonical_source_leads"][0]["sources"][0]["path"] == "src/lead.c"
    assert any("void canonicalRole(void)" in section.text for section in packet)
    assert not data["gaps"]


@pytest.mark.parametrize("map_contents", [None, "not a valid map row\n"])
def test_unavailable_canonical_map_is_a_gap_not_a_packet_failure(
    tmp_path, map_contents
):
    selectors = fixture(tmp_path)
    foreign = tmp_path / "config/targets/emi/test/lead/00"
    foreign.mkdir(parents=True)
    (foreign / "target.toml").write_text(f"""id = "emi/test/lead/00"
source_dir = "src"
binary = "forbidden.bin"
splat = "unused.yaml"
load_address = {BASE}
sources = []
""")
    if map_contents is not None:
        (foreign / "symbols.txt").write_text(map_contents)
    packet = facts(
        naming_lane_sections(
            tmp_path, TARGET, selectors, leads=("emi/test/lead/00@0x80100004",)
        )
    )
    assert packet["canonical_source_leads"] == []
    assert any(
        "canonical lead map unavailable or invalid" in gap for gap in packet["gaps"]
    )
    assert len(packet["selectors"]) == 2


def test_missing_payload_is_reported_without_native_or_foreign_fallback(tmp_path):
    selectors = fixture(tmp_path)
    (tmp_path / "own.bin").unlink()
    packet = facts(naming_lane_sections(tmp_path, TARGET, selectors))
    assert packet["payload"] == {"path": "own.bin", "available": False}
    assert any("own payload unavailable" in gap for gap in packet["gaps"])
    assert all("original_span" not in row for row in packet["selectors"])
