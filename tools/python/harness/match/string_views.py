"""Independent initialized overlay strings sharing a label with a code anchor."""

from __future__ import annotations

import hashlib
import re

from harness.common.lexicon import c_identifiers, mask_c_text
from harness.domain.functions import parse_function_records
from harness.domain.layout import parse_splat_text
from harness.domain.mips import data_references, static_direct_transfers
from harness.domain.symbols import (
    load_target_bindings,
    map_path,
    parse_map,
    parse_weak_symbol_bindings,
)
from harness.domain.tags import parse_declaration_kind_tag, parse_declaration_source_tag
from harness.match.members import string_reference
from harness.match.storage import capture_data_binding


def preview_strings(root, manifests, singles, census):
    if not any(anchor for _, _, _, anchor in singles):
        return {}
    try:
        anchor = string_group(
            root, manifests, singles, lambda path: (root / path).read_bytes()
        )
    except (ValueError, OSError):
        return {}
    if not anchor:
        return {}
    _, _, _, name = anchor
    owners = frozenset(row[0] for row in singles)
    index = census()
    if owners != {owner for owner, names in index.owned.items() if name in names}:
        return {}
    if any(owner not in owners for owner, _ in index.mentions.get(name, ())):
        return {}
    return {name: owners}


def guarded_strings(root, manifests, scopes, anchors, destinations, groups, maps, read):
    if not anchors or len(scopes) < 3 or len({scope[1:] for scope in scopes}) != 1:
        return None
    owners = {scope[0] for scope in scopes}
    if not all(groups.get(scope) == owners for scope in scopes if scope not in anchors):
        return None
    singles = [(s[0], s[2], destinations[s][0], s in anchors) for s in scopes]
    anchor = string_group(root, manifests, singles, read)
    if not anchor:
        raise ValueError("independent string group lost its anchor or storage proof")
    if owners != {
        owner for owner, rows in maps.items() if any(r.name == anchor[3] for r in rows)
    }:
        raise ValueError("incomplete independent string owners")
    return anchor


def string_group(root, manifests, singles, read):
    anchors = [owner for owner, _, _, anchor in singles if anchor]
    if len(anchors) != 1 or len(singles) < 3 or len({s[1] for s in singles}) != 1:
        return None
    old = singles[0][1]
    owners = frozenset(s[0] for s in singles)
    if len(owners) != len(singles) or not owners <= manifests.keys():
        return None
    if len({s[2].casefold() for s in singles}) != len(singles):
        return None
    addresses = set()
    for owner in owners:
        path = map_path(root, owner).relative_to(root).as_posix()
        raw = read(path)
        if not raw:
            return None
        rows = [row for row in parse_map(raw.decode(), source=path) if row.name == old]
        if len(rows) != 1 or rows[0].is_alias or rows[0].symbol_type:
            return None
        addresses.add(rows[0].address)
    if len(addresses) != 1:
        return None
    address = addresses.pop()
    if address % 4 or len({manifests[o].binary for o in owners}) != len(owners):
        return None
    anchor = None
    for owner in owners:
        manifest = manifests[owner]
        if manifest.kind != "emi":
            return None
        layout = parse_splat_text(
            read(manifest.splat).decode(), manifest.load_address, origin=manifest.splat
        )
        span = layout.find_containing_boundary(address)
        if not span:
            return None
        if owner == anchors[0]:
            if (
                span.kind != "c"
                or span.virtual_start != address
                or span.name != old
                or span.source not in manifest.sources + manifest.support_sources
                or not span.file_size
            ):
                return None
            records = parse_function_records(read(span.source).decode())
            if (
                len(records) != 1
                or records[0].address != address
                or records[0].spelling != old
            ):
                return None
            anchor = (owner, span.source, address, old)
        elif span.kind not in {"rodata", "textbin"}:
            return None
        else:
            capture_string_view(root, manifest, address, old, read, manifests)
    return anchor


def capture_string_view(root, manifest, address, name, read, manifests):
    storage = capture_data_binding(
        root, manifest, address, name, read, manifests=manifests
    )
    if (
        manifest.kind != "emi"
        or storage["kind"] not in {"rodata", "textbin"}
        or storage["aliases"]
        or storage["type"]
        or not storage["original_sha256"]
    ):
        raise ValueError(f"unverified string storage: {manifest.id.value} {name}")
    image = read(manifest.binary)
    layout = parse_splat_text(
        read(manifest.splat).decode(), manifest.load_address, origin=manifest.splat
    )
    value, offsets = string_reference(manifest, storage, read)
    if not value or not offsets:
        raise ValueError(f"missing local string reference: {manifest.id.value} {name}")
    bindings = load_target_bindings(
        root,
        manifest,
        manifests=manifests,
        read_file=lambda path: read(path.relative_to(root).as_posix()),
    )
    if {s for s, a in bindings.items() if a == address} != {name}:
        raise ValueError(f"ambiguous string binding: {name}")
    consumers = {}
    sites = []
    for span in layout.boundaries:
        if not span.is_function:
            continue
        if not span.file_end or span.file_end > len(image):
            raise ValueError(f"invalid original code extent: {span.name}")
        code = image[span.file_start : span.file_end]
        if any(
            dest == address
            for _, dest, _ in static_direct_transfers(code, span.virtual_start)
        ):
            raise ValueError(f"string is a code destination: {name}")
        for off, dest, _, op in data_references(code):
            if dest != address:
                continue
            if (
                op != "addiu"
                or span.kind != "c"
                or span.source not in manifest.sources + manifest.support_sources
            ):
                raise ValueError(f"unverified string address use: {span.name}")
            if (
                consumers.setdefault(span.source, span.virtual_start)
                != span.virtual_start
            ):
                raise ValueError(f"ambiguous string reader: {span.source}")
            sites.append(span.file_start + off)
    if not sites or sorted(sites) != sorted(offsets):
        raise ValueError(f"unattributed string reference: {name}")
    declarations = {}
    support = {}
    for path in manifest.headers + manifest.sources + manifest.support_sources:
        text = read(path).decode()
        if name not in text or name not in c_identifiers(text):
            continue
        if (
            path in manifest.support_sources
            and parse_weak_symbol_bindings(text).get(name) == address
        ):
            if support:
                raise ValueError(f"duplicate string export: {name}")
            support.update(support=path, scalar_export=True)
            continue
        lexical = mask_c_text(text)
        declarations_here = re.findall(
            rf"\bextern\b[^;]*\b{re.escape(name)}\b[^;]*;", lexical
        )
        if declarations_here:
            if (
                len(declarations_here) != 1
                or not re.fullmatch(
                    rf"extern\s+(?:const\s+char|u8)\s+{re.escape(name)}\[\];",
                    declarations_here[0],
                )
                or parse_declaration_source_tag(text, name) != address
                or parse_declaration_kind_tag(text, name)
                not in {"data", "rodata", "string"}
            ):
                raise ValueError(f"unverified string declaration: {path}")
            declarations[path] = declarations_here[0].replace(name, "@")
        if path in manifest.headers:
            if not declarations_here:
                raise ValueError(f"unverified string header: {path}")
            continue
        records = parse_function_records(text, validate_progress=False)
        if (
            len(records) != 1
            or records[0].address != consumers.get(path)
            or name
            not in c_identifiers(
                lexical[records[0].implementation_start : records[0].implementation_end]
            )
        ):
            raise ValueError(f"unverified string reader: {path}")
    if not declarations or any(
        name not in c_identifiers(read(path).decode()) for path in consumers
    ):
        raise ValueError(f"incomplete string declaration or reader coverage: {name}")
    return {
        **storage,
        **support,
        "storage": storage,
        "kind": "string-view",
        "owner": manifest.id.value,
        "size": len(value) + 1,
        "original_sha256": hashlib.sha256(value + b"\0").hexdigest(),
        "image_sha256": hashlib.sha256(image).hexdigest(),
        "sites": sites,
        "consumers": consumers,
        "declarations": declarations,
    }
