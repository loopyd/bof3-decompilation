"""Reviewed original storage and linkage facts for spelling-only data edits."""

from __future__ import annotations

import hashlib
import re
import struct
from pathlib import Path

from harness.common.lexicon import mask_c_text, direct_call_name, c_preprocessing_tokens
from harness.domain.layout import parse_splat_text
from harness.match.members import (
    resident_scalar,
    resident_scalar_binding,
    format_argument,
    table_format,
)
from harness.domain.psx import (
    is_psx_exe,
    payload_for,
    validate_psx_header,
    scratchpad_word,
)
from harness.domain.symbols import (
    load_target_bindings,
    map_path,
    parse_map,
    parse_weak_symbol_bindings,
    resolve_address_symbol,
)
from harness.domain.tags import parse_declaration_kind_tag, parse_declaration_source_tag

_INITIALIZED = {"data", "rodata", "rdata", "sdata", "textbin"}
_UNINITIALIZED = {"bss", "sbss"}


def _copies_handler_words(code, address, count, *, sparse):
    """Check original pointer loads for straight-line and looped stack copies."""
    high = (address + 0x8000) >> 16
    low = address & 0xFFFF
    for start, base in ((16, 6), (8, 5), (12, 6), (28, 6), (32, 6)):
        if code[start : start + 8] != struct.pack(
            "<II",
            0x3C000000 | base << 16 | high,
            0x24000000 | base << 21 | base << 16 | low,
        ):
            continue
        words = [w for (w,) in struct.iter_unpack("<I", code[start + 8 :])]
        if sparse and (start != 16 or count != 6):
            return False
        if base == 5:
            return count == 3 and words[:6] == [
                0x8CA20000,
                0x8CA30004,
                0x8CA40008,
                0xAFA20010,
                0xAFA30014,
                0xAFA40018,
            ]
        # The loop copies four pointers per pass through a2 and a3.
        # The delay slot advances a3 before the single trailing copy.
        if start == 12:
            return (
                count == 9
                and code[8:12] == struct.pack("<I", 0x27A70010)
                and words[:15]
                == [
                    0x24C80020,
                    0x8CC20000,
                    0x8CC30004,
                    0x8CC40008,
                    0x8CC5000C,
                    0xACE20000,
                    0xACE30004,
                    0xACE40008,
                    0xACE5000C,
                    0x24C60010,
                    0x14C8FFF6,
                    0x24E70010,
                    0x8CC20000,
                    0,
                    0xACE20000,
                ]
            )
        if start in (28, 32) or sparse:
            # The active-record and panel dispatchers copy three words at a time.
            copy = [
                0x8CC30000,
                0x8CC40004,
                0x8CC50008,
                0xAFA30010,
                0xAFA40014,
                0xAFA50018,
            ]
            if count == 4:
                copy.extend([0x8CC3000C, 0, 0xAFA3001C])
            elif count == 6:
                copy.extend(
                    [
                        0x8CC3000C,
                        0x8CC40010,
                        0x8CC50014,
                        0xAFA3001C,
                        0xAFA40020,
                        0xAFA50024,
                    ]
                )
            elif count != 3:
                return False
            copy.extend(
                [
                    0x90420002 if sparse else 0x90420001,
                    0,
                    0x00021080,
                    0x03A21021,
                    0x8C420010,
                ]
            )
            if sparse:
                copy.extend([0, 0x0040F809])
            return words[: len(copy)] == copy
        loads = [w & 0xFFFF for w in words if w >> 21 == (0x23 << 5 | base)]
        return loads[:count] == list(range(0, count * 4, 4))
    return False


def _copied_handlers(
    text, name, address, span, layout, binary, payload, code, *, header=None
):
    """Recognize a tagged one-array struct copied from an overlay's leading data."""
    from harness.domain.tags import (
        parse_declaration_kind_tag,
        parse_declaration_source_tag,
    )

    if (
        not span
        or span.kind != "bin"
        or span.name != ("header" if header is not None else "tabledata")
        or span.virtual_end is None
        or address % 4
    ):
        return None
    consumer = mask_c_text(text)
    if header is not None:
        text = header
    masked = mask_c_text(header) if header is not None else consumer
    declaration = re.search(rf"\bextern\s+(\w+)\s+{re.escape(name)}\s*;", masked)
    if not declaration:
        return None
    # A wrapped extern carries its tags on the closing line. Keep preceding
    # comments attached when normalizing the declaration for the tag parser.
    end = text.find("\n", declaration.end())
    tagged = (
        text[: declaration.start()]
        + declaration.group().replace("\n", " ")
        + text[declaration.end() : None if end < 0 else end]
    )
    if parse_declaration_source_tag(
        tagged, name
    ) != address or parse_declaration_kind_tag(tagged, name) not in {"table", "data"}:
        return None
    table = re.escape(declaration[1])
    if not re.search(rf"\b(?:handlers|table)\s*=\s*{re.escape(name)}\s*;", consumer):
        return None
    layout_match = re.search(
        rf"\btypedef\s+struct\s+{table}\s*\{{\s*(\w+)\s+handlers\[(\d+)\];\s*\}}\s*{table}\s*;",
        masked,
    )
    if layout_match and re.search(
        rf"\btypedef\s+void\s*\(\s*\*{re.escape(layout_match[1])}\s*\)\s*\(void\);",
        masked,
    ):
        count = int(layout_match[2])
    elif inline := re.search(
        rf"\btypedef\s+struct(?:\s+{table})?\s*\{{\s*void\s*\(\*handlers\[(\d+)\]\)\(void\);\s*\}}\s*{table}\s*;",
        masked,
    ):
        count = int(inline[1])
    else:
        return None
    end = address + count * 4
    if (
        not count
        or not payload.load_address
        <= span.virtual_start
        <= address
        < end
        <= span.virtual_end
        <= payload.payload_end
    ):
        return None
    offset = payload.binary_offset + address - payload.load_address
    data = binary[offset : offset + count * 4]
    # Sparse runs still copy every slot. Require a local destination for
    # every populated word and retain the zero slots in the byte identity.
    if not any(data):
        return None
    sparse = False
    for (target,) in struct.iter_unpack("<I", data):
        if not target:
            sparse = True
            continue
        entry = layout.find_boundary_at(target)
        if (
            not entry
            or not entry.is_function
            or entry.virtual_end is None
            or entry.virtual_end > payload.payload_end
        ):
            return None
    if not _copies_handler_words(code, address, count, sparse=sparse):
        return None
    return {"size": len(data), "original_sha256": hashlib.sha256(data).hexdigest()}


def _interior_reference(text, name, address, records, layout, binary, payload, source):
    """Match an indexed handler load or an address stored into a work record."""
    if len(records) != 1 or records[0].kind != "function":
        return False
    body = layout.find_boundary_at(records[0].address)
    if (
        not body
        or body.kind != "c"
        or body.source not in (None, source)
        or body.virtual_end is None
        or not payload.load_address
        <= body.virtual_start
        < body.virtual_end
        <= payload.payload_end
    ):
        return False
    start = payload.binary_offset + body.virtual_start - payload.load_address
    code = binary[start : start + body.virtual_end - body.virtual_start]
    high = ((address + 0x8000) >> 16) & 0xFFFF
    low = address & 0xFFFF
    masked = mask_c_text(text)
    handler = re.search(rf"(?m)^\s*extern (\w+) {name}\[\];", masked)
    if (
        handler
        and re.search(rf"typedef void\s*\(\*{handler[1]}\)\(void\);", masked)
        and re.search(rf"(?m)^\s*{name}\[\w+\]\(\);", masked)
    ):
        pattern = struct.pack(
            "<6I", 0x3C010000 | high, 0x00240821, 0x8C220000 | low, 0, 0x0040F809, 0
        )
    elif (
        re.search(rf"(?m)^\s*extern u8 {name};", masked)
        and (
            store := re.search(
                rf"FIELD_REF\(void \*, \w+, (0x[0-9A-Fa-f]+)u\) = &{name};", masked
            )
        )
        and int(store[1], 16) < 0x8000
    ):
        pattern = struct.pack(
            "<3I", 0x3C020000 | high, 0x24420000 | low, 0xAC620000 | int(store[1], 16)
        )
    else:
        return False
    return code.count(pattern) == 1 and code.index(pattern) % 4 == 0


def format_alias(root, manifest, unit, source, name, address, read):
    """Check a read-only header string and its argument load in another image."""
    from harness.domain.functions import parse_function_records
    from harness.domain.tags import parse_declaration_source_tag
    from harness.familiars.calls import local_header_site

    site = local_header_site(unit, name, manifest)
    if (
        not site
        or name in unit["dependency_mentions"]
        or name in unit["unattributed_expansion"]
    ):
        return None
    path, line = site
    header = read(path).decode()
    lexical = mask_c_text(header)
    if (
        len(re.findall(rf"\b{name}\b", lexical)) != 1
        or not re.fullmatch(
            rf"\s*extern\s+u8\s+{name}\[\];\s*", lexical.splitlines()[line - 1]
        )
        or parse_declaration_source_tag(header, name) != address
    ):
        return None
    authored, expanded = [
        {int(n): row[name] for n, row in unit[key].items() if name in row}
        for key in ("authored_counts", "expanded_counts")
    ]
    if authored != expanded:
        return None
    if (
        not authored
        and name not in unit["assembly_mentions"]
        and name not in unit["mentions"]
    ):
        return {"kind": "declaration", "address": address}
    if list(authored.values()) != [1] or name not in unit["assembly_mentions"]:
        return None
    text = read(source).decode()
    use = next(iter(authored))
    records = parse_function_records(text, validate_progress=False)
    if (
        len(records) != 1
        or records[0].status != "exact"
        or records[0].kind != "function"
        or records[0].line >= use
        or not re.fullmatch(
            rf"\s*sprintf\(\w+, \(const char\*\){name}, \w+\);",
            mask_c_text(text).splitlines()[use - 1],
        )
    ):
        return None
    caller = records[0].address
    layout = parse_splat_text(
        read(manifest.splat).decode(), manifest.load_address, origin=manifest.splat
    )
    body = layout.find_boundary_at(caller)
    if (
        not body
        or body.kind != "c"
        or body.source not in (None, source)
        or not body.virtual_end
    ):
        return None
    code = read(manifest.binary)[
        caller - manifest.load_address : body.virtual_end - manifest.load_address
    ]
    bindings = load_target_bindings(
        root, manifest, read_file=lambda path: read(path.relative_to(root).as_posix())
    )
    if not format_argument(code, caller, address, bindings):
        return None
    return {"kind": "data", "address": address, "caller": caller, "format_string": True}


def retained_import_references(original, compiled, imports):
    """Pair a partial caller's local loads by resolved import and access kind."""
    from harness.domain.mips import doubled_index_loads

    refs = {}
    from harness.match.members import paired_object_accesses

    for name, access in paired_object_accesses(original, compiled, imports).items():
        refs.setdefault(name, access)
    before = doubled_index_loads(original, width=2)
    if before:
        after = doubled_index_loads(compiled, width=2)
        for address, sites in before.items():
            name = f"D_{address:08X}"
            other = after.get(address, ())
            if imports.get(name) == address and len(sites) == len(other) == 1:
                refs[name] = {"original_lhu": sites[0], "compiled_lhu": other[0]}
    return refs


def collateral_spellings(
    scope, labels, supplier_names, requested, replacements, rows, new_names, peers
):
    """Find possible peer aliases without claiming a supplier's own map entries."""
    destination = scope[1]
    replacements = set(replacements)
    aliases = labels - supplier_names - requested - replacements
    for peer, entries in peers.items():
        if peer != scope[0]:
            aliases.update(entries.keys() & replacements)
    data = f"D_{destination:08X}"
    function = f"func_{destination:08X}"
    if (
        data not in requested
        and data not in replacements
        and not any(row.name == data for row in rows)
    ):
        aliases.add(data)
    if function not in requested | new_names and not any(
        row.name == function for row in rows
    ):
        aliases.add(function)
    return aliases


def local_caller_claims(
    root,
    manifest,
    units,
    authored,
    entry,
    destination,
    read_input,
    functions,
    export,
    owners,
):
    """Require all original sites in each unit to belong to one proven caller."""
    owner = manifest.id.value
    verified = {}
    if export:
        name, origin = export
        if name != entry or owners.get(origin) != owner:
            return None
        functions = {**functions, entry: destination}
        binding = local_alias_claim(
            root,
            manifest,
            origin,
            units[origin],
            entry,
            destination,
            read_input,
            functions=functions,
            require_storage=True,
        )
        if binding != {"kind": "export", "address": destination}:
            return None
        verified[origin] = {"owner": owner, **binding}
    for source in sorted({row["source"] for row in authored}):
        sites = [row for row in authored if row["source"] == source]
        claim = local_alias_claim(
            root,
            manifest,
            source,
            units[source],
            entry,
            destination,
            read_input,
            functions=functions,
            require_storage=True,
        )
        if not (
            claim
            and claim["kind"] == "call"
            and all(claim["caller"] == row["function"] for row in sites)
            and claim["sites"] == [row["site"] for row in sites]
            and claim["address"] == destination
        ):
            return None
        verified[source] = {"owner": owner, **claim}
    return verified


def _handler_array_alias(root, manifest, source, unit, name, read_input, cache):
    from harness.familiars.calls import local_header_site, unused_header_site

    external = name in unit["external_counts"]
    if external:
        site = local_header_site(unit, name, manifest)
        if not site:
            return None
        path, line = site
    else:
        path, line = source, None
    key = manifest.id.value, path, line, name
    if key not in cache:
        text = read_input(path).decode()
        masked = mask_c_text(text)
        matches = list(
            re.finditer(
                rf"(?m)^[ \t]*extern\s+(?:void\s*\(\*{name}\[\]\)\(void\)|(\w+)\s+{name}\[\]);",
                masked,
            )
        )
        if len(matches) != 1:
            return None
        decl = matches[0]
        if line and masked.count("\n", 0, decl.start()) + 1 != line:
            return None
        if decl[1] and not re.search(
            rf"(?m)^[ \t]*typedef void \(\*{decl[1]}\)\(void\);", masked
        ):
            return None
        address = parse_declaration_source_tag(text, name)
        if address is None or parse_declaration_kind_tag(text, name) not in {
            "table",
            "data",
            "rodata",
            "unknown",
        }:
            return None
        try:
            storage = capture_peer_storage(root, manifest, address, name, read_input)
        except ValueError:
            return None
        if (
            storage["aliases"]
            or not storage["original_sha256"]
            or storage["size"] < 4
            or storage["size"] % 4
        ):
            return None
        cache[key] = address, storage
    address, storage = cache[key]
    if external and unused_header_site(unit, name) == site:
        return {"kind": "declaration", "address": address, "unused_header": path}
    authored = {k: v[name] for k, v in unit["authored_counts"].items() if name in v}
    expanded = {k: v[name] for k, v in unit["expanded_counts"].items() if name in v}
    if name not in unit["assembly_mentions"]:
        if (
            not external
            and name in unit.get("unused_declarations", {})
            and authored == expanded
            and sum(authored.values()) == 1
            and name not in unit["unattributed_expansion"]
        ):
            return {"kind": "declaration", "address": address, "unused_table": True}
        return None
    if not expanded and source in manifest.support_sources:
        if (
            not external
            or expanded
            or sum(authored.values()) != 1
            or parse_weak_symbol_bindings(read_input(source).decode()).get(name)
            != address
        ):
            return None
    elif authored != expanded or sum(authored.values()) != (1 if external else 2):
        return None
    elif name not in unit.get("expanded_tables", ()):
        if name in unit["unattributed_expansion"] or not re.search(
            rf"(?m)^[ \t]*{name}\[\w+\[\d+\]\]\(\);",
            mask_c_text(read_input(source).decode()),
        ):
            return None
    return {"kind": "data", "address": address, "storage": storage, "label": name}


def load_alias_context(root, manifest, read_input, *, manifests=None):
    """Resolve collateral declarations against one owner's layout and maps."""
    layout = parse_splat_text(
        read_input(manifest.splat).decode(),
        manifest.load_address,
        origin=manifest.splat,
    )
    bindings = load_target_bindings(
        root,
        manifest,
        manifests=manifests,
        read_file=lambda path: read_input(path.relative_to(root).as_posix()),
    )
    return layout, bindings


def local_alias_claim(
    root,
    manifest,
    source,
    unit,
    name,
    destination,
    read_input,
    *,
    functions,
    require_storage=False,
    external_width=None,
    direct_only=False,
    table_cache=None,
    alias_context=None,
):
    """Classify a collateral spelling. The combined proof checks both native views."""
    from harness.domain.functions import parse_function_records
    from harness.domain.mips import static_jals
    from harness.domain.symbols import parse_weak_symbol_bindings
    from harness.domain.tags import (
        parse_declaration_kind_tag,
        parse_declaration_source_tag,
    )
    from harness.familiars.calls import (
        unused_mapped_prototype,
        has_local_prototype,
        unused_header_site,
    )
    from harness.match.members import interior_storage_base, sole_source_claim

    if not source.endswith(".c") or name in unit["dependency_mentions"]:
        return None
    function = functions.get(name)
    if (
        function is None
        and table_cache is not None
        and not name.startswith(("D_", "func_"))
    ):
        if require_storage:
            from harness.match.members import local_string_alias

            if alias := local_string_alias(
                root, manifest, source, unit, name, destination, read_input, table_cache
            ):
                return alias
        alias = _handler_array_alias(
            root, manifest, source, unit, name, read_input, table_cache
        )
        if alias and (
            require_storage or (alias["address"] != destination and "storage" in alias)
        ):
            return alias
    if name in unit["external_counts"]:
        if (
            function is None
            and external_width
            and name == f"D_{destination:08X}"
            and (site := unused_header_site(unit, name))
        ):
            header, line = site
            rows = read_input(header).decode().splitlines()
            from harness.match.members import scalar_width

            if (
                0 < line <= len(rows)
                and scalar_width(mask_c_text(rows[line - 1]), name) == external_width
            ):
                return {"kind": "declaration", "address": destination}
        if function is None or not has_local_prototype(
            unit, name, manifest, read_input, typed_argument=require_storage
        ):
            return None
        if name not in unit["assembly_mentions"]:
            if name in unit["mentions"] or name in unit["unattributed_expansion"]:
                return None
            return {"kind": "prototype", "address": function}
    text = read_input(source).decode()
    layout, bindings = (
        alias_context(manifest.id.value)
        if alias_context is not None
        else load_alias_context(root, manifest, read_input)
    )
    address = bindings.get(name, resolve_address_symbol(name))
    if address is None:
        return None
    lines = {
        line: row[name] for line, row in unit["authored_counts"].items() if name in row
    }
    if not lines:
        return None
    span = layout.find_containing_boundary(address)
    if (
        require_storage
        and source == manifest.psyq_source
        and name in unit["assembly_mentions"]
        and address == destination
        and span
        and span.kind == "rodata"
        and span.name == name
        and span.virtual_start == address
        and span.virtual_end is not None
        and span.virtual_end > address
        and bindings.get(name) == address
        and len(lines) == 2
        and sum(lines.values()) == 2
    ):
        decl, export = sorted(map(int, lines))
        rows = text.splitlines()
        if (
            decl > 1
            and export == decl + 1
            and rows[decl - 2] == f"/* @source 0x{address:08X} */"
            and rows[decl - 1] == f"extern u8 {name}[];"
            and rows[export - 1] == f"WEAK_SYMBOL_AT({name}, 0x{address:08X});"
            and {
                int(k): v[name] for k, v in unit["expanded_counts"].items() if name in v
            }
            == {decl: 1}
        ):
            return {"kind": "export", "address": address, "rodata": True}
    if (
        name in unit["assembly_mentions"]
        and source in manifest.support_sources
        and (
            sum(lines.values()) == 1
            and (
                name not in unit["expanded_mentions"]
                # The sole external mention passed has_local_prototype above.
                or (
                    require_storage
                    and function == address
                    and unit["external_counts"].get(name) == 1
                    and name not in unit["unattributed_expansion"]
                    and not any(name in row for row in unit["expanded_counts"].values())
                )
            )
            and parse_weak_symbol_bindings(text).get(name) == address
            and (
                function == address
                or (span and span.kind in _INITIALIZED)
                or (
                    external_width
                    and address == destination
                    and name == f"D_{address:08X}"
                    and bindings.get(name) == address
                    and manifest.kind == "executable"
                    and source in manifest.support_sources
                    and span
                    and span.kind == "bin"
                    and address + external_width <= span.virtual_end
                )
                # A reviewed weak-symbol binding tracks a payload address the
                # target names but has not lifted: the owner's symbol map and
                # the support-file WEAK_SYMBOL_AT agree and the address lies
                # inside a layout segment, although no function boundary is
                # assigned there.
                or (
                    function is None
                    and bindings.get(name) == address
                    and span
                    and span.virtual_start <= address
                    and (span.virtual_end is None or address < span.virtual_end)
                )
            )
        )
    ):
        if (
            require_storage
            and function is None
            and span
            and span.kind == "textbin"
            and span.name == name
            and span.virtual_start == address
            and address != destination
        ):
            storage = capture_peer_storage(root, manifest, address, name, read_input)
            if not storage["aliases"] and storage["original_sha256"]:
                return {
                    "kind": "export",
                    "address": address,
                    "storage": storage,
                    "label": name,
                }
        claim = {"kind": "export", "address": address}
        if (
            function is None
            and bindings.get(name) == address
            and span
            and span.virtual_start <= address
            and (span.virtual_end is None or address < span.virtual_end)
        ):
            # The owner's symbol map and this weak binding agree on a payload
            # address that carries no established function boundary. Mark it so
            # the preservation gate keeps the tracked binding.
            claim["unlifted_binding"] = True
        return claim
    expanded = {
        line: row[name] for line, row in unit["expanded_counts"].items() if name in row
    }
    calls = unit.get("expanded_calls", {}).get(name)
    if calls:
        if (
            function != address
            or name in unit["external_counts"]
            or name not in unit["assembly_mentions"]
            or len(lines) != 2
            or sorted(lines.values()) != [1, 1]
            or expanded.keys() != lines.keys()
            or expanded[min(lines, key=int)] != 1
            or expanded[max(lines, key=int)] != len(calls)
        ):
            return None
    elif lines != expanded:
        return None
    if name not in unit["assembly_mentions"]:
        if (
            require_storage
            and function == address
            and address != destination
            and unused_mapped_prototype(
                span, bindings, text, unit, lines, name, address
            )
        ):
            return {"kind": "prototype", "address": address}
        if (
            name == f"D_{destination:08X}"
            and address == destination
            and external_width
            and name not in unit["unattributed_expansion"]
            and sum(lines.values()) == 1
            and parse_declaration_source_tag(text, name) == address
        ):
            return {"kind": "declaration", "address": address}
        if (
            unit["unused_declarations"].get(name) == address
            and span
            and span.kind in _INITIALIZED
        ):
            facts = capture_data_binding(root, manifest, address, name, read_input)
            if facts["original_sha256"] and not facts["aliases"]:
                return {"kind": "declaration", "address": address}
        return None
    records = parse_function_records(text, validate_progress=False)
    if (
        require_storage
        and function is None
        and address == destination
        and not address & 1
        and name == f"D_{address:08X}"
        and name not in bindings
        and name not in unit["external_counts"]
        and name not in unit["unattributed_expansion"]
        and not calls
        and span
        and span.kind == "textbin"
        and not span.source
        and span.virtual_end
        and span.virtual_start < address <= span.virtual_end - 2
        and len(records) == 1
        and records[0].kind == "function"
        and records[0].status in {"exact", "partial"}
        and len(lines) == 2
        and all(count == 1 for count in lines.values())
        and parse_declaration_source_tag(text, name) == address
        and parse_declaration_kind_tag(text, name) in {"table", "data"}
    ):
        from harness.domain.mips import doubled_index_loads

        body = layout.find_boundary_at(records[0].address)
        declaration, use = sorted(map(int, lines))
        lexical = mask_c_text(text).splitlines()
        if (
            body
            and body.kind == "c"
            and body.source == source
            and body.file_end
            and body.name == records[0].spelling
            and declaration < records[0].line <= use
            and (
                decl := re.fullmatch(
                    rf"extern u(8|16) {name}\[\];", lexical[declaration - 1].strip()
                )
            )
            and (decl[1] == "16" or records[0].status == "exact")
            and re.search(
                rf"(?<![=!<>])=\s*{name}\[[a-zA-Z_]\w*"
                + (r"\s*\*\s*2" if decl[1] == "8" else "")
                + r"\];\s*$",
                lexical[use - 1],
            )
        ):
            binary = read_input(manifest.binary)
            code = binary[body.file_start : body.file_end]
            sites = doubled_index_loads(code, width=int(decl[1]) // 8).get(address, ())
            if span.file_end and span.file_end <= len(binary) and len(sites) == 1:
                return {
                    "kind": "data",
                    "address": address,
                    "caller": body.virtual_start,
                    "address_site": body.virtual_start + sites[0],
                    "indexed_halfword": decl[1] == "16",
                }
    interior = (
        require_storage
        and address == destination
        and name == f"D_{address:08X}"
        and name not in bindings
        and span
        and span.kind in _INITIALIZED
        and span.virtual_start < address
        and len(lines) == 2
        and lines == expanded
        and all(count == 1 for count in lines.values())
        and parse_declaration_source_tag(text, name) == address
        and parse_declaration_kind_tag(text, name) == "data"
    )
    if (
        name in unit["unattributed_expansion"]
        and not calls
        and name not in unit.get("expanded_tables", ())
        and unit.get("expanded_definitions", {}).get(name) != address
        and not interior
    ):
        return None
    # An unchanged raw scalar in another overlay can use the same external
    # address for a different purpose. Require both native relocations and
    # exact code or matching static references in an unchanged partial.
    if (
        external_width
        and address == destination
        and name == f"D_{address:08X}"
        and function is None
        and span is None
        and not calls
        and name not in unit["unattributed_expansion"]
        and name not in unit["external_counts"]
        and len(records) == 1
        and records[0].kind == "function"
        and records[0].status in {"exact", "partial"}
        and len(lines) >= 2
    ):
        record = records[0]
        body = layout.find_boundary_at(record.address)
        declaration = min(map(int, lines))
        if (
            body
            and body.kind == "c"
            and body.name == record.spelling
            and (
                body.source == source
                or body.source is None
                and sole_source_claim(
                    root, manifest, record.address, source, read_input
                )
            )
            and declaration < record.line
            and re.fullmatch(
                rf"\s*extern\s+(?:volatile\s+)?[us]{external_width * 8}\s+{name}(?:\[\])?\s*;\s*",
                mask_c_text(text).splitlines()[declaration - 1],
            )
            and parse_declaration_source_tag(text, name) in (None, address)
            and all(
                int(line) == declaration or int(line) >= record.line for line in lines
            )
        ):
            return {
                "kind": "data",
                "address": address,
                "caller": record.address,
                "scalar_width": external_width,
            }
    for record in records:
        if (record.kind == "function" and record.spelling == name) or (
            record.kind == "template"
            and unit.get("expanded_definitions", {}).get(name) == record.address
        ):
            if (
                sum(lines.values()) == 1
                and span
                and span.kind == "c"
                and span.name == name
                and span.virtual_start == record.address == address
                and function == address
                and span.source in (None, source)
                and bindings.get(name) == address
            ):
                return {"kind": "function", "address": address}
            return None
    binary = read_input(manifest.binary)
    payload = payload_for(binary, manifest.load_address, binary_name=manifest.binary)
    if (
        span
        and span.kind in _INITIALIZED
        and span.virtual_end is not None
        and (
            manifest.load_address
            <= span.virtual_start
            <= address
            < span.virtual_end
            <= payload.payload_end
        )
    ):
        if name in unit.get("expanded_tables", ()) or (
            address == destination
            and parse_declaration_source_tag(text, name) == address
            and parse_declaration_kind_tag(text, name) in {"table", "data", "rodata"}
        ):
            claim = {"kind": "data", "address": address}
            if require_storage:
                if address != destination and (
                    bindings.get(name) != address
                    or name not in unit.get("expanded_tables", ())
                    or parse_declaration_source_tag(text, name) != address
                    or parse_declaration_kind_tag(text, name)
                    not in {"table", "data", "rodata"}
                ):
                    return None
                base, label = address, name
                if name not in bindings:
                    # An offset into another overlay's pointer table can share
                    # the numeric address of the function being renamed.
                    masked = mask_c_text(text)
                    tagged = parse_declaration_source_tag(
                        text, name
                    ) == address and parse_declaration_kind_tag(text, name) in {
                        "data",
                        "table",
                    }
                    table = re.search(
                        rf"(?m)^[ \t]*extern void \(\*{name}\[\]\)\(void\);", masked
                    )
                    # The previous declaration's trailing tag belongs to
                    # that declaration. An include can also precede the table.
                    preceding = masked[: table.start()].rstrip() if table else ""
                    bare = (
                        table
                        and (preceding.endswith(";") or preceding.endswith("#include"))
                        and not text[table.end() :].partition("\n")[0].strip()
                        and not any(
                            tag
                            in text[len(preceding) : table.start()].partition("\n")[2]
                            for tag in ("@kind", "@source")
                        )
                    )
                    dispatcher = name in unit.get("expanded_tables", ()) and (
                        tagged or bare
                    )
                    direct = tagged and re.search(
                        rf"(?m)^\s*{name}\[[^;]+\]\(\);", masked
                    )
                    cursor = tagged and re.search(
                        rf"(?m)^\s*extern u16 \*{name};", masked
                    )
                    verified = interior and _interior_reference(
                        text, name, address, records, layout, binary, payload, source
                    )
                    if (
                        not span.name
                        or name != f"D_{address:08X}"
                        or address & 3
                        or (
                            name in unit["unattributed_expansion"]
                            and not verified
                            and not dispatcher
                        )
                        or not (table and (dispatcher or direct) or cursor or verified)
                    ):
                        return None
                    base, label = interior_storage_base(span, bindings, address)
                storage = capture_peer_storage(root, manifest, base, label, read_input)
                if (
                    not storage["original_sha256"]
                    or storage["aliases"]
                    or address + 4 > base + storage["size"]
                ):
                    return None
                claim.update(storage=storage, label=label)
            return claim
    copied = address == destination and span and span.kind == "bin"
    if (
        not copied
        and function != address
        and (
            address == destination
            or parse_declaration_source_tag(text, name) != address
        )
    ):
        return None
    header = name in unit["external_counts"]
    repeated = function == address and len(lines) > (1 if header else 2)
    if (
        len(records) != 1
        or (
            not repeated and len(lines) != (1 if name in unit["external_counts"] else 2)
        )
        or any(count != 1 for count in lines.values())
    ):
        return None
    record = records[0]
    body = layout.find_boundary_at(record.address)
    if (
        not body
        or not body.is_function
        or body.virtual_end is None
        or not payload.load_address
        <= record.address
        < body.virtual_end
        <= payload.payload_end
    ):
        return None
    offset = payload.binary_offset + record.address - payload.load_address
    code = binary[offset : offset + body.virtual_end - record.address]
    if copied:
        if (
            require_storage
            and function is None
            and bindings.get(name) == address
            and name in unit.get("expanded_tables", ())
            and name in unit["assembly_mentions"]
            and not header
            and lines == expanded
            and record.status == "exact"
            and body.kind == "c"
            and body.source == source
            and span.virtual_end
            and not address % 4
            and address + 4 <= span.virtual_end <= payload.payload_end
            and parse_declaration_source_tag(text, name) == address
            and parse_declaration_kind_tag(text, name) in {"data", "table"}
            and re.search(
                rf"extern void \(\*{re.escape(name)}\[\]\)\(void\);", mask_c_text(text)
            )
            and len(code) == 68
        ):
            selector = struct.unpack_from("<I", code, 16)[0]
            offset = payload.binary_offset + address - payload.load_address
            first = layout.find_boundary_at(struct.unpack_from("<I", binary, offset)[0])
            if (
                selector >> 16 == 0x9042
                and code[:52] == _dispatch_prefix(code, address, selector)
                and first
                and first.is_function
            ):
                return {
                    "kind": "data",
                    "address": address,
                    "caller": record.address,
                    "address_site": record.address + 36,
                }
        table = _copied_handlers(
            text, name, address, span, layout, binary, payload, code
        )
        if table and body.kind == "c" and body.source in (None, source):
            return {
                "kind": "data",
                "address": address,
                "copy": table,
                "caller": record.address,
            }
        return None
    mapped_function = (
        span
        and span.kind == "c"
        and span.name == name
        and span.virtual_start == address
        and bindings.get(name) == address
        and record.status == "exact"
    )
    local_hook = mapped_function and manifest.kind == "emi"
    if (
        require_storage
        and function == address
        and (
            mapped_function
            or address != destination
            or (
                span
                and span.kind == "asm"
                and span.source is None
                and span.virtual_start == address
                and span.name == name
                and bindings.get(name) == address
            )
        )
        and len(lines) == 2
    ):
        # A pointer in a local initializer is an import, not a direct call.
        masked = mask_c_text(text)
        lexical = masked.splitlines()
        first, last = sorted(map(int, lines))
        proto = lexical[first - 1]
        if proto.rstrip().endswith("("):
            proto += " " + lexical[first]
        assignment = lexical[last - 1]
        if lexical[last - 2].rstrip().endswith("="):
            assignment = lexical[last - 2] + " " + assignment
        from harness.match.members import stack_handler_slot

        if (
            body.kind == "c"
            and body.source in (None, source)
            and record.status == "exact"
        ):
            slot = stack_handler_slot(
                masked,
                code,
                name,
                address,
                pair_allowed=address != destination
                or span.kind == "asm"
                or mapped_function,
            )
            if slot is not None:
                return {
                    "kind": "pointer",
                    "address": address,
                    "caller": record.address,
                    "stack_slot": slot,
                }
        if (
            (
                name == f"func_{destination:08X}"
                and address == destination
                or mapped_function
                or (
                    span
                    and span.kind == "asm"
                    and span.name == name
                    and span.virtual_start == address
                    and bindings.get(name) == address
                    and record.status == "exact"
                )
                or (
                    address == destination
                    and record.status == "exact"
                    and parse_declaration_source_tag(text, name) == address
                )
            )
            and body.kind == "c"
            and body.source in (None, source)
            and record.kind == "function"
            and int(min(lines, key=int)) < record.line <= int(max(lines, key=int))
            and (
                prototype := re.fullmatch(
                    rf"\s*(void|s32)\s+{name}\s*\(\s*(void|u8(?:\s+\w+)?)\s*\)\s*;\s*",
                    proto,
                )
            )
            and (
                store := re.fullmatch(
                    rf"\s*(D_[0-9A-F]{{8}})\s*=\s*(?:\((\w+)\))?{name};\s*",
                    assignment,
                )
            )
        ):
            slot = resolve_address_symbol(store[1])
            if (
                slot is not None
                and not slot & 3
                and parse_declaration_source_tag(text, store[1]) == slot
                and bindings.get(store[1], slot) == slot
                and (decl := re.search(rf"(?m)^extern (\w+) {store[1]};", masked))
                and (
                    prototype.groups() == ("void", "void")
                    and store[2] is None
                    and (address != destination or span.kind == "asm" or local_hook)
                    or store[2] == decl[1]
                    and (
                        local_hook
                        and prototype.groups() == ("s32", "void")
                        or manifest.kind == "emi"
                        and record.status == "exact"
                        and span.kind == "asm"
                        and address == destination
                        and prototype[2].startswith("u8")
                    )
                )
                and re.search(rf"typedef void\s*\(\*{decl[1]}\)\(void\);", masked)
            ):
                words = struct.pack(
                    "<4I",
                    0x3C020000 | (((address + 0x8000) >> 16) & 0xFFFF),
                    0x24420000 | (address & 0xFFFF),
                    0x3C010000 | (((slot + 0x8000) >> 16) & 0xFFFF),
                    0xAC220000 | (slot & 0xFFFF),
                )
                if code.count(words) == 1 and code.index(words) % 4 == 0:
                    return {
                        "kind": "pointer",
                        "address": address,
                        "caller": record.address,
                        "slot": store[1],
                        "slot_address": slot,
                    }
    sites = [
        pc for pc, target in static_jals(code, record.address) if target == address
    ]
    line = max(map(int, lines))
    if calls:
        if (
            record.kind != "template"
            or body.kind != "c"
            or body.source not in (None, source)
            or len(sites) != len(calls)
            or not int(min(lines, key=int)) < record.line <= line
        ):
            return None
    elif repeated or direct_only:
        # Literal calls need one original JAL and one native relocation
        # on each reviewed source line, in addition to the prototype.
        lexical = mask_c_text(text).splitlines()
        calls = sorted(map(int, lines))
        prototype = 0 if header else calls.pop(0)

        from harness.common.lexicon import statement_at

        typed = not header and re.fullmatch(
            rf"\s*(?:extern\s+)?(?:[us](?:8|16|32)|int)\s+{re.escape(name)}\([^;{{}}]*\);\s*",
            statement_at(lexical, prototype),
        )

        def literal_call(line):
            tokens = c_preprocessing_tokens(statement_at(lexical, line))
            if typed:
                if tokens[:2] == ("if", "(") and tokens[-4:] in (
                    ("==", "0", ")", "{"),
                    ("!=", "0", ")", "{"),
                ):
                    inner = tokens[2:-4]
                    if direct_call_name((*inner, ";")) == name:
                        return True
                    # The condition masks or casts the call, e.g.
                    # (NAME() & 0xFF) == 0 or (u8)NAME() == 0. NAME is
                    # called exactly once inside the condition expression.
                    return inner.count(name) == 1 and any(
                        inner[i] == name and inner[i + 1] == "("
                        for i in range(len(inner) - 1)
                    )
                if len(tokens) > 2 and tokens[0].isidentifier() and tokens[1] == "=":
                    tokens = tokens[2:]
            return direct_call_name(tokens) == name

        if (
            record.kind != "function"
            or body.kind != "c"
            or body.source not in (None, source)
            or len(sites) != len(calls)
            or not prototype < record.line <= calls[0]
            or (
                not header
                and not typed
                and not re.fullmatch(
                    rf"\s*(?:extern\s+)?void\s+{re.escape(name)}\([^;{{}}]*\);\s*",
                    statement_at(lexical, prototype),
                )
            )
        ):
            return None
        if not all(map(literal_call, calls)):
            from harness.familiars.calls import paired_condition_line

            if (
                not header
                or direct_only
                or not paired_condition_line(lexical, calls, name)
            ):
                return None
            calls = [calls[0]] * 2
    else:
        from harness.familiars.calls import condition_call_line

        if len(sites) != 1 or not (line := condition_call_line(text, line, name)):
            return None
    return {
        "kind": "call",
        "address": address,
        "caller": record.address,
        "sites": sites,
        "lines": calls or [line],
    }


def independent_data_address(
    root, manifest, spelling, supplier_address, read_input, *, manifests=None
):
    """Resolve a distinct initialized object in the consumer's own mapped image."""
    name = map_path(root, manifest.id.value).relative_to(root).as_posix()
    rows = parse_map(read_input(name).decode(), source=name)
    local = [row for row in rows if row.name == spelling and not row.is_alias]
    if len(local) != 1 or local[0].address == supplier_address or local[0].is_raw:
        return None
    address = local[0].address
    facts = capture_data_binding(
        root, manifest, address, spelling, read_input, manifests=manifests
    )
    if facts["original_sha256"] is None or facts["aliases"] or facts["type"]:
        return None
    return address


def _stack_dispatch(code, address, size, *, panel):
    """Require the root load, stack copy and indexed call."""
    from harness.domain.mips import pointer_load

    root = struct.unpack_from("<II", code) if len(code) >= 8 else ()
    if pointer_load(root, 2, scratch=not panel) is None:
        return False
    if panel:
        if size != 16:
            return False
        selector = 0x90420003
    else:
        if size not in (16, 32):
            return False
        selector = 0x90420001 if size == 16 else 0x90420002
    words = [
        *root,
        0x27BD0000 | (-(size + 24) & 0xFFFF),
        0xAFBF0010 + size,
        0x3C060000 | ((address + 0x8000) >> 16),
        0x24C60000 | (address & 0xFFFF),
    ]
    # GCC schedules up to three loads before the corresponding stack stores.
    for offset in range(0, size, 12):
        group = [offset + i * 0x10004 for i in range(min(3, (size - offset) // 4))]
        words.extend(0x8CC30000 + operand for operand in group)
        if len(group) == 1:
            words.append(0)
        words.extend(0xAFA30010 + operand for operand in group)
    words.extend(
        [
            selector,
            0,
            0x00021080,
            0x03A21021,
            0x8C420010,
            0,
            0x0040F809,
            0,
        ]
    )
    if panel:
        words.extend([0x8FBF0020, 0x27BD0028, 0x03E00008, 0])
        return code == struct.pack(f"<{len(words)}I", *words)
    return code.startswith(struct.pack(f"<{len(words)}I", *words))


def _selection_handlers(text, name, address, span, layout, binary, payload, code):
    """Separate the pointer pair from the two selection records read by entry zero."""
    from harness.domain.tags import (
        parse_declaration_kind_tag,
        parse_declaration_source_tag,
    )

    if (
        address % 4
        or not payload.load_address <= span.virtual_start <= address
        or not address + 12 <= span.virtual_end <= payload.payload_end
        or parse_declaration_kind_tag(text, name) != "data"
        or parse_declaration_source_tag(text, name) != address
        or not re.search(
            rf"\bextern void \(\*{re.escape(name)}\[\]\)\(void\);", mask_c_text(text)
        )
        or not (prefix := _dispatch_prefix(code, address, 0x90420004))
        or code != prefix + struct.pack("<4I", 0x8FBF0010, 0x27BD0018, 0x03E00008, 0)
    ):
        return None
    offset = payload.binary_offset + address - payload.load_address
    data = binary[offset : offset + 8]
    first, second = (layout.find_boundary_at(pc) for pc in struct.unpack("<II", data))
    if any(
        not entry
        or not entry.is_function
        or entry.virtual_end is None
        or not payload.load_address
        <= entry.virtual_start
        < entry.virtual_end
        <= payload.payload_end
        for entry in (first, second)
    ):
        return None
    start = payload.binary_offset + first.virtual_start - payload.load_address
    handler = binary[start : start + first.virtual_end - first.virtual_start]
    # The frame bit selects a two-byte row. The two LBU instructions
    # address its columns immediately after the pointer pair.
    if (
        handler[20:24] != struct.pack("<I", 0x32100002)
        or handler[28:32] != struct.pack("<I", 0x00108042)
        or handler[44:48] != struct.pack("<I", 0x00108040)
    ):
        return None
    for position, column, load in (
        (52, address + 8, 0x90240000),
        (80, address + 9, 0x90220000),
    ):
        if handler[position : position + 12] != struct.pack(
            "<III",
            0x3C010000 | (((column + 0x8000) >> 16) & 0xFFFF),
            0x00300821,
            load | (column & 0xFFFF),
        ):
            return None
    return {"size": len(data), "original_sha256": hashlib.sha256(data).hexdigest()}


def tagged_object(text, lexical, name):
    """Read the fixed PSX width and line of a unique tagged declaration."""
    widths = {
        "s32": 4,
        "u_long": 4,
        "s8": 1,
        "u8": 1,
        "CdlATV": 4,
        "RECT": 8,
        "DISPENV": 20,
    }
    symbol = re.escape(name)
    match = re.search(
        rf"(?m)^[ \t]*extern[ \t]+(?:volatile[ \t]+)?(\w+)[ \t]+{symbol}(?:\[([1-9]\d*)\])?;[ \t]*$",
        lexical,
    )
    if (
        not match
        or match[1] not in widths
        or parse_declaration_kind_tag(text, name) not in {"unknown", "data", "bss"}
    ):
        return None
    address = parse_declaration_source_tag(text, name)
    if address is None:
        return None
    return (
        address,
        widths[match[1]] * int(match[2] or 1),
        lexical.count("\n", 0, match.start()) + 1,
    )


def _zero_tail_object(
    manifest, layout, span, binary, payload, address, spelling, read_input
):
    """Bound a declared object in zero padding by its type and original references."""
    from harness.domain.mips import data_references

    if (
        span.virtual_end != payload.payload_end
        or span.source
        or not payload.load_address <= address < payload.payload_end
    ):
        return None
    offset = payload.binary_offset + address - payload.load_address
    if any(
        binary[
            offset : payload.binary_offset + payload.payload_end - payload.load_address
        ]
    ):
        return None
    obj = None
    token = re.compile(rf"\b{re.escape(spelling)}\b")
    for path in manifest.headers:
        text = read_input(path).decode()
        if spelling not in text:
            continue
        lexical = mask_c_text(text)
        count = len(token.findall(lexical))
        if not count:
            continue
        if obj or count != 1:
            return None
        obj = tagged_object(text, lexical, spelling)
        if not obj:
            return None
    if not obj or obj[0] != address or address + obj[1] > span.virtual_end:
        return None
    sites = []
    for body in layout.boundaries:
        if body.kind != "c" or not body.file_end or body.virtual_start >= address:
            continue
        for delta, base, _, op in data_references(
            binary[body.file_start : body.file_end]
        ):
            if base == address:
                sites.append([body.virtual_start + delta, op])
    if not sites:
        return None
    return {
        "size": obj[1],
        "original_sha256": hashlib.sha256(binary[offset : offset + obj[1]]).hexdigest(),
        "original_references": sites,
    }


def _binary_table_binding(
    manifest, layout, span, binary, payload, address, spelling, read_input
):
    from harness.domain.functions import parse_function_records

    caller = None
    token = re.compile(rf"\b{re.escape(spelling)}\b")
    header = None
    export = None
    if span.name == "header":
        from harness.domain.symbols import parse_weak_symbol_bindings

        for path in manifest.headers:
            declarations = read_input(path).decode()
            if token.search(mask_c_text(declarations)):
                if header is not None:
                    return None
                header = declarations
        if header is None:
            return None
    for source in manifest.sources + manifest.support_sources:
        if not source.endswith(".c"):
            continue
        text = read_input(source).decode()
        if spelling not in text or not token.search(mask_c_text(text)):
            continue
        if header is not None and source in manifest.support_sources:
            lexical = mask_c_text(text)
            if (
                export is not None
                or len(token.findall(lexical)) != 1
                or parse_weak_symbol_bindings(lexical).get(spelling) != address
            ):
                return None
            export = source
            continue
        records = parse_function_records(text, validate_progress=False)
        if caller or len(records) != 1:
            return None
        record = records[0]
        body = layout.find_boundary_at(record.address)
        if span.name == "tail":
            if not body or not _literal_dispatch(text, record, body.name, spelling):
                return None
            function = body.name
        elif record.kind == "function":
            function = record.spelling
        else:
            return None
        if (
            not body
            or body.kind != "c"
            or body.name != function
            or body.source not in (None, source)
            or (body.source is None and Path(source).stem != body.name)
            or body.virtual_end is None
            or not payload.load_address
            <= record.address
            < body.virtual_end
            <= payload.payload_end
        ):
            return None
        start = payload.binary_offset + record.address - payload.load_address
        code = binary[start : start + body.virtual_end - record.address]
        if span.name == "tail":
            facts = _selection_handlers(
                text, spelling, address, span, layout, binary, payload, code
            )
            if not facts:
                return None
        else:
            facts = _copied_handlers(
                text,
                spelling,
                address,
                span,
                layout,
                binary,
                payload,
                code,
                header=header,
            )
            if not facts or not _stack_dispatch(
                code, address, facts["size"], panel=header is not None
            ):
                return None
        caller = {
            **facts,
            "binary_dispatch": {
                "source": source,
                "selector": f"{manifest.id.value}@{record.address:08x}",
                "sha256": hashlib.sha256(code).hexdigest(),
            },
        }
    if header is not None:
        if not export or not caller:
            return None
        caller["binary_dispatch"]["export"] = export
    return caller


def is_external_field(manifest, address, read):
    return scratchpad_word(address) or resident_scalar(manifest, address, read)


def capture_data_binding(
    root: Path,
    manifest,
    address: int,
    spelling: str,
    read_input,
    *,
    manifests=None,
    word=False,
) -> dict:
    """Require finite reviewed storage, an explicit map row, and a current binding."""
    name = map_path(root, manifest.id.value).relative_to(root).as_posix()
    map_bytes = read_input(name)
    rows = parse_map(map_bytes.decode(), source=name)
    # A label elsewhere in the span cannot stand in for its reviewed storage.
    selected = [
        row
        for row in rows
        if row.address == address and row.name == spelling and not row.is_alias
    ]
    bindings = load_target_bindings(
        root,
        manifest,
        read_file=lambda path: read_input(path.relative_to(root).as_posix()),
        manifests=manifests,
    )
    if len(selected) != 1 or bindings.get(selected[0].canonical_name) != address:
        raise ValueError(f"data spelling is not a reviewed target binding: {spelling}")
    layout = parse_splat_text(
        read_input(manifest.splat).decode(),
        manifest.load_address,
        origin=manifest.splat,
    )
    if word:
        from harness.match.word_views import word_view

        return word_view(manifest, layout, selected[0], rows, bindings, read_input)
    boundary = layout.find_containing_boundary(address)
    if boundary is None and scratchpad_word(address):
        from harness.match.members import scratch_pointer

        return scratch_pointer(manifest, layout, selected[0], rows, read_input)
    if (boundary is None or boundary.kind == "bin") and resident_scalar(
        manifest, address, read_input
    ):
        return resident_scalar_binding(
            root,
            manifest,
            layout,
            selected[0],
            rows,
            bindings,
            read_input,
            manifests=manifests,
        )
    if (
        boundary is None
        or boundary.virtual_end is None
        or (
            boundary.kind not in _INITIALIZED | _UNINITIALIZED
            and not (
                boundary.kind == "bin"
                and (
                    boundary.name in {"tabledata", "tail", "header"}
                    or boundary.virtual_end == manifest.load_address + boundary.file_end
                )
            )
        )
    ):
        raise ValueError(
            f"data spelling has no finite reviewed storage boundary: {spelling}"
        )
    # A map row and the next binding bound the span within reviewed data.
    end = min(
        (
            value
            for value in bindings.values()
            if address < value < boundary.virtual_end
        ),
        default=boundary.virtual_end,
    )
    if not address < end <= 2**32:
        raise ValueError(f"invalid data storage extent: {spelling}")
    binary = read_input(manifest.binary)
    if is_psx_exe(binary):
        validate_psx_header(binary, manifest.load_address, binary_name=manifest.binary)
    payload = payload_for(binary, manifest.load_address, binary_name=manifest.binary)
    content = None
    proof = {}
    if boundary.kind == "bin":
        resolve = (
            _binary_table_binding
            if boundary.name in {"tabledata", "tail", "header"}
            else _zero_tail_object
        )
        proof = table_format(
            manifest, layout, boundary, binary, address, spelling, bindings, read_input
        ) or resolve(
            manifest, layout, boundary, binary, payload, address, spelling, read_input
        )
        if not proof or address + proof["size"] > end:
            raise ValueError(f"unverified binary table extent: {spelling}")
        end = address + proof.pop("size")
        content = proof.pop("original_sha256")
    elif boundary.kind in _INITIALIZED:
        if not payload.load_address <= address < end <= payload.payload_end:
            raise ValueError(
                f"reviewed initialized data lies outside the payload: {spelling}"
            )
        first = payload.binary_offset + address - payload.load_address
        content = hashlib.sha256(binary[first : first + end - address]).hexdigest()
    return {
        "address": address,
        **proof,
        "size": end - address,
        "kind": boundary.kind,
        "type": selected[0].symbol_type,
        "original_sha256": content,
        "aliases": sorted(
            row.name for row in rows if row.address == address and row.is_alias
        ),
    }


def _dispatch_prefix(code, address, selector, *, framed=True):
    """Original scratchpad selector, scaled pointer load and indirect call."""
    from harness.domain.mips import pointer_load

    if len(code) < 8 or pointer_load(struct.unpack_from("<II", code), 2) is None:
        return None
    words = (
        *struct.unpack_from("<II", code),
        *((0x27BDFFE8, 0xAFBF0010) if framed else (0,)),
        selector,
        0,
        0x00021080,
        0x3C010000 | (((address + 0x8000) >> 16) & 0xFFFF),
        0x00220821,
        0x8C220000 | (address & 0xFFFF),
        0,
        0x0040F809,
        0,
    )
    return struct.pack(f"<{len(words)}I", *words)


def capture_peer_storage(root, manifest, address, label, read_input, *, manifests=None):
    """Verify unchanged peer data without making a layout label editable."""

    layout = parse_splat_text(
        read_input(manifest.splat).decode(),
        manifest.load_address,
        origin=manifest.splat,
    )
    span = layout.find_boundary_at(address)
    binary = read_input(manifest.binary)
    bindings = load_target_bindings(
        root,
        manifest,
        read_file=lambda path: read_input(path.relative_to(root).as_posix()),
        manifests=manifests,
    )
    if (
        not span
        or span.kind != "rodata"
        or span.name != label
        or not span.virtual_end
        or any(address <= a < span.virtual_end for a in bindings.values())
    ):
        return capture_data_binding(
            root, manifest, address, label, read_input, manifests=manifests
        )
    readers = [
        body
        for body in layout.boundaries
        if body.kind == "c"
        and body.source in manifest.sources + manifest.support_sources
        and (code := binary[body.file_start : body.file_end])
        and code[:52] == _dispatch_prefix(code, address, 0x90420001)
    ]
    if (
        not readers
        or len({body.source for body in readers}) != 1
        or len(binary[span.file_start : span.file_end]) != span.virtual_end - address
    ):
        raise ValueError(f"unverified peer rodata: {label}")
    return {
        "address": address,
        "size": span.virtual_end - address,
        "kind": span.kind,
        "aliases": [],
        "original_sha256": hashlib.sha256(
            binary[span.file_start : span.file_end]
        ).hexdigest(),
        "readers": [
            f"{manifest.id.value}@{body.virtual_start:08x}" for body in readers
        ],
        "source": readers[0].source,
    }


def interior_dispatches(root, manifest, storage, read_input):
    """Find authored halfword dispatchers indexing inside a reviewed pointer run."""
    from harness.domain.claims import collect_manifest_source_addresses
    from harness.domain.tags import (
        parse_declaration_kind_tag,
        parse_declaration_source_tag,
    )

    start, size = storage["address"], storage["size"]
    if not storage["original_sha256"] or storage["aliases"] or start % 4 or size % 4:
        return []
    layout = parse_splat_text(
        read_input(manifest.splat).decode(),
        manifest.load_address,
        origin=manifest.splat,
    )
    table = layout.find_boundary_at(start)
    if not table or table.kind != "textbin" or table.virtual_end != start + size:
        return []
    binary = read_input(manifest.binary)
    payload = payload_for(binary, manifest.load_address, binary_name=manifest.binary)
    sites = []
    for path, pc in collect_manifest_source_addresses(
        root,
        manifest,
        read_source=lambda path: read_input(path.relative_to(root).as_posix()).decode(),
    ):
        span = layout.find_boundary_at(pc)
        if (
            not span
            or span.kind != "c"
            or span.virtual_end != pc + 68
            or not payload.load_address <= pc < pc + 68 <= payload.payload_end
        ):
            continue
        first = payload.binary_offset + pc - payload.load_address
        code = binary[first : first + 68]
        base = (struct.unpack_from("<H", code, 28)[0] << 16) + struct.unpack_from(
            "<h", code, 36
        )[0]
        if (
            base % 4
            or not start < base < start + size
            or not (prefix := _dispatch_prefix(code, base, 0x9442002C))
            or code
            != prefix + struct.pack("<4I", 0x8FBF0010, 0x27BD0018, 0x03E00008, 0)
        ):
            continue
        source = path.relative_to(root).as_posix()
        text = read_input(source).decode()
        label = f"D_{base:08X}"
        if (
            span.source not in (None, source)
            or parse_declaration_source_tag(text, label) != base
            or parse_declaration_kind_tag(text, label) not in {"data", "table"}
            or not re.search(
                rf"(?m)^\s*extern void \(\*{label}\[\]\)\(void\);", mask_c_text(text)
            )
        ):
            raise ValueError(
                f"unverified interior dispatch declaration: {source} {label}"
            )
        sites.append(
            {
                "selector": f"{manifest.id.value}@{pc:08x}",
                "source": source,
                "label": label,
                "base": base,
                "sha256": hashlib.sha256(code).hexdigest(),
            }
        )
    return sites


def _literal_dispatch(text, record, function, table):
    """Match the layout and table to literal arguments before native inspection."""
    from harness.macros.definitions import literal_arguments

    if record.kind != "template" or function == table:
        return False
    invocation = text[record.implementation_start : record.implementation_end]
    return {function, table} <= literal_arguments(invocation)


def local_dispatch_signature(root, manifest, address, spelling, read_input):
    """Identify a local EMI dispatcher and the original run of local handler PCs."""
    from harness.domain.functions import parse_function_records

    if manifest.kind != "emi" or address % 4:
        return None
    layout = parse_splat_text(
        read_input(manifest.splat).decode(),
        manifest.load_address,
        origin=manifest.splat,
    )
    table = layout.find_boundary_at(address)
    if table is None or table.kind != "textbin" or table.name != spelling:
        return None
    facts = capture_data_binding(root, manifest, address, spelling, read_input)
    if facts["aliases"] or facts["type"] or not facts["original_sha256"]:
        return None
    binary = read_input(manifest.binary)
    signatures = []
    for body in layout.boundaries:
        if body.kind != "c" or not body.source or body.file_end is None:
            continue
        code = binary[body.file_start : body.file_end]
        for selector in (0x90420001, 0x90420002):
            if (
                prefix := _dispatch_prefix(code, address, selector)
            ) and code == prefix + struct.pack(
                "<4I", 0x8FBF0010, 0x27BD0018, 0x03E00008, 0
            ):
                text = read_input(body.source).decode()
                if not any(
                    record.address == body.virtual_start
                    and _literal_dispatch(text, record, body.name, spelling)
                    for record in parse_function_records(text, validate_progress=False)
                ):
                    return None
                signatures.append((body.virtual_start, selector))
    if len(signatures) != 1:
        return None
    handlers = []
    for offset in range(table.file_start, table.file_start + facts["size"] - 3, 4):
        pc = struct.unpack_from("<I", binary, offset)[0]
        entry = layout.find_boundary_at(pc)
        if not entry or not entry.is_function or entry.virtual_end is None:
            break
        handlers.append(pc)
    return (signatures[0], tuple(handlers)) if handlers else None


def retained_dispatch(root, manifest, address, read_input):
    """Identify a retained scratchpad dispatcher, never an authored import."""
    from harness.domain.claims import collect_manifest_source_addresses

    layout = parse_splat_text(
        read_input(manifest.splat).decode(),
        manifest.load_address,
        origin=manifest.splat,
    )
    table = layout.find_boundary_at(address)
    if (
        table is None
        or table.kind not in _INITIALIZED
        or address % 4
        or not all(
            path.endswith(".c") for path in manifest.sources + manifest.support_sources
        )
    ):
        raise ValueError("expected aligned initialized storage and C-only claims")
    bindings = load_target_bindings(
        root,
        manifest,
        read_file=lambda path: read_input(path.relative_to(root).as_posix()),
    )
    claims = collect_manifest_source_addresses(
        root,
        manifest,
        read_source=lambda path: read_input(path.relative_to(root).as_posix()).decode(),
    )
    binary = read_input(manifest.binary)
    payload = payload_for(binary, manifest.load_address, binary_name=manifest.binary)
    selectors = (0x90420001, 0x90420002)
    sites = []
    for boundary in layout.boundaries:
        start, end = boundary.virtual_start, boundary.virtual_end
        if (
            boundary.kind != "asm"
            or boundary.source is not None
            or bindings.get(boundary.name) != start
            or end is None
            or not payload.load_address <= start < end <= payload.payload_end
            or any(start <= pc < end for _, pc in claims)
        ):
            continue
        first = payload.binary_offset + start - payload.load_address
        code = binary[first : first + end - start]
        if any(
            code[:52] == _dispatch_prefix(code, address, op) for op in selectors
        ) or any(
            code[offset : offset + 48]
            == _dispatch_prefix(code[offset : offset + 8], address, op, framed=False)
            for offset in range(4, len(code) - 47, 4)
            if code[offset + 2 : offset + 4] == b"\x02\x3c"
            for op in selectors
        ):
            sites.append(
                {"start": start, "end": end, "sha256": hashlib.sha256(code).hexdigest()}
            )
    if len(sites) != 1:
        raise ValueError("expected a unique retained table dispatcher")
    return sites[0]
