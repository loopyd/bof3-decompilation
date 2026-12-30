"""Prove missing extraction imports from original sites and exact donor uses."""

from functools import cache
from hashlib import sha256

from harness.common.files import read_file
from harness.common.lexicon import c_identifiers
from harness.common.paths import target_symbols_relative
from harness.domain.functions import parse_function_records
from harness.domain.ids import parse_function_id
from harness.domain.layout import parse_splat_text
from harness.domain.mips import data_references, static_jals
from harness.domain.psx import payload_for, scratchpad_word
from harness.domain.sdk_map import space_target
from harness.domain.symbols import (
    MapSymbol,
    format_map,
    load_target_bindings,
    parse_map,
)
from harness.match.members import unchanged_resident_binding


def map_post(text, additions):
    rows = parse_map(text)
    if not additions:
        return text
    if format_map(rows) != text:
        raise ValueError("extraction cannot normalize the anchor map")
    return format_map(
        rows + [MapSymbol(row["address"], row["name"]) for row in additions]
    )


def _sites(binary, manifest, ref, row, operands):
    payload = payload_for(binary, manifest.load_address, binary_name=manifest.binary)
    start = payload.binary_offset + ref.address - manifest.load_address
    body = binary[start : start + row["size"]]
    if sha256(body).hexdigest() != operands["reviewed_sha256"]:
        raise ValueError(f"changed original: {ref}")
    sites = {
        (site - ref.address, "call", "jal", address)
        for site, address in static_jals(body, ref.address)
    }
    sites.update(
        (offset, kind, op, address)
        for offset, address, kind, op in data_references(body)
    )
    return sites


def _archives(manifest):
    return {row.disc_id.partition("#")[0] for row in (manifest, *manifest.replicas)}


def _replicas_match(manifest, binary):
    identity = (manifest.load_address, len(binary), sha256(binary).hexdigest())
    return all(
        (r.load_address, r.size, r.payload_sha256) == identity
        for r in manifest.replicas
    )


def _supplier(manifests, owners, address, call, name, read, bindings):
    spaces = {m.psyq_space for m in owners}
    if len(spaces) != 1:
        return None
    exe = manifests[space_target(spaces.pop(), manifests)]
    archives = set().union(*map(_archives, owners))
    suppliers = []
    for m in manifests.values():
        if (
            m.kind != "emi"
            or m.load_address > address
            or not archives.intersection(_archives(m))
        ):
            continue
        binary = read(m.binary)
        if address >= m.load_address + len(binary):
            continue
        if (
            m in owners
            or not archives <= _archives(m)
            or not _replicas_match(m, binary)
        ):
            return None
        suppliers.append(m)
    if len(suppliers) > 1 or (call and suppliers):
        return None
    supplier = suppliers[0] if suppliers else exe
    for owner in {exe.id.value, supplier.id.value}:
        if any(
            (n.casefold() == name.casefold() or a == address)
            and (n, a) != (name, address)
            for n, a in bindings(owner).items()
        ):
            return None
    symbols = parse_map(read(target_symbols_relative(supplier.id.value)).decode())
    if (
        MapSymbol(address, name) not in symbols
        or bindings(supplier.id.value).get(name) != address
    ):
        return None
    layout = parse_splat_text(
        read(supplier.splat).decode(), supplier.load_address, origin=supplier.splat
    )
    span = layout.find_containing_boundary(address)
    payload = payload_for(
        read(supplier.binary), supplier.load_address, binary_name=supplier.binary
    )
    if not span or not payload.load_address <= address < payload.payload_end:
        return None
    if call:
        if not span.is_function or span.virtual_start != address or span.name != name:
            return None
    elif span.kind not in {"bin", "data", "rodata", "textbin"}:
        return None
    return supplier.id.value


def missing_bindings(root, manifests, plan):
    selector = plan["selector"]
    target = parse_function_id(selector).target.value
    donors = plan["donors"]
    members = {selector: plan["anchor"], **donors}
    refs = {k: parse_function_id(k) for k in members}
    owners = {ref.target.value: manifests[ref.target.value] for ref in refs.values()}
    if len(owners) < 3 or any(m.kind != "emi" for m in owners.values()):
        return [], []

    @cache
    def read(path):
        return read_file(root, path)

    @cache
    def bindings(owner):
        return load_target_bindings(
            root,
            manifests[owner],
            manifests=manifests,
            read_file=lambda path: read(path.relative_to(root).as_posix()),
        )

    @cache
    def records(source):
        return parse_function_records(plan["before"][source])

    common = []
    template = c_identifiers(plan.get("template_body", ""))
    uses = {}
    for key, row in members.items():
        ref = refs[key]
        m = owners[ref.target.value]
        binary = read(m.binary)
        if not _replicas_match(m, binary):
            raise ValueError(f"changed extraction replica: {m.id}")
        common.append(_sites(binary, m, ref, row, plan["candidate"]["operands"][key]))
        if key in donors:
            text = plan["before"][row["source"]]
            (record,) = (r for r in records(row["source"]) if r.address == ref.address)
            if record.status != "exact":
                raise ValueError(f"non-exact binding donor: {key}")
            uses[key] = c_identifiers(
                text[record.implementation_start : record.implementation_end]
            )
            if record.kind == "template":
                uses[key].update(template)
    existing = bindings(target)
    additions = {}
    unresolved = []
    for offset, kind, op, address in sorted(set.intersection(*common)):
        if (
            address in additions
            or address in existing.values()
            or kind == "address"
            or scratchpad_word(address)
        ):
            continue
        names = {
            n
            for owner in owners
            if owner != target
            for n, a in bindings(owner).items()
            if a == address
        }
        if not names:
            continue
        issue = dict(offset=offset, operation=op, address=address, names=sorted(names))
        if len(names) != 1:
            unresolved.append(issue)
            continue
        name = names.pop()
        if (
            MapSymbol(address, name).is_raw
            or any(n.casefold() == name.casefold() for n in existing)
            or not unchanged_resident_binding(
                owners[target], name, address, {**existing, name: address}, read
            )
            or any(name not in tokens for tokens in uses.values())
            or any(
                not unchanged_resident_binding(m, name, address, bindings(owner), read)
                for owner, m in owners.items()
                if owner != target
            )
        ):
            unresolved.append(issue)
            continue
        supplier = _supplier(
            manifests, owners.values(), address, kind == "call", name, read, bindings
        )
        if not supplier:
            unresolved.append(issue)
            continue
        additions[address] = dict(
            name=name,
            address=address,
            supplier=supplier,
            offset=offset,
            operation=op,
        )
    return list(additions.values()), unresolved
