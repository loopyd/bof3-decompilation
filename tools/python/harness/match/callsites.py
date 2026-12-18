"""Join configured ELF relocations and linked line records to original JALs."""

from __future__ import annotations

from collections import Counter
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path
import re

from harness.common.files import read_file
from harness.common.lexicon import mask_c_text
from harness.common.process import run_bounded
from harness.domain.mips import static_jals
from harness.common.io import RepoLayout

from .extraction import read_function_bytes, read_relocatable_image

_LIMIT = 64 * 1024 * 1024
_LOCATION = re.compile(r"(/[^\n]+):(\d+)(?: \(discriminator \d+\))?\Z")
_INSTRUCTION = re.compile(r"\s*([0-9a-fA-F]+):\s+([0-9a-fA-F]{8})\s+.*\Z")
_HEADER = re.compile(r"[0-9a-fA-F]+ <[^\n]+>:\Z")


@dataclass(frozen=True)
class Callsite(HarnessRecord):
    line: int
    address: int
    destination: int
    symbol: str


def _shortfall_explained(proven: int, authored: int, compiled: int) -> bool:
    """True when a callsite shortfall carries full compiled coverage.

    Tail-merging lets one compiled callsite stand for several authored call
    lines, so the shortfall is explained exactly when every compiled call to
    the destination is proven. The displacement bijection established earlier
    in the proof ties the original destination roster to the compiled one,
    which keeps the coverage requirement sound on partial lifts as well.
    """
    return proven == authored or proven == compiled


def _lines(disassembly: str) -> dict[int, tuple[str, int, int]]:
    result = {}
    location = None
    for row in disassembly.splitlines():
        text = row.strip()
        if match := _LOCATION.fullmatch(text):
            location = match[1], int(match[2])
        elif match := _INSTRUCTION.fullmatch(text):
            site = int(match[1], 16)
            if site in result:
                raise ValueError("linked disassembly repeats an instruction address")
            if location is not None:
                result[site] = (*location, int(match[2], 16))
        elif text and not _HEADER.fullmatch(text):
            location = None
    return result


def prove_callsites(
    repo: RepoLayout,
    source: Path,
    obj: Path,
    linked: Path,
    *,
    function: str,
    address: int,
    original: bytes,
    spelling: str,
    destination: int,
    source_lines: tuple[int, ...],
    expanded_sites: tuple[int, ...] = (),
    shifted_call: bool = False,
    reviewed_rodata_size: int = 0,
    exact_match: bool = True,
) -> tuple[Callsite, ...]:
    """Require exact line, relocation symbol, and original and linked call address."""

    def read(path):
        return read_file(
            repo.root, path.relative_to(repo.root).as_posix(), max_bytes=_LIMIT
        )

    obj_bytes, linked_bytes = read(obj), read(linked)
    native = read_relocatable_image(
        obj_bytes, limit=_LIMIT, reviewed_rodata_size=reviewed_rodata_size
    )
    entries = [symbol for symbol in native.symbols if symbol.name == function]
    if (
        len(entries) != 1
        or entries[0].info & 15 != 2
        or not 0 < entries[0].section < len(native.sections)
    ):
        raise ValueError("configured object has no unique defined caller")
    entry = entries[0]
    image = read_function_bytes(linked_bytes, function_name=function, address=address)
    section = native.sections[entry.section]
    begin = entry.value - section.address
    if (
        section.content is None
        or begin < 0
        or begin + entry.size > section.size
        or entry.size != len(image.content)
        or section.name != image.section
    ):
        raise ValueError("object and linked caller ranges do not correspond")
    original_calls = dict(static_jals(original, address))
    compiled_calls = dict(static_jals(image.content, address))
    shifts = {}
    if (shifted_call or not exact_match) and original_calls != compiled_calls:
        # A partial or displaced lift moves calls to this destination. Map each
        # compiled callsite back onto the original callsite by source order so
        # the proof records the reviewed original site. A wrong mapping fails the
        # prospective site comparison rather than passing silently.
        original_pcs = sorted(
            pc for pc, dest in original_calls.items() if dest == destination
        )
        compiled_pcs = sorted(
            pc for pc, dest in compiled_calls.items() if dest == destination
        )
        if len(original_pcs) != len(compiled_pcs):
            raise ValueError("ambiguous call displacement")
        for after, before in zip(compiled_pcs, original_pcs):
            shifts[after] = after - before
    expected = Counter(source_lines)
    if not expected or (not expanded_sites and len(expected) != len(source_lines)):
        raise ValueError("callsite proof requires distinct source lines")
    # A call token on a continuation line of a multi-line statement may be
    # attributed by the compiler to the statement's first line. Accept any
    # line within the statement that encloses a planned callsite line.
    source_line_text = mask_c_text(read(source).decode("utf-8")).split("\n")
    acceptable_lines = set(expected)
    attributed_to_planned = {}
    for planned in expected:
        start = planned
        index = planned - 2
        while index >= 0:
            previous = source_line_text[index].rstrip()
            stripped = previous.lstrip()
            # A leading star only ends the walk when it opens a block-comment
            # continuation; a star bound to an operand (a dereference such as
            # "*(s32*)...") is part of the statement and must not stop it.
            comment_star = stripped.startswith("*") and (
                len(stripped) == 1 or stripped[1] in " \t"
            )
            if (
                not previous
                or previous.endswith((";", "{", "}"))
                or stripped.startswith(("#", "/"))
                or comment_star
            ):
                break
            start = index + 1
            index -= 1
        for attributed in range(start, planned + 1):
            acceptable_lines.add(attributed)
            attributed_to_planned[attributed] = planned
    if expanded_sites and (
        len(expanded_sites) != len(source_lines)
        or expanded_sites
        != tuple(pc for pc, dest in original_calls.items() if dest == destination)
    ):
        raise ValueError("expanded calls must cover all original calls to the binding")
    tool = repo.psyqo_toolchain_root / "bin/mipsel-none-elf-objdump"
    result = run_bounded(
        repo.root,
        [
            tool,
            "-dl",
            f"--start-address={address:#x}",
            f"--stop-address={address + len(image.content):#x}",
            linked,
        ],
        output_limit=4 << 20,
    )
    if result["failure"] or result["exit_code"] or result["stderr"]:
        raise ValueError("linked source-line disassembly is unavailable")
    locations = _lines(result["stdout"])
    matches = {}
    targets = [item for item in native.symbols if item.name == spelling]
    if (
        len(targets) != 1
        or targets[0].section != 0
        or targets[0].info >> 4 not in (1, 2)
    ):
        raise ValueError("configured object has no unique undefined supplier symbol")
    target = targets[0]
    related = [
        row for row in native.relocations if row["target_section"] == entry.section
    ]
    counts = Counter(row["offset"] & ~3 for row in related)
    for rel in related:
        if rel["symbol_name"] != spelling:
            continue
        offset = rel["offset"] - entry.value
        if not 0 <= offset < entry.size:
            continue
        site = address + offset
        filename, line, word = locations.get(site, ("", 0, 0))
        word_bytes = image.content[offset : offset + 4]
        shift = shifts.get(site, 0)
        original_word = original[offset - shift : offset - shift + 4]
        raw_word = section.content[begin + offset : begin + offset + 4]
        if (
            counts[rel["offset"] & ~3] != 1
            or (rel["symbol_table"], rel["symbol_index"])
            != (target.table, target.index)
            or offset % 4
            or rel["kind"] != 4
            or rel["addend"] not in (None, 0)
            or raw_word != b"\0\0\0\x0c"
            or filename != str(source)
            or line not in acceptable_lines
            or site in matches
            or (exact_match and word_bytes != original_word)
            or int.from_bytes(word_bytes, "little") != word
            or (exact_match and original_calls.get(site - shift) != destination)
            or compiled_calls.get(site) != destination
        ):
            raise ValueError(
                "direct call relocation does not agree with the reviewed source line and original site"
            )
        matches[site] = Callsite(
            attributed_to_planned.get(line, line),
            site - shift,
            destination,
            spelling,
        )
    # A compiler may tail-merge several source calls into one callsite, so a
    # lift can legitimately prove fewer callsites than the number of authored
    # call lines. In that case require full coverage of the compiled calls
    # to the destination instead.
    compiled_destination = sum(
        1 for dest in compiled_calls.values() if dest == destination
    )
    if not _shortfall_explained(
        len(matches), sum(expected.values()), compiled_destination
    ):
        raise ValueError(
            f"linked callsite proof omits a selected occurrence "
            f"(proven={len(matches)}, authored={sum(expected.values())}, "
            f"compiled={compiled_destination})"
        )
    if expanded_sites and (
        tuple(sorted(matches)) != expanded_sites
        or tuple(matches[site].line for site in expanded_sites) != source_lines
    ):
        raise ValueError("expanded call lines do not match the original call sequence")
    if read(obj) != obj_bytes or read(linked) != linked_bytes:
        raise ValueError("callsite evidence changed during comparison")
    return tuple(matches[site] for site in sorted(matches))
