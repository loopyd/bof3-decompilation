"""Capture complete original function ranges and target bindings from pinned inputs."""

from __future__ import annotations

from harness.common.paths import (
    TARGETS_ROOT,
    target_manifest_relative,
    target_symbols_relative,
    shared_symbols_path,
    SDK_MAP_RELATIVE,
    TARGET_MANIFEST_NAME,
)

from functools import cache, lru_cache
from pathlib import Path
import struct

from harness.common.inputs import InputBatch
from harness.domain.claims import collect_manifest_source_addresses
from harness.domain.layout import parse_splat_text
from harness.domain.manifests import ManifestGeneration, _parse_manifest
from harness.domain.psx import is_psx_exe, payload_for, validate_psx_header
from harness.domain.symbols import load_target_bindings, parse_map
from harness.domain.functions import parse_function_records
from harness.domain.sources import owning_manifest, compiled_symbol_name

_LIMIT = 64 * 1024 * 1024


def resident_scalar(manifest, address, read):
    """Candidate only. Check the owning layout and bindings before accepting it."""
    from harness.domain.symbols import parse_weak_symbol_bindings
    from harness.domain.psx import CACHED_SEGMENT, RAM_END

    if not CACHED_SEGMENT <= address < RAM_END:
        return False
    if manifest.kind == "emi":
        return (
            address < manifest.load_address
            or address >= manifest.load_address + len(read(manifest.binary))
        )
    layout = parse_splat_text(
        read(manifest.splat).decode(), manifest.load_address, origin=manifest.splat
    )
    span = layout.find_containing_boundary(address)
    return bool(
        span
        and span.kind == "bin"
        and any(
            address in parse_weak_symbol_bindings(read(source).decode()).values()
            for source in manifest.support_sources
        )
    )


def unchanged_resident_binding(manifest, name, address, bindings, read):
    if {n for n, a in bindings.items() if a == address} != {name}:
        return False
    layout = parse_splat_text(
        read(manifest.splat).decode(), manifest.load_address, origin=manifest.splat
    )
    span = layout.find_containing_boundary(address)
    if manifest.kind == "emi":
        return (
            span is None
            and not manifest.load_address
            <= address
            < manifest.load_address + len(read(manifest.binary))
        )
    return bool(span and span.kind == "bin")


def scalar_width(declaration, name):
    import re

    match = re.fullmatch(
        rf"\s*extern\s+(?:volatile\s+)?[us](8|16|32)\s+{re.escape(name)}(?:\[\d*\])?\s*;\s*",
        declaration,
    )
    return int(match[1]) // 8 if match else None


def resident_declaration(text, declaration, name):
    from harness.domain.tags import (
        parse_declaration_kind_tag,
        parse_declaration_source_tag,
    )

    if scalar_width(declaration, name) and parse_declaration_kind_tag(text, name) in {
        "data",
        "bss",
        "unknown",
    }:
        return parse_declaration_source_tag(text, name)
    return None


def resident_image(root, address, read, *, manifests=None):
    """Find the unique executable payload covering an imported address."""
    images = []
    targets = (
        manifests.values()
        if manifests is not None
        else (
            _parse_manifest(path, read(path.relative_to(root).as_posix()))
            for path in sorted((root / TARGETS_ROOT).rglob(TARGET_MANIFEST_NAME))
        )
    )
    for target in targets:
        if target.kind != "executable" or address < target.load_address:
            continue
        binary = read(target.binary)
        if is_psx_exe(binary):
            validate_psx_header(binary, target.load_address, binary_name=target.binary)
        payload = payload_for(binary, target.load_address, binary_name=target.binary)
        if address < payload.payload_end:
            images.append((target, binary, payload))
    if len(images) != 1:
        raise ValueError(f"no unique resident payload for {address:#x}")
    return images[0]


_ACCESS_WIDTHS = {
    "lb": 1,
    "lbu": 1,
    "sb": 1,
    "lh": 2,
    "lhu": 2,
    "sh": 2,
    "lw": 4,
    "sw": 4,
}


@lru_cache(maxsize=2)
def _resident_widths(binary, offset):
    """Index direct accesses once per original image. Ignore materialized addresses."""
    from harness.domain.mips import data_references

    widths = {}
    for _, address, _, op in data_references(binary[offset:]):
        if op in _ACCESS_WIDTHS:
            widths.setdefault(address, set()).add(_ACCESS_WIDTHS[op])
    return widths


def resident_scalar_binding(
    root, manifest, layout, row, rows, bindings, read, *, manifests=None
):
    import hashlib
    from harness.common.lexicon import c_identifiers, mask_c_text
    from harness.domain.mips import data_references
    from harness.domain.symbols import parse_weak_symbol_bindings

    owner = manifest.id.value
    address, name = row.address, row.name
    supplier, exe, payload = resident_image(root, address, read, manifests=manifests)
    resident = supplier.id == manifest.id
    digest = hashlib.sha256(exe).hexdigest()
    widths = set()
    if row.symbol_type or not unchanged_resident_binding(
        manifest, name, address, bindings, read
    ):
        raise ValueError(f"ambiguous resident scalar: {owner}")
    binary = read(manifest.binary)
    declarations, consumers, support, templates = [], {}, {}, {}
    sources = manifest.sources + manifest.support_sources
    for path in manifest.headers + sources:
        text = read(path).decode()
        if name not in text or name not in c_identifiers(text):
            continue
        if (
            path in manifest.support_sources
            and parse_weak_symbol_bindings(text).get(name) == address
        ):
            if support:
                raise ValueError(f"multiple scalar exports: {owner}")
            support.update(support=path, scalar_export=True)
            continue
        lexical = mask_c_text(text)
        sites = [
            line
            for line in lexical.splitlines()
            if "extern" in line and name in c_identifiers(line)
        ]
        if path in manifest.headers or sites:
            if len(sites) != 1 or resident_declaration(text, sites[0], name) != address:
                raise ValueError(f"unverified scalar declaration: {path}")
            declarations.append(path)
            widths.add(scalar_width(sites[0], name))
        if path in sources:
            for record in parse_function_records(text):
                body = lexical[record.implementation_start : record.implementation_end]
                if name not in c_identifiers(body):
                    continue
                if path in consumers:
                    raise ValueError(f"multiple scalar consumers: {path}")
                consumers[path] = record.address
                if record.kind == "template":
                    from harness.macros.definitions import literal_arguments

                    if name in literal_arguments(body):
                        templates[path] = str(record.line)
    # Numeric accesses in other functions do not establish a named import.
    # Validate the complete named set against relocations in both native views.
    for start in consumers.values():
        span = layout.find_boundary_at(start)
        if not span or span.kind != "c":
            raise ValueError(f"missing original consumer: {start:#x}")
        refs = [
            op
            for _, dest, _, op in data_references(
                binary[span.file_start : span.file_end]
            )
            if dest == address
        ]
        if not refs:
            raise ValueError(f"missing original access: {start:#x}")
        widths.update(_ACCESS_WIDTHS[op] for op in refs if op in _ACCESS_WIDTHS)
    if not widths:
        widths.update(_resident_widths(exe, payload.binary_offset).get(address, ()))
    map_only = not (support or consumers or declarations)
    if map_only:
        exports = [
            label
            for path in supplier.support_sources
            for label, value in parse_weak_symbol_bindings(read(path).decode()).items()
            if value == address
        ]
        if exports != [name]:
            raise ValueError(f"no unique executable export for {owner}: {name}")
    if resident and not support or consumers and not declarations or len(widths) > 1:
        raise ValueError(f"scalar evidence differs: {owner}")
    # An untyped export proves only its first byte.
    width = next(iter(widths), 1)
    first = payload.binary_offset + address - payload.load_address
    if (
        address + width > payload.payload_end
        or sum(address <= r.address < address + width for r in rows) != 1
        or {n for n, a in bindings.items() if address <= a < address + width} != {name}
    ):
        raise ValueError(f"ambiguous scalar extent: {owner}")
    view = {
        "kind": "resident-scalar",
        "map_only": map_only,
        "template_lines": templates,
        "address": address,
        "size": width,
        "aliases": [],
        "type": row.symbol_type,
        "original_sha256": hashlib.sha256(exe[first : first + width]).hexdigest(),
        "consumer_sha256": hashlib.sha256(binary).hexdigest(),
        "executable_sha256": digest,
        "consumers": consumers,
        **support,
    }
    return view


def scratch_pointer_declaration(text, name, *, line=None):
    """Identify a single address-tagged scratchpad pointer declaration."""
    import re
    from harness.common.lexicon import mask_c_text
    from harness.domain.psx import scratchpad_word
    from harness.domain.tags import (
        parse_declaration_kind_tag,
        parse_declaration_source_tag,
    )

    masked = mask_c_text(text)
    decl = list(
        re.finditer(
            rf"(?m)^[ \t]*extern\s+(?:volatile\s+)?\w+\s*\*\s*(?:volatile\s+)?{re.escape(name)};",
            masked,
        )
    )
    if (
        len(decl) != 1
        or line is not None
        and masked.count("\n", 0, decl[0].start()) + 1 != line
    ):
        return None
    address = parse_declaration_source_tag(text, name)
    if (
        address is not None
        and scratchpad_word(address)
        and parse_declaration_kind_tag(text, name) in {"data", "bss", "unknown"}
    ):
        return address
    return None


def scratch_pointer(manifest, layout, row, rows, read):
    """Bind a target's scratchpad pointer to its original word loads and stores."""
    import re
    from harness.common.lexicon import c_identifiers, mask_c_text
    from harness.domain.mips import data_references
    from harness.domain.symbols import parse_weak_symbol_bindings
    from harness.macros.facts import parse_macro_definitions

    address, name = row.address, row.name
    if row.symbol_type or sum(address <= r.address < address + 4 for r in rows) != 1:
        raise ValueError(f"ambiguous scratchpad pointer: {name}")
    binary = read(manifest.binary)
    consumers = {}
    support = {}
    macros = set()
    header = None
    for path in manifest.headers:
        text = read(path).decode()
        if name not in c_identifiers(text):
            continue
        if header or scratch_pointer_declaration(text, name) != address:
            raise ValueError(f"unverified scratchpad header: {path}")
        header = path
        macros.update(
            item.name
            for item in parse_macro_definitions(text)
            if not item.diagnostic
            and name in c_identifiers(item.body)
            and name not in (item.parameters or ())
        )
    indirect = []
    for path in manifest.sources + manifest.support_sources:
        if not path.endswith(".c"):
            continue
        text = read(path).decode()
        if name not in text and not any(alias in text for alias in macros):
            continue
        identifiers = c_identifiers(text)
        if name not in identifiers and not macros.intersection(identifiers):
            continue
        if (
            path in manifest.support_sources
            and parse_weak_symbol_bindings(text).get(name) == address
        ):
            if support:
                raise ValueError(f"multiple scratchpad exports: {name}")
            support = {"support": path, "scalar_export": True}
            continue
        masked = mask_c_text(text)
        declared = scratch_pointer_declaration(text, name)
        if not header and declared != address or declared not in (None, address):
            raise ValueError(f"unverified scratchpad declaration: {path}")
        records = parse_function_records(text, validate_progress=False)
        if len(records) != 1 or records[0].status not in {"exact", "partial"}:
            raise ValueError(f"unverified scratchpad member: {path}")
        if (
            declared
            and len(re.findall(rf"\b{re.escape(name)}\b", masked)) == 1
            and records[0].kind == "template"
        ):
            continue
        if macros.intersection(identifiers) or re.search(
            r"(?m)^\s*#\s*define\b.*\b" + re.escape(name) + r"\b", masked
        ):
            indirect.append(path)
        record = records[0]
        span = layout.find_boundary_at(record.address)
        if not (
            span
            and span.kind == "c"
            and span.virtual_end is not None
            and span.source in (None, path)
            and span.name == record.spelling
            and span.file_end <= len(binary)
        ):
            raise ValueError(f"missing scratchpad consumer boundary: {path}")
        ops = {
            op
            for _, addr, _, op in data_references(
                binary[span.file_start : span.file_end]
            )
            if addr == address
        }
        if not ops or not ops <= {"lw", "sw"}:
            raise ValueError(f"missing original scratchpad word access: {path}")
        consumers[path] = record.address
    if not consumers:
        raise ValueError(f"scratchpad pointer has no consumers: {name}")
    return {
        "kind": "scratchpad-pointer",
        **support,
        "indirect": sorted(indirect),
        "address": address,
        "size": 4,
        "aliases": [],
        "type": row.symbol_type,
        "original_sha256": None,
        "consumers": consumers,
    }


def local_handler_pointer(root, manifest, source, unit, name, address, read_input):
    """Prove an original local handler store to a battle hook or stack array."""
    from harness.match.storage import local_alias_claim

    claim = local_alias_claim(
        root,
        manifest,
        source,
        unit,
        name,
        address,
        read_input,
        functions={name: address},
        require_storage=True,
    )
    if (
        claim
        and claim["kind"] == "pointer"
        and claim["address"] == address
        and ("slot_address" in claim or "stack_slot" in claim)
    ):
        return claim
    return None


def stack_handler_slot(masked, code, name, address, *, pair_allowed):
    """Check the original address materialization and store to a local handler array."""
    import re

    if not re.search(rf"\bvoid\s+{re.escape(name)}\s*\(\s*void\s*\)\s*;", masked):
        return None
    pair = re.search(r"=\s*\{\s*(\w+)\s*,\s*(\w+)\s*\}\s*;", masked)
    hi = 0x3C020000 | ((address + 0x8000) >> 16)
    lo = 0x24420000 | (address & 0xFFFF)
    if pair_allowed and pair and pair.groups().count(name) == 1:
        slot = pair.groups().index(name)
        if code.count(struct.pack("<III", hi, lo, 0xAFA20010 + 4 * slot)) == 1:
            return slot
    # Scheduling the return-address save between addiu and sw is valid
    # for the single seeded entry. The second slot remains uninitialized.
    from harness.domain.mips import pointer_load

    assign = re.search(rf"\b(\w+)\s*\[0\]\s*=\s*{re.escape(name)}\s*;", masked)
    if (
        assign
        and len(code) == 76
        and pointer_load(struct.unpack_from("<II", code, 4), 3) is not None
        and re.search(rf"\b{assign[1]}\s*\[2\]\s*;", masked)
        and code
        == struct.pack(
            "<19I",
            0x27BDFFE0,
            *struct.unpack_from("<II", code, 4),
            hi,
            lo,
            0xAFBF0018,
            0xAFA20010,
            0x90620001,
            0,
            0x00021080,
            0x03A21021,
            0x8C420010,
            0,
            0x0040F809,
            0,
            0x8FBF0018,
            0x27BD0020,
            0x03E00008,
            0,
        )
    ):
        return 0
    return None


def format_argument(code, caller, address, bindings):
    from harness.domain.mips import static_jals

    load = struct.pack(
        "<II", 0x3C050000 | ((address + 0x8000) >> 16), 0x24A50000 | (address & 0xFFFF)
    )
    offset = code.find(load)
    return (
        offset >= 0
        and offset % 4 == 0
        and code.count(load) == 1
        and (caller + offset + 8, bindings.get("sprintf")) in static_jals(code, caller)
    )


def table_format(manifest, layout, span, binary, address, name, bindings, read):
    """Bound an embedded decimal format by its terminator and sole exact caller."""
    import hashlib
    import re
    from harness.domain.tags import (
        parse_declaration_source_tag,
        parse_declaration_kind_tag,
    )
    from harness.common.lexicon import mask_c_text

    if manifest.kind != "emi" or span.name != "tabledata" or address % 4:
        return None
    offset = address - manifest.load_address
    data = binary[offset : span.file_end].partition(b"\0")
    if (
        offset < span.file_start
        or not data[1]
        or not re.fullmatch(rb"%[0-9]*d", data[0])
    ):
        return None
    consumers = {}
    token = re.compile(rf"\b{re.escape(name)}\b")
    for path in manifest.sources + manifest.support_sources:
        text = read(path).decode()
        lexical = mask_c_text(text)
        if not token.search(lexical):
            continue
        records = parse_function_records(text, validate_progress=False)
        if (
            len(records) != 1
            or records[0].status != "exact"
            or records[0].kind != "function"
            or len(token.findall(lexical)) != 2
            or parse_declaration_source_tag(text, name) != address
            or parse_declaration_kind_tag(text, name) != "data"
            or not re.search(rf"extern u8 {re.escape(name)}\[\];", lexical)
            or not re.search(
                rf"\bsprintf\(\w+, \(const char\*\){re.escape(name)}, \w+\);", lexical
            )
        ):
            return None
        caller = records[0].address
        body = layout.find_boundary_at(caller)
        if (
            not body
            or body.source != path
            or body.kind != "c"
            or body.name != records[0].spelling
            or not body.virtual_end
        ):
            return None
        if not format_argument(
            binary[body.file_start : body.file_end], caller, address, bindings
        ):
            return None
        consumers[path] = caller
    if len(consumers) != 1:
        return None
    value = data[0] + b"\0"
    return {
        "size": len(value),
        "original_sha256": hashlib.sha256(value).hexdigest(),
        "consumers": consumers,
    }


def overlay_string(root, member, address, name, read):
    """Require an initialized string and a local address load or string table."""
    from harness.match.storage import capture_data_binding

    if member.kind != "emi" or address % 4 or address < member.load_address:
        return None
    try:
        storage = capture_data_binding(root, member, address, name, read)
    except ValueError:
        return None
    if (
        storage["kind"] not in {"textbin", "rodata"}
        or storage["aliases"]
        or storage["type"]
        or not storage["original_sha256"]
    ):
        return None
    return string_reference(member, storage, read)[0]


def string_reference(member, storage, read):
    from harness.domain.mips import data_references

    address = storage["address"]
    data = read(member.binary)
    offset = address - member.load_address
    value, end, _ = data[offset : offset + storage["size"]].partition(b"\0")
    if not end or len(value) < 2 or not all(32 <= c < 127 for c in value):
        return None, ()
    loads = [
        pos
        for pos, dest, _, op in data_references(data)
        if dest == address and op == "addiu"
    ]
    if loads:
        return value, loads

    def sibling(pointer):
        if not address + len(value) < pointer < address + storage["size"]:
            return False
        text, end, _ = data[
            pointer - member.load_address : offset + storage["size"]
        ].partition(b"\0")
        return bool(end and text and all(32 <= c < 127 for c in text))

    # An aligned list of pointers to strings may end at this entry.
    for pos in range(8, len(data) - 3, 4):
        if struct.unpack_from("<I", data, pos)[0] != address:
            continue
        pointers = struct.unpack_from("<II", data, pos - 8)
        if pointers[0] > pointers[1] and all(map(sibling, pointers)):
            return value, [pos]
    return None, ()


def string_declaration(text, declaration, name):
    from harness.domain.tags import (
        parse_declaration_kind_tag,
        parse_declaration_source_tag,
    )

    if (
        " ".join(declaration.split()) == f"extern const char {name}[];"
        and parse_declaration_kind_tag(text, name) == "rodata"
    ):
        return parse_declaration_source_tag(text, name)
    return None


def local_string_alias(root, member, source, unit, name, address, read, cache):
    """Tie a peer's tagged string declaration to original loads and native imports."""
    from harness.common.lexicon import mask_c_text
    from harness.domain.symbols import parse_weak_symbol_bindings
    from harness.familiars.calls import local_header_site, unused_header_site
    from harness.match.storage import capture_data_binding

    if member.kind != "emi" or address % 4 or name in unit["unattributed_expansion"]:
        return None
    support = source in member.support_sources
    site = local_header_site(unit, name, member)
    if not site and (not support or name in unit["external_counts"]):
        return None
    key = ("string", member.id.value, site, address, name)
    if key not in cache:
        if site:
            path, line = site
            text = read(path).decode()
            field = mask_c_text(text).splitlines()[line - 1]
            if string_declaration(text, field, name) != address:
                return None
        try:
            storage = capture_data_binding(root, member, address, name, read)
        except ValueError:
            return None
        if (
            storage["kind"] != "rodata"
            or storage["aliases"]
            or storage["type"]
            or not storage["original_sha256"]
        ):
            return None
        value, offsets = string_reference(member, storage, read)
        if not value:
            return None
        layout = parse_splat_text(
            read(member.splat).decode(), member.load_address, origin=member.splat
        )
        counts = {}
        for offset in offsets:
            span = layout.find_containing_boundary(member.load_address + offset)
            if not span or span.kind != "c" or not span.source:
                return None
            counts[span.source] = counts.get(span.source, 0) + 1
        cache[key] = storage, counts
    storage, counts = cache[key]
    if site and unused_header_site(unit, name) == site and source not in counts:
        return {"kind": "declaration", "address": address, "unused_header": site[0]}
    if name not in unit["assembly_mentions"]:
        return None
    authored = {k: v[name] for k, v in unit["authored_counts"].items() if name in v}
    expanded = {k: v[name] for k, v in unit["expanded_counts"].items() if name in v}
    if support:
        if (
            expanded
            or sum(authored.values()) != 1
            or parse_weak_symbol_bindings(read(source).decode()).get(name) != address
        ):
            return None
    elif authored != expanded or sum(authored.values()) != counts.get(source):
        return None
    return {
        "kind": "export" if support else "data",
        "address": address,
        "storage": storage,
        "label": name,
    }


def retained_string_sites(member, storage, name, read):
    """Require the label and all original loads or pointer entries in retained spans."""
    if (
        member.kind != "emi"
        or storage["kind"] != "textbin"
        or storage["address"] % 4
        or storage["type"]
        or storage["aliases"]
        or not storage["original_sha256"]
    ):
        return []
    layout = parse_splat_text(
        read(member.splat).decode(), member.load_address, origin=member.splat
    )
    start = layout.find_boundary_at(storage["address"])
    if not start or start.name != name:
        return []
    _, offsets = string_reference(member, storage, read)
    sites = []
    for offset in offsets:
        pc = member.load_address + offset
        span = layout.find_containing_boundary(pc)
        if not span or span.kind not in {"asm", "textbin"} or pc + 4 > span.virtual_end:
            return []
        sites.append(pc)
    return sites


def distinct_image_data(root, first, second, address, name, read_input):
    """Distinguish independently referenced objects at one virtual address."""
    from harness.match.storage import capture_data_binding

    if name != f"D_{address:08X}":
        return False
    if {first.kind, second.kind} != {"executable", "emi"}:
        return False
    if first.kind != "executable":
        first, second = second, first
    try:
        slot, table = (
            capture_data_binding(root, m, address, name, read_input)
            for m in (first, second)
        )
    except ValueError:
        return False
    layout = parse_splat_text(
        read_input(second.splat).decode(), second.load_address, origin=second.splat
    )
    image = read_input(second.binary)
    offset = address - second.load_address
    first_pointer = int.from_bytes(image[offset : offset + 4], "little")
    entry = layout.find_boundary_at(first_pointer)
    return (
        entry is not None
        and entry.is_function
        and slot["kind"] == "bin"
        and bool(slot.get("original_references"))
        and slot["size"] == 4
        and table["kind"] == "rodata"
        and table["size"] >= 4
        and table["size"] % 4 == 0
        and not any(
            x["aliases"] or x["type"] or not x["original_sha256"] for x in (slot, table)
        )
        and slot["original_sha256"] != table["original_sha256"]
    )


def distinct_overlay_objects(root, manifests, owners, address, spelling, read_input):
    """Verify independently bound strings or tables at one overlay address."""
    from harness.match.storage import capture_data_binding

    if len(owners) < 2 or spelling != f"D_{address:08X}":
        return False
    strings = {
        overlay_string(root, manifests[owner], address, spelling, read_input)
        for owner in owners
    }
    if None not in strings and len(strings) == len(owners):
        return True
    seen = set()
    for owner in sorted(owners):
        member = manifests[owner]
        if member.kind != "emi":
            return False
        layout = parse_splat_text(
            read_input(member.splat).decode(), member.load_address, origin=member.splat
        )
        span = layout.find_boundary_at(address)
        if not span or span.kind != "textbin" or span.name != spelling or span.source:
            return False
        try:
            facts = capture_data_binding(root, member, address, spelling, read_input)
        except ValueError:
            return False
        digest = facts["original_sha256"]
        if (
            not digest
            or digest in seen
            or facts["aliases"]
            or facts["type"]
            or address + facts["size"] != span.virtual_end
        ):
            return False
        seen.add(digest)
        image = read_input(member.binary)
        if not any(
            _references_table(image[body.file_start : body.file_end], address)
            for body in layout.boundaries
            if body.is_function and body.file_end is not None
        ):
            return False
    return True


def _references_table(code, address):
    from harness.domain.mips import data_references

    return any(_indexed_loads(code, address)) or any(
        target == address for _, target, _, _ in data_references(code)
    )


def _indexed_loads(code, address):
    """Match lui at, high followed by addu at, at, index and a load through at."""
    upper = struct.pack("<I", 0x3C010000 | (((address + 0x8000) >> 16) & 0xFFFF))
    offset = code.find(upper)
    while 0 <= offset <= len(code) - 12:
        add, load = struct.unpack_from("<II", code, offset + 4)
        if (
            offset % 4 == 0
            and add & ~0x1F0000 == 0x00200821
            and (add >> 16) & 31 not in {0, 1}
            and load >> 26 in {32, 33, 35, 36, 37}
            and (load >> 21) & 31 == 1
            and load & 0xFFFF == address & 0xFFFF
        ):
            yield offset + 8, load >> 26
        offset = code.find(upper, offset + 1)


def interior_storage_base(span, bindings, address):
    """Select the nearest mapped start in the same region before validating storage."""
    return max(
        (
            (value, label)
            for label, value in bindings.items()
            if span.virtual_start < value < address
        ),
        default=(span.virtual_start, span.name),
    )


def overlay_peer_storage(root, manifest, address, spelling, read_input):
    """Capture an unchanged local data reference, including interior raw imports."""
    if manifest.kind != "emi" or spelling != f"D_{address:08X}" or address & 3:
        return None
    layout = parse_splat_text(
        read_input(manifest.splat).decode(),
        manifest.load_address,
        origin=manifest.splat,
    )
    span = layout.find_containing_boundary(address)
    if (
        not span
        or span.kind not in {"bin", "textbin"}
        or span.source
        or not span.virtual_end
        or address + 4 > span.virtual_end
    ):
        return None
    bindings = load_target_bindings(
        root,
        manifest,
        read_file=lambda path: read_input(path.relative_to(root).as_posix()),
    )
    if bindings.get(spelling, address) != address or any(
        name != spelling and address <= value < address + 4
        for name, value in bindings.items()
    ):
        return None
    image = read_input(manifest.binary)
    start = address - manifest.load_address
    if start < 0 or span.virtual_end > manifest.load_address + len(image):
        return None
    refs = tuple(
        body.virtual_start
        for body in layout.boundaries
        if body.kind == "c"
        and body.file_end is not None
        and _references_table(image[body.file_start : body.file_end], address)
    )
    if not refs:
        return None
    return (span, bindings.get(spelling), image[start : start + 4], refs)


def independent_overlay_import(root, supplier, owner, address, spelling, read_input):
    """Require separate original bytes and code references at the same address."""
    if supplier.kind != "emi" or owner.kind != "emi" or supplier.binary == owner.binary:
        return False
    local = overlay_peer_storage(root, owner, address, spelling, read_input)
    if not local:
        return False
    selected = overlay_peer_storage(root, supplier, address, spelling, read_input)
    return bool(selected and selected[1] == address and selected[2] != local[2])


def resolve_data_peers(
    root,
    manifests,
    data_scopes,
    groups,
    destination_spellings,
    external_widths,
    units,
    owners,
    local_bindings,
    read_peer,
):
    """Resolve local storage for the units mentioning each edited object."""
    from harness.domain.psx import scratchpad_word

    data_scopes = {scope for scope in data_scopes if not scratchpad_word(scope[1])}
    shared_data = grouped_data_owners(
        root,
        manifests,
        data_scopes,
        groups,
        destination_spellings,
        external_widths,
        read_peer,
    )
    mentions_by_scope = data_mention_owners(data_scopes, groups, units, owners)
    return local_data_bindings(
        root,
        manifests,
        mentions_by_scope,
        groups,
        shared_data,
        local_bindings,
        read_peer,
    )


def data_mention_owners(scopes, groups, units, owners):
    """Index authored uses and grouped header expansions once per census."""
    if not scopes:
        return {}
    names = {name for _, _, name in scopes}
    authored = {name: set() for name in names}
    expanded = {name: set() for name in names}
    for source, unit in units.items():
        for name in names.intersection(unit["mentions"]):
            authored[name].add(owners[source])
        for name in names.intersection(unit["expanded_mentions"]):
            expanded[name].add(owners[source])
    return {
        scope: (
            authored[scope[2]] | expanded[scope[2]].intersection(groups.get(scope, ()))
        )
        - {scope[0]}
        for scope in scopes
    }


def local_data_bindings(
    root, manifests, mentions_by_scope, groups, shared_data, local_bindings, read_peer
):
    """Resolve independently owned imports for the combined native comparison."""
    from harness.match.storage import independent_data_address

    local_data = {}
    for scope, consumers in mentions_by_scope.items():
        supplier, destination, spelling = scope
        peers = {}
        for owner in consumers:
            if owner not in groups.get(scope, ()) and independent_overlay_import(
                root,
                manifests[supplier],
                manifests[owner],
                destination,
                spelling,
                read_peer,
            ):
                peers[owner] = destination
                continue
            if (owner, spelling) not in local_bindings:
                continue
            if (
                owner in shared_data[scope]
                and local_bindings[owner, spelling] == destination
            ):
                peers[owner] = destination
                continue
            address = independent_data_address(
                root,
                manifests[owner],
                spelling,
                destination,
                read_peer,
                manifests=manifests,
            )
            if address is not None:
                peers[owner] = address
        local_data[scope] = peers
    return local_data


def grouped_data_owners(
    root, manifests, scopes, groups, destinations, widths, read_input
):
    """Pair mutual edits with independent storage or matching dispatch signatures."""
    from harness.match.storage import local_dispatch_signature

    @cache
    def signature(scope):
        owner, address, name = scope
        return local_dispatch_signature(
            root, manifests[owner], address, name, read_input
        )

    @cache
    def distinct(owners, address, name):
        return distinct_overlay_objects(
            root, manifests, owners, address, name, read_input
        )

    result = {scope: set() for scope in scopes}
    for scope in scopes:
        supplier, address, name = scope
        owners = frozenset(groups.get(scope, ()))
        if (
            supplier in owners
            and all(
                (member, address, name) in scopes
                and groups.get((member, address, name)) == owners
                for member in owners
            )
            and distinct(owners, address, name)
        ):
            result[scope] = set(owners - {supplier})
            continue
        for owner in groups.get(scope, ()):
            peer = (owner, address, name)
            if (
                owner == supplier
                or peer not in scopes
                or supplier not in groups.get(peer, ())
            ):
                continue
            if destinations.get(scope) != destinations.get(peer):
                if distinct_image_data(
                    root,
                    manifests[supplier],
                    manifests[owner],
                    address,
                    name,
                    read_input,
                ):
                    result[scope].add(owner)
                continue
            if scope in widths and widths.get(peer) == widths[scope]:
                result[scope].add(owner)
            elif signature(scope) and signature(scope) == signature(peer):
                result[scope].add(owner)
    return result


def paired_object_accesses(original, compiled, imports):
    """Compare local address materializations and pointer loads in partial code."""
    from harness.domain.mips import data_references
    from collections import defaultdict

    def accesses(code):
        result = defaultdict(list)
        for _, address, _, op in data_references(code):
            result[address].append(op)
        for address in set(imports.values()) - result.keys():
            for _, opcode in _indexed_loads(code, address):
                result[address].append(f"indexed-{opcode}")
        return result

    from harness.domain.psx import scratchpad_word

    before, after = accesses(original), accesses(compiled)
    paired = {
        name: {"peer_accesses": before[address]}
        for name, address in imports.items()
        if address in before
        and set(before[address])
        <= {
            "lb",
            "lbu",
            "sb",
            "lh",
            "lhu",
            "sh",
            "lw",
            "sw",
            "addiu",
            "indexed-32",
            "indexed-36",
            "indexed-37",
        }
        and before[address] == after.get(address)
    }
    for name, address in imports.items():
        if (
            scratchpad_word(address)
            and address in before
            and address in after
            and set(before[address]) == set(after[address]) == {"lw"}
            and len(after[address]) == len(before[address]) + 1
        ):
            paired[name] = {
                "original_loads": len(before[address]),
                "compiled_loads": len(after[address]),
            }
    return paired


def _header_array(root, manifest, site, name, address, read):
    from harness.common.lexicon import mask_c_text
    from harness.domain.symbols import parse_weak_symbol_bindings
    from harness.domain.tags import (
        parse_declaration_kind_tag,
        parse_declaration_source_tag,
    )

    header, line = site
    text = read(header).decode()
    field = " ".join(mask_c_text(text).splitlines()[line - 1].split())
    if (
        field not in {f"extern const u8 {name}[];", f"extern const char {name}[];"}
        or parse_declaration_source_tag(text, name) != address
        or parse_declaration_kind_tag(text, name) not in {"rodata", "unknown"}
    ):
        return None
    local = overlay_peer_storage(root, manifest, address, name, read)
    if (
        not local
        or local[1] != address
        or local[0].kind != "bin"
        or local[0].name != "header"
    ):
        return None
    exports = [
        path
        for path in manifest.support_sources
        if path.endswith("_symbols.c")
        and parse_weak_symbol_bindings(read(path).decode()).get(name) == address
    ]
    return exports[0] if len(exports) == 1 else None


def peer_object_reference(
    root, manifest, source, unit, name, destination, read, manifests, cache
):
    """Identify an unchanged overlay's declared pointer or interior table."""
    from harness.domain.mips import data_references
    from harness.domain.symbols import parse_weak_symbol_bindings
    from harness.domain.tags import (
        parse_declaration_kind_tag,
        parse_declaration_source_tag,
    )
    from harness.familiars.calls import local_header_site, unused_header_site
    from harness.common.lexicon import mask_c_text
    import re

    if manifest.kind != "emi":
        return None
    text = read(source).decode()
    site = local_header_site(unit, name, manifest)
    if not site and (unused := unused_header_site(unit, name)):
        from harness.familiars.calls import unused_mapped_prototype

        header, line = unused
        owners = [peer for peer in manifests.values() if header in peer.headers]
        if len(owners) != 1 or not source.endswith(".c"):
            return None
        peer = owners[0]

        def bindings(target):
            return load_target_bindings(
                root,
                target,
                read_file=lambda path: read(path.relative_to(root).as_posix()),
            )

        if name in bindings(manifest):
            return None
        mapped = bindings(peer)
        address = mapped.get(name)
        if address is None or address == destination:
            return None
        layout = parse_splat_text(
            read(peer.splat).decode(), peer.load_address, origin=peer.splat
        )
        span = layout.find_containing_boundary(address)
        if not unused_mapped_prototype(
            span, mapped, read(header).decode(), unit, {line: 1}, name, address
        ):
            return None
        return {"kind": "prototype", "address": address, "unused_header": header}
    header_array = False
    if (
        site
        and name == f"D_{destination:08X}"
        and name not in unit["unattributed_expansion"]
    ):
        key = "header-array", manifest.id.value, site, name
        if key not in cache:
            cache[key] = _header_array(root, manifest, site, name, destination, read)
        if export := cache[key]:
            if source == export and name in unit["assembly_mentions"]:
                return {
                    "kind": "export",
                    "address": destination,
                    "pointer_header": site[0],
                }
            if unused_header_site(unit, name) == site:
                return {
                    "kind": "declaration",
                    "address": destination,
                    "unused_header": site[0],
                }
            if name not in unit["assembly_mentions"]:
                return None
            authored, expanded = [
                {i: row[name] for i, row in unit[key].items() if name in row}
                for key in ("authored_counts", "expanded_counts")
            ]
            if authored != expanded or sum(authored.values()) != 1:
                return None
            header_array = True
    scalar = mapped_start = dispatch = string = raw_table = False
    matrix = array = None
    interior = False
    if header_array:
        address = destination
        ops = {"addiu"}
    elif site:
        header, line = site
        declaration = read(header).decode()
        address = parse_declaration_source_tag(declaration, name)
        field = mask_c_text(declaration).splitlines()[line - 1]
        if (
            name == f"D_{destination:08X}"
            and address in (None, destination)
            and re.fullmatch(rf"\s*extern\s+s32\s+{name}\[\];\s*", field)
        ):
            address = destination
            interior = True
        elif (
            not address
            or address % 4
            or parse_declaration_kind_tag(declaration, name) != "bss"
            or not re.fullmatch(
                rf"\s*extern\s+\w+\s*\*\s*{re.escape(name)}\s*;\s*", field
            )
        ):
            return None
        path = target_symbols_relative(manifest.id.value)
        rows = [
            row
            for row in parse_map(read(path).decode(), source=path)
            if row.canonical_name == name or row.address == address
        ]
        if (
            len(rows) != 1
            or rows[0].name != name
            or rows[0].address != address
            or rows[0].is_alias
        ):
            return None
        exports = [
            path
            for path in manifest.support_sources
            if path.endswith("_symbols.c")
            and parse_weak_symbol_bindings(read(path).decode()).get(name) == address
        ]
        if len(exports) != 1:
            return None
        if source == exports[0] and name in unit["assembly_mentions"]:
            return {"kind": "export", "address": address, "pointer_header": header}
        if unused_header_site(unit, name) == site:
            return {"kind": "declaration", "address": address, "unused_header": header}
        ops = {"addiu"} if interior else {"lw", "sw"}
    else:
        address = parse_declaration_source_tag(text, name)
        kind = parse_declaration_kind_tag(text, name)
        dispatch = name == f"D_{destination:08X}" and name in unit.get(
            "expanded_tables", ()
        )
        if name in unit["external_counts"] or (
            name in unit["unattributed_expansion"] and not dispatch
        ):
            return None
        masked = mask_c_text(text)
        if dispatch:
            declaration = re.search(rf"(?m)^extern (\w+) {name}\[\];", masked)
            if (
                not declaration
                or address not in (None, destination)
                or kind not in (None, "table")
                or not re.search(
                    rf"(?m)^typedef void \(\*{declaration[1]}\)\(void\);", masked
                )
            ):
                return None
        if name == f"D_{destination:08X}":
            matrix = re.search(
                rf"(?m)^extern s16 {name}\[([1-9]\d{{0,4}})\]\[2\];", masked
            )
        interior = (
            name == f"D_{destination:08X}"
            and address is None
            and kind is None
            and re.search(rf"(?m)^extern u8 {name}\[\];", masked)
        )
        string = (
            kind == "string"
            and address == destination
            and name == f"D_{destination:08X}"
            and bool(re.search(rf"(?m)^extern u8 {name}\[\];", masked))
        )
        if matrix or interior or dispatch:
            if address not in (None, destination) or kind not in (
                None,
                "data",
                "table",
            ):
                return None
            address = destination
        elif not address or (kind not in {"data", "table"} and not string):
            return None
        array = re.search(rf"(?m)^extern ([us](?:8|16)) {re.escape(name)}\[\];", masked)
        raw_table = bool(
            array
            and kind == "table"
            and name == f"D_{destination:08X}"
            and address == destination
        )
        scalar = kind == "data" and bool(
            re.search(rf"(?m)^extern \w+ {re.escape(name)};", masked)
        )
        if scalar or matrix or (array and name != f"D_{destination:08X}"):
            mapped = load_target_bindings(
                root,
                manifest,
                read_file=lambda path: read(path.relative_to(root).as_posix()),
            )
            mapped_start = mapped.get(name) == address
            if not mapped_start and not (
                scalar and name == f"D_{address:08X}" and name not in mapped
            ):
                return None
        elif not dispatch and (
            not array or name != f"D_{destination:08X}" or address != destination
        ):
            return None
        ops = (
            {"addiu"}
            if scalar or string or array and array[1] == "u8" and kind == "data"
            else set()
        )
    if name not in unit["assembly_mentions"]:
        return None
    layout = parse_splat_text(
        read(manifest.splat).decode(), manifest.load_address, origin=manifest.splat
    )
    region = layout.find_containing_boundary(address)
    if (not site or interior) and not (
        region
        and region.kind in {"textbin", "bin"}
        and region.source is None
        and region.virtual_end is not None
        and address < region.virtual_end
        and (
            region.virtual_start < address
            or mapped_start
            and region.name == name
            or raw_table
            and region.virtual_start == address
            and region.kind == "bin"
        )
    ):
        return None
    records = parse_function_records(text, validate_progress=False)
    if len(records) != 1 or records[0].kind != "function":
        return None
    record = records[0]
    body = layout.find_boundary_at(record.address)
    if not (
        body
        and body.kind == "c"
        and body.name == record.spelling
        and (
            body.source == source
            or body.source is None
            and sole_source_claim(root, manifest, record.address, source, read)
        )
    ):
        return None
    code = read(manifest.binary)[body.file_start : body.file_end]
    refs = [
        (offset, op) for offset, addr, _, op in data_references(code) if addr == address
    ]
    if dispatch:
        from harness.match.storage import _dispatch_prefix

        if (
            record.status != "exact"
            or region.kind != "textbin"
            or address + 8 > region.virtual_end
        ):
            return None
        if not any(
            (prefix := _dispatch_prefix(code, address, selector))
            and code
            == prefix + struct.pack("<4I", 0x8FBF0010, 0x27BD0018, 0x03E00008, 0)
            for selector in (0x90420001, 0x90420002)
        ):
            return None
        for pc in struct.unpack_from(
            "<II", read(manifest.binary), address - manifest.load_address
        ):
            entry = layout.find_boundary_at(pc)
            if not entry or not entry.is_function:
                return None
        return {
            "kind": "data",
            "address": address,
            "caller": record.address,
            "address_site": record.address + 36,
        }
    if header_array and (body.source != source or len(refs) != 1):
        return None
    if string:
        # A fixed-width glyph run need not have a terminator.
        start = address - manifest.load_address
        sample = read(manifest.binary)[start : start + 4]
        if (
            record.status != "exact"
            or not refs
            or address + 4 > region.virtual_end
            or len(sample) != 4
            or not all(32 <= c < 127 for c in sample)
        ):
            return None
    if (scalar or interior) and (record.status != "exact" or region.kind != "textbin"):
        return None
    if mapped_start and (
        record.status != "exact"
        or region.virtual_start != address
        or region.name != name
    ):
        return None
    if matrix:
        second = list(_indexed_loads(code, address + 2))
        if (
            address + 4 * int(matrix[1]) > region.virtual_end
            or not second
            or any(op != 33 for _, op in second)
        ):
            return None
    if raw_table and region.virtual_start == address:
        if record.status != "exact" or refs or array[1] != "u8":
            return None
    if array and array[1] == "s16":
        if not raw_table or record.status != "exact" or address % 2 or len(refs) != 1:
            return None
        ops = {"addiu"}
    if (array or matrix) and not refs and record.status in {"exact", "partial"}:
        indexed = list(_indexed_loads(code, address))
        opcode = 33 if matrix else {"s8": 32, "u8": 36, "u16": 37}[array[1]]
        if indexed and all(op == opcode for _, op in indexed):
            return {
                "kind": "data",
                "address": address,
                "caller": record.address,
                "address_site": record.address + indexed[0][0],
                "peer_accesses": [f"indexed-{opcode}"] * len(indexed),
            }
    if not site and region.kind != "textbin":
        return None
    if not refs or any(op not in ops for _, op in refs):
        return None
    return {
        "kind": "data",
        "address": address,
        "caller": record.address,
        "address_site": record.address + refs[0][0],
        "peer_accesses": [op for _, op in refs],
    }


def sole_source_claim(root, manifest, address, source, read):
    """Verify the unique manifest claim when a C boundary omits its path."""
    return [
        path
        for path, claimed_address in collect_manifest_source_addresses(
            root,
            manifest,
            read_source=lambda path: read(path.relative_to(root).as_posix()).decode(
                "utf-8"
            ),
        )
        if claimed_address == address
    ] == [root / source]


def _capture_data(manifest, payload, binary: bytes, functions: list[dict]) -> dict:
    sections = {}
    for member in functions:
        for placement in manifest.section_placements.get(member["address"], ()):
            if not any(
                placement.section == name or placement.section.startswith(name + ".")
                for name in (".data", ".rodata", ".rdata", ".sdata")
            ):
                raise ValueError("grouped data requires a reviewed initialized section")
            address, size = placement.address, placement.size
            if (
                not payload.load_address
                <= address
                < address + size
                <= payload.payload_end
            ):
                raise ValueError(
                    "grouped initialized data exceeds the original payload"
                )
            first = payload.binary_offset + address - payload.load_address
            section = {
                "section": placement.section,
                "address": address,
                "file_start": first,
                "original": binary[first : first + size],
            }
            previous = sections.get(placement.section)
            if previous is not None and any(
                previous[key] != value for key, value in section.items()
            ):
                raise ValueError("grouped members disagree on shared data placement")
            if previous is None:
                sections[placement.section] = {**section, "owners": []}
            sections[placement.section]["owners"].append(member["selector"])
    ranges = [
        (
            member["address"],
            member["address"] + len(member["original"]),
            member["symbol"],
        )
        for member in functions
    ] + [
        (section["address"], section["address"] + len(section["original"]), name)
        for name, section in sections.items()
    ]
    ranges.sort()
    for previous, following in zip(ranges, ranges[1:]):
        if previous[1] > following[0]:
            raise ValueError("grouped original function or data ranges overlap")
    return sections


def capture_members(
    root: Path, source: str, *, generation: ManifestGeneration | None = None
) -> dict:
    """Read complete current members from explicit ownership, metadata and Splat."""
    return capture_target_members(root, [source], generation=generation)[source]


def capture_target_members(
    root: Path, sources, *, generation: ManifestGeneration | None
) -> dict:
    """Share target facts only inside one watched batch of member reads."""
    owner = None
    sources = tuple(sources)
    for source in sources:
        current = owning_manifest(
            root, root / source, manifests=generation.manifests if generation else None
        )
        if current is None or source not in current.sources + current.support_sources:
            raise ValueError("grouped source requires one explicit lift owner")
        if owner is not None and owner != current:
            raise ValueError("member batch mixes target owners")
        owner = current
    if owner is None:
        return {}
    with InputBatch(root) as batch:
        inputs = {}

        @cache
        def sample(name):
            return batch.read(root / name, max_bytes=_LIMIT, single_link=True)

        def read(name: str, *, required: bool = True) -> bytes:
            state, content = sample(name)
            if required and content is None:
                raise ValueError(f"comparison input is absent: {name}")
            inputs[name] = state
            return content if content is not None else b""

        manifest_name = target_manifest_relative(owner.id.value)
        manifest = _parse_manifest(root / manifest_name, read(manifest_name))
        if manifest != owner:
            raise ValueError("grouped manifest changed during member discovery")
        binary = read(manifest.binary)
        if is_psx_exe(binary):
            validate_psx_header(
                binary, manifest.load_address, binary_name=manifest.binary
            )
        payload = payload_for(
            binary, manifest.load_address, binary_name=manifest.binary
        )
        if payload.payload_end > 0x100000000:
            raise ValueError("comparison target payload overflows 32-bit addresses")
        layout = parse_splat_text(
            read(manifest.splat).decode("utf-8"),
            manifest.load_address,
            origin=root / manifest.splat,
        )
        local_name = target_symbols_relative(manifest.id.value)
        local = parse_map(read(local_name).decode("utf-8"), source=local_name)
        bindings = load_target_bindings(
            root,
            manifest,
            manifests=generation.manifests if generation else None,
            read_file=lambda path: read(
                path.relative_to(root).as_posix(),
                required=path
                not in {
                    shared_symbols_path(root),
                    root / SDK_MAP_RELATIVE,
                },
            ),
        )
        local_by_name = {symbol.canonical_name: symbol.address for symbol in local}

        shared_inputs = inputs.copy()

        @cache
        def source_claims():
            claim_inputs = {}

            def read_claim(path):
                name = path.relative_to(root).as_posix()
                data = read(name)
                claim_inputs[name] = inputs[name]
                return data.decode("utf-8")

            claims = {}
            for path, addr in collect_manifest_source_addresses(
                root, manifest, read_source=read_claim
            ):
                claims.setdefault(addr, []).append(path)
            return claims, claim_inputs

        results = {}
        for source in sources:
            inputs = shared_inputs.copy()
            records = parse_function_records(read(source).decode("utf-8"))
            functions = []
            singleton_claims = set()
            selectors, names = set(), set()
            for record in records:
                address = record.address
                selector = f"{manifest.id.value}@0x{address:08X}"
                symbol = compiled_symbol_name(
                    root,
                    root / source,
                    address=address,
                    manifest=manifest,
                    layout=layout,
                    symbols=local,
                )
                if (
                    selector in selectors
                    or symbol in names
                    or local_by_name.get(symbol) != address
                    or record.kind == "function"
                    and symbol != record.spelling
                ):
                    raise ValueError(
                        "comparison member identity is duplicate or unbound"
                    )
                boundaries = [
                    boundary
                    for boundary in layout.boundaries
                    if boundary.virtual_start == address
                ]
                if not boundaries:
                    # Proposed-identity member without a reviewed boundary:
                    # there are no original bytes to compare natively.
                    continue
                if len(boundaries) != 1:
                    raise ValueError(
                        "comparison member requires one exact reviewed boundary"
                    )
                boundary = boundaries[0]
                singleton_source = (
                    boundary.source is None
                    and len(records) == 1
                    and record.kind == "function"
                    and boundary.name == symbol
                )
                if singleton_source:
                    claims, claim_inputs = source_claims()
                    inputs.update(claim_inputs)
                    if claims.get(address) != [root / source]:
                        raise ValueError(
                            "comparison member lacks one explicit source claim"
                        )
                    singleton_claims.add(address)
                size = boundary.virtual_size
                if (
                    boundary.kind != "c"
                    or boundary.source != source
                    and not singleton_source
                    or size is None
                    or size < 8
                    or size % 4
                    or address % 4
                    or boundary.file_size != size
                    or not payload.load_address
                    <= address
                    < address + size
                    <= payload.payload_end
                    or boundary.file_start
                    != payload.binary_offset + address - payload.load_address
                    or boundary.file_end != boundary.file_start + size
                ):
                    raise ValueError(
                        "comparison member has an invalid original byte range"
                    )
                original = binary[boundary.file_start : boundary.file_end]
                if len(original) != size:
                    raise ValueError("comparison original bytes are truncated")
                selectors.add(selector)
                names.add(symbol)
                functions.append(
                    {
                        "selector": selector,
                        "symbol": symbol,
                        "address": address,
                        "file_start": boundary.file_start,
                        "original": original,
                    }
                )
            claimed = singleton_claims | {
                boundary.virtual_start
                for boundary in layout.boundaries
                if boundary.kind == "c" and boundary.source == source
            }
            # Vacuous coverage passes: a source whose members are all proposed
            # identities without reviewed boundaries has nothing to compare.
            if claimed != {member["address"] for member in functions}:
                raise ValueError(
                    "comparison must cover every reviewed source group member"
                )
            data_sections = _capture_data(manifest, payload, binary, functions)
            results[source] = {
                "inputs": inputs,
                "target": manifest.id.value,
                "manifest": manifest,
                "binary": manifest.binary,
                "load_address": manifest.load_address,
                "section_placements": {
                    member["address"]: manifest.section_placements.get(
                        member["address"], ()
                    )
                    for member in functions
                },
                "bindings": bindings,
                "data_sections": data_sections,
                "functions": sorted(functions, key=lambda member: member["selector"]),
            }
    return results
