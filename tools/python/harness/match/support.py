"""Native comparison for unannotated support units with reviewed placements."""

from __future__ import annotations

import hashlib
from pathlib import Path

from harness.common.files import read_file
from harness.domain.layout import parse_splat_text
from harness.domain.psx import is_psx_exe, payload_for, validate_psx_header
from harness.domain.symbols import load_target_bindings, resolve_address_symbol
from harness.common.io import RepoLayout

from ._asm_link import link_object_at_address
from .extraction import read_function_bytes, read_linked_image, read_relocatable_image

_LIMIT = 64 << 20
_ABSOLUTE = 0xFFF1
_METADATA = {".reginfo", ".MIPS.abiflags"}
_DATA = {"data", "rodata", "rdata", "sdata", "bss", "sbss"}


def runtime_imports(obj, section_indices: set[int], *, ranges=None) -> set[str]:
    """Find imported symbols referenced by relocations in compared runtime bytes."""
    imported = {
        (symbol.table, symbol.index): symbol.name
        for symbol in obj.symbols
        if symbol.name and symbol.section == 0 and symbol.info >> 4 in (1, 2)
    }
    return {
        imported[(row["symbol_table"], row["symbol_index"])]
        for row in obj.relocations
        if row["kind"]
        and row["target_section"] in section_indices
        and (
            ranges is None
            or (
                row["kind"] in {2, 4, 5, 6, 7}
                and row["offset"] % 4 == 0
                and any(
                    start <= row["offset"] and row["offset"] + 4 <= end
                    for start, end in ranges[row["target_section"]]
                )
            )
        )
        and (row["symbol_table"], row["symbol_index"]) in imported
    }


def capture_authored_imports(
    root: Path,
    obj_path: Path,
    linked_path: Path,
    bindings,
    *,
    function,
    address,
    current_sha256,
    data_sections,
    partial_table=None,
) -> tuple[dict[str, int], bytes]:
    """Return the relocation bindings and the verified function bytes they describe."""

    def read(path):
        return read_file(root, path.relative_to(root).as_posix(), max_bytes=_LIMIT)

    rodata = data_sections.get(".rodata")
    obj = read_relocatable_image(
        read(obj_path),
        limit=_LIMIT,
        reviewed_rodata_size=partial_table["size"]
        if partial_table
        else len(rodata["original"])
        if rodata
        else 0,
    )
    linked_raw = read(linked_path)
    linked = read_linked_image(linked_raw, limit=_LIMIT)
    image = read_function_bytes(linked_raw, function_name=function, address=address)
    if hashlib.sha256(image.content).hexdigest() != current_sha256:
        raise ValueError("authored function image changed before relocation proof")
    entries = [row for row in obj.symbols if row.name == function]
    if len(entries) != 1 or not 0 < entries[0].section < len(obj.sections):
        raise ValueError("authored relocation proof has no unique object function")
    entry = entries[0]
    section = obj.sections[entry.section]
    start = entry.value - section.address
    if (
        entry.info & 15 != 2
        or section.name != image.section
        or not section.flags & 4
        or entry.size != len(image.content)
        or start < 0
        or start + entry.size > section.size
        or start != address - image.section_address
    ):
        raise ValueError(
            "authored object function range differs from the linked comparison"
        )
    ranges = {section.index: [(entry.value, entry.value + entry.size)]}
    if partial_table:
        if data_sections:
            raise ValueError("partial table conflicts with reviewed placements")
        data_sections = {".rodata": partial_table}
    for name, data in data_sections.items():
        before = [row for row in obj.sections if row.name == name]
        after = [row for row in linked.sections if row.name == name]
        if (
            len(before) != 1
            or len(after) != 1
            or before[0].size != after[0].size
            or after[0].address != data["address"]
            or (not partial_table and after[0].content != data["original"])
            or (
                partial_table
                and (
                    after[0].size != data["size"]
                    or not after[0].content
                    or hashlib.sha256(after[0].content).hexdigest() != data["sha256"]
                )
            )
        ):
            raise ValueError(
                f"authored relocation data range differs from reviewed bytes: {name}"
            )
        table = before[0]
        if (
            partial_table
            or name == ".rodata"
            and table.alignment == 8
            and table.file_offset is not None
            and table.file_offset % 8
        ):
            # Every word must be a local text relocation whose linked value
            # agrees with the compiler addend. Partial tables also require
            # equal linked addresses and hashes across the paired images.
            offsets = []
            for rel in obj.relocations:
                if rel["target_section"] != table.index:
                    continue
                offset = rel["offset"]
                target = next(
                    s
                    for s in obj.symbols
                    if s.table == rel["symbol_table"] and s.index == rel["symbol_index"]
                )
                addend = int.from_bytes(table.content[offset : offset + 4], "little")
                linked_word = int.from_bytes(
                    after[0].content[offset : offset + 4], "little"
                )
                if (
                    rel["kind"] != 2
                    or rel["addend"] is not None
                    or target.section != section.index
                    or target.info != 3
                    or target.value != 0
                    or addend % 4
                    or not start <= addend < start + entry.size
                    or linked_word != image.section_address + addend
                ):
                    raise ValueError("unverified local jump table relocation")
                offsets.append(offset)
            if (
                after[0].address % 8
                or len(offsets) * 4 != table.size
                or any(offset != i * 4 for i, offset in enumerate(sorted(offsets)))
            ):
                raise ValueError("incomplete or misaligned linked jump table")
        ranges[before[0].index] = [
            (before[0].address, before[0].address + before[0].size)
        ]
    result = {}
    for name in runtime_imports(obj, set(ranges), ranges=ranges):
        expected = bindings.get(name)
        encoded = resolve_address_symbol(name)
        if expected is None and encoded is None:
            raise ValueError(
                f"authored runtime relocation lacks a reviewed binding: {name}"
            )
        if expected is not None and encoded is not None and expected != encoded:
            raise ValueError(
                f"authored encoded address contradicts its reviewed binding: {name}"
            )
        address = expected if expected is not None else encoded
        matches = [row for row in linked.symbols if row.name == name]
        if (
            len(matches) != 1
            or matches[0].section != _ABSOLUTE
            or matches[0].value != address
        ):
            raise ValueError(f"authored linked runtime binding differs: {name}")
        result[name] = address
    return result, image.content


def capture_support_image(
    repo: RepoLayout,
    manifest,
    object_path: Path,
    read_input,
    *,
    unreviewed_storage: bool = False,
    manifests=None,
) -> dict:
    """Resolve every allocated section through unique target-owned symbol anchors.

    A proposed-identity unit in unreviewed storage anchors its sections and
    imports through reviewed bindings only: it carries no original bytes, so
    the placed-image link and byte comparison are skipped, and imports that
    lack a reviewed binding in this target are recorded as unreviewed.
    """
    root = repo.root
    raw = read_file(root, object_path.relative_to(root).as_posix(), max_bytes=_LIMIT)
    obj = read_relocatable_image(raw, limit=_LIMIT)
    bindings = load_target_bindings(
        root,
        manifest,
        manifests=manifests,
        read_file=lambda path: read_input(path.relative_to(root).as_posix()),
    )
    binary = read_input(manifest.binary)
    if is_psx_exe(binary):
        validate_psx_header(binary, manifest.load_address, binary_name=manifest.binary)
    payload = payload_for(binary, manifest.load_address, binary_name=manifest.binary)
    layout = parse_splat_text(
        read_input(manifest.splat).decode(),
        manifest.load_address,
        origin=manifest.splat,
    )
    sections, exports, placements = {}, {}, {}
    allocated = {
        row.index: row
        for row in obj.sections
        if row.flags & 2 and row.size and row.name not in _METADATA
    }
    if len({row.name for row in allocated.values()}) != len(allocated):
        raise ValueError("support object repeats an allocated section name")
    for symbol in obj.symbols:
        if not symbol.name or symbol.info >> 4 not in (1, 2) or symbol.section == 0:
            continue
        if symbol.name in exports or symbol.name not in bindings:
            raise ValueError(
                f"support export has no unique reviewed binding: {symbol.name}"
            )
        address = bindings[symbol.name]
        section = allocated.get(symbol.section)
        if symbol.section == _ABSOLUTE:
            if symbol.value != address:
                raise ValueError(
                    f"absolute binding differs from the reviewed address: {symbol.name}"
                )
        elif section is None or not (
            0 <= symbol.value - section.address < section.size
            and symbol.value - section.address + symbol.size <= section.size
        ):
            raise ValueError(f"support export has unsupported storage: {symbol.name}")
        else:
            base = address - (symbol.value - section.address)
            if placements.setdefault(section.name, base) != base:
                raise ValueError(
                    f"support exports disagree on placement: {section.name}"
                )
        exports[symbol.name] = {
            "address": address,
            "size": symbol.size,
            "info": symbol.info,
            "visibility": symbol.visibility,
            "section": section.name if section else None,
        }
    if set(placements) != {row.name for row in allocated.values()}:
        raise ValueError(
            "support object has allocated output without a reviewed binding anchor"
        )
    for section in allocated.values():
        address = placements[section.name]
        boundary = layout.find_boundary_at(address)
        end = address + section.size
        if boundary is None:
            # An unreviewed placement has no boundary to compare against;
            # only a proposed-identity unit may anchor a section here.
            if not unreviewed_storage or (
                section.alignment and address % section.alignment
            ):
                raise ValueError(
                    f"support section lacks compatible reviewed storage: {section.name}"
                )
        elif (
            boundary.virtual_end is None
            or end > boundary.virtual_end
            or (section.alignment and address % section.alignment)
            or (
                section.flags & 4
                and (
                    not boundary.is_function
                    or end != boundary.virtual_end
                    or (address | end) & 3
                )
            )
            or (not section.flags & 4 and boundary.kind not in _DATA)
            or ((section.kind == 8) != (boundary.kind in {"bss", "sbss"}))
        ):
            raise ValueError(
                f"support section lacks compatible reviewed storage: {section.name}"
            )
        if (
            section.kind != 8
            and not payload.load_address <= address < end <= payload.payload_end
        ):
            raise ValueError(
                f"initialized support section exceeds original payload: {section.name}"
            )
        sections[section.name] = {
            "address": address,
            "size": section.size,
            "flags": section.flags,
            "kind": section.kind,
            "alignment": section.alignment,
            "sha256": None,
        }
    unknown = {
        symbol.name
        for symbol in obj.symbols
        if symbol.name and symbol.section == 0 and symbol.info >> 4 in (1, 2)
    }
    unreviewed_imports: set[str] = set()
    if unreviewed_storage:
        # A proposed-identity unit may carry LOGO-space calls that have no
        # reviewed binding in this target; they are recorded, not compared.
        unreviewed_imports = unknown - set(bindings)
    elif not unknown <= bindings.keys():
        raise ValueError("support relocation refers to an unreviewed binding")
    for name in sorted(unknown - unreviewed_imports):
        encoded = resolve_address_symbol(name)
        if encoded is not None and encoded != bindings[name]:
            raise ValueError(
                f"support encoded address contradicts the reviewed binding: {name}"
            )
    if unknown and not allocated:
        raise ValueError("binding-only support object has unresolved native symbols")
    if allocated and not unreviewed_storage:
        placed = link_object_at_address(
            object_path=object_path,
            address=placements.get(".text", manifest.load_address),
            undefined_symbols=sorted(unknown),
            canonical_bindings=bindings,
            layout=repo,
            section_addresses=placements,
        )
        linked_raw = read_file(
            root, placed.relative_to(root).as_posix(), max_bytes=_LIMIT
        )
        linked = read_linked_image(linked_raw, limit=_LIMIT)
        selected = [
            row
            for row in linked.sections
            if row.flags & 2 and row.size and row.name not in _METADATA
        ]
        if {row.name for row in selected} != sections.keys() or len(selected) != len(
            sections
        ):
            raise ValueError("linked support allocated section inventory changed")
        for row in selected:
            expected = sections[row.name]
            if any(
                getattr(row, key) != expected[key]
                for key in ("address", "size", "flags", "kind", "alignment")
            ) or any(rel["target_section"] == row.index for rel in linked.relocations):
                raise ValueError(
                    f"linked support placement or relocation differs: {row.name}"
                )
            if row.kind != 8:
                first = payload.binary_offset + row.address - payload.load_address
                if row.content != binary[first : first + row.size]:
                    raise ValueError(
                        f"linked support bytes differ from original: {row.name}"
                    )
                expected["sha256"] = hashlib.sha256(row.content).hexdigest()
        for name, expected in exports.items():
            matches = [
                row
                for row in linked.symbols
                if row.name == name and row.info >> 4 in (1, 2)
            ]
            if (
                len(matches) != 1
                or matches[0].value != expected["address"]
                or matches[0].size != expected["size"]
                or matches[0].info != expected["info"]
                or matches[0].visibility != expected["visibility"]
                or (
                    matches[0].section != _ABSOLUTE
                    if expected["section"] is None
                    else not (
                        0 < matches[0].section < len(linked.sections)
                        and linked.sections[matches[0].section].name
                        == expected["section"]
                    )
                )
            ):
                raise ValueError(f"linked support export differs: {name}")
        for name in unknown:
            matches = [row for row in linked.symbols if row.name == name]
            if (
                len(matches) != 1
                or matches[0].section != _ABSOLUTE
                or matches[0].value != bindings[name]
            ):
                raise ValueError(
                    f"linked support binding differs from the reviewed address: {name}"
                )
    return {
        "sections": sections,
        "exports": exports,
        "bindings": {
            name: bindings[name]
            for name in sorted(runtime_imports(obj, set(allocated)))
            if name in bindings
        },
        "link_inputs": {
            name: bindings[name] for name in sorted(unknown) if name in bindings
        },
    }
