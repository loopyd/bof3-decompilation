"""Target-local word views, without a cross-image call or lifetime claim."""

from __future__ import annotations

import hashlib
import re

from harness.common.lexicon import c_identifiers, mask_c_text
from harness.domain.functions import parse_function_records
from harness.domain.mips import data_references
from harness.domain.psx import CACHED_SEGMENT, RAM_END, payload_for
from harness.domain.symbols import parse_weak_symbol_bindings
from harness.domain.tags import parse_declaration_kind_tag, parse_declaration_source_tag


def word_candidate(name, address, owners, manifests):
    return (
        CACHED_SEGMENT <= address < RAM_END
        and not address % 4
        and name.endswith(f"{address:08X}")
        and not name.startswith(("func_", "D_", "DAT_"))
        and {manifests[o].kind for o in owners if o in manifests}
        == {"executable", "emi"}
    )


def missing_word_owners(plan, index):
    if plan.source is not None or not plan.old.endswith(f"{plan.address:08X}"):
        return set()
    mapped = {owner for owner, names in index.owned.items() if plan.old in names}
    if not word_candidate(plan.old, plan.address, mapped, plan.manifests):
        return set()
    owners = {owner for owner, _ in index.mentions.get(plan.old, ())}
    return (owners | mapped) - plan.group


def verify_word_group(scopes, groups, anchors, coordinated):
    owners = {scope[0] for scope in scopes}
    address = scopes[0][1]
    names = {scope[2] for scope in scopes} - {f"D_{address:08X}"}
    if (
        len(owners) != len(scopes)
        or len(names) != 1
        or any(scope[1] != address or groups.get(scope) != owners for scope in scopes)
        or anchors
        or coordinated
    ):
        raise ValueError("word views require a complete standalone group")


def verify_word_owners(storage, maps, scopes):
    address = scopes[0][1]
    spellings = {scope[2] for scope in scopes}
    owners = {
        owner
        for owner, rows in maps.items()
        if any(row.name in spellings or row.address == address for row in rows)
    }
    if owners != storage.keys():
        raise ValueError(
            f"word binding owner coverage differs: {sorted(owners ^ storage.keys())}"
        )
    for owner, view in storage.items():
        if view["owner"] != owner or view["address"] != address:
            raise ValueError(f"word view identity differs: {owner}")
        if view["storage"] == "import" and not view["sites"]:
            raise ValueError(f"unproven word import: {owner}")


def word_declaration(text, name, *, line=None):
    lexical = mask_c_text(text)
    declarations = list(
        re.finditer(
            rf"(?m)^[ \t]*extern[ \t]+(?:volatile[ \t]+)?(?:\w+\s*\*\s*(?:volatile\s+)?|u32\s+){re.escape(name)}\s*;",
            lexical,
        )
    )
    if (
        len(declarations) != 1
        or len(re.findall(rf"\bextern\b[^;]*\b{re.escape(name)}\b[^;]*;", lexical)) != 1
    ):
        return None
    declaration = declarations[0]
    if line is not None and lexical.count("\n", 0, declaration.start()) + 1 != line:
        return None
    if parse_declaration_kind_tag(text, name) not in {"data", "bss", "unknown"}:
        return None
    return parse_declaration_source_tag(text, name)


def word_view(manifest, layout, row, rows, bindings, read):
    owner = manifest.id.value
    address, name = row.address, row.name
    if (
        address % 4
        or not CACHED_SEGMENT <= address <= RAM_END - 4
        or row.symbol_type
        or row.is_alias
        or [r for r in rows if address <= r.address < address + 4] != [row]
        or {n for n, a in bindings.items() if address <= a < address + 4} != {name}
    ):
        raise ValueError(f"ambiguous word binding: {owner} {address:#x}")
    image = read(manifest.binary)
    payload = payload_for(image, manifest.load_address, binary_name=manifest.binary)
    extent = layout.find_containing_boundary(address)
    local = payload.load_address <= address < payload.payload_end
    if local:
        if (
            not extent
            or extent.kind not in {"bin", "rodata", "data"}
            or not extent.virtual_end
            or address + 4 > extent.virtual_end
            or address + 4 > payload.payload_end
        ):
            raise ValueError(f"unverified word storage: {owner}")
        offset = payload.binary_offset + address - payload.load_address
        if image[offset : offset + 4] != bytes(4):
            raise ValueError(f"expected zero-initialized word storage: {owner}")
    elif extent or manifest.kind != "emi":
        raise ValueError(f"unverified word import: {owner}")

    support = {}
    declarations = {}
    consumers = {}
    for path in manifest.headers + manifest.sources + manifest.support_sources:
        text = read(path).decode()
        if name not in text or name not in c_identifiers(text):
            continue
        if (
            path in manifest.support_sources
            and parse_weak_symbol_bindings(text).get(name) == address
        ):
            if support:
                raise ValueError(f"multiple word exports: {owner}")
            support.update(support=path, scalar_export=True)
            continue
        lexical = mask_c_text(text)
        if re.search(rf"\bextern\b[^;]*\b{re.escape(name)}\b[^;]*;", lexical):
            if word_declaration(text, name) != address:
                raise ValueError(f"unverified word declaration: {path}")
            declarations[path] = re.sub(rf"\b{re.escape(name)}\b", "@", text)
        if path in manifest.headers:
            continue
        for record in parse_function_records(text, validate_progress=False):
            body = lexical[record.implementation_start : record.implementation_end]
            if name not in c_identifiers(body):
                continue
            span = layout.find_boundary_at(record.address)
            if (
                path in consumers
                or not span
                or span.kind != "c"
                or not span.file_end
                or span.file_end > len(image)
                or span.source not in (None, path)
                or span.name != record.spelling
            ):
                raise ValueError(f"unverified word consumer boundary: {path}")
            consumers[path] = record.address
    if consumers and not declarations:
        raise ValueError(f"word consumers lack declarations: {owner}")
    sites = []
    retained = {}
    accessed = set()
    for span in layout.boundaries:
        if not span.is_function:
            continue
        if (
            not span.file_end
            or span.file_end > len(image)
            or span.file_start >= span.file_end
        ):
            raise ValueError(f"invalid word access range: {owner}")
        for offset, dest, _, op in data_references(
            image[span.file_start : span.file_end]
        ):
            if not address <= dest < address + 4:
                continue
            if dest != address or op not in {"lw", "sw"}:
                raise ValueError(f"unsupported word access: {owner} {dest:#x} {op}")
            sites.append([span.virtual_start + offset, op])
            if span.kind == "c":
                accessed.add(span.virtual_start)
            else:
                if (
                    span.source
                    or not span.name
                    or span.virtual_size != span.file_size
                    or span.virtual_start
                    != payload.load_address + span.file_start - payload.binary_offset
                    or layout.find_boundary_at(span.virtual_start) != span
                ):
                    raise ValueError(
                        f"unverified retained word access: {owner} {span.virtual_start:#x}"
                    )
                key = f"{span.virtual_start:#x}"
                retained[key] = {
                    "boundary": span.name,
                    "end": span.virtual_end,
                    "sha256": hashlib.sha256(
                        image[span.file_start : span.file_end]
                    ).hexdigest(),
                }
    if accessed != set(consumers.values()):
        raise ValueError(
            f"word access coverage differs: {owner} {sorted(accessed ^ set(consumers.values()))}"
        )
    if not consumers and not (
        local and support and manifest.kind == "executable" and not sites
    ):
        raise ValueError(f"no reviewed word consumers: {owner}")
    if local and manifest.kind == "emi" and not any(op == "sw" for _, op in sites):
        raise ValueError(f"missing local word publisher: {owner}")
    return {
        "kind": "word-view",
        "owner": owner,
        "address": address,
        "size": 4,
        "original_sha256": hashlib.sha256(image).hexdigest(),
        "aliases": [],
        "consumers": consumers,
        "sites": sites,
        "retained": retained,
        "storage": extent.kind if local else "import",
        "declarations": {
            p: hashlib.sha256(t.encode()).hexdigest() for p, t in declarations.items()
        },
        **support,
    }
