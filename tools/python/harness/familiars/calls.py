"""Resolve original direct calls without equating a virtual address with an owner."""

from __future__ import annotations

from collections import defaultdict
from dataclasses import replace
from functools import lru_cache
import hashlib
from pathlib import Path
import re

from harness.common.lexicon import mask_c_text, statement_at
from harness.domain.c_context import declaration_records

from harness.domain.claims import collect_manifest_source_addresses
from harness.domain.ids import FunctionId, TargetId, parse_function_id
from harness.domain.mips import indirect_call_sites, static_jals
from harness.domain.sdk_map import space_target
from harness.domain.symbols import load_target_bindings
from harness.domain.tags import parse_declaration_source_tag
from harness.emi.catalog_verify import verify_declared_companions
from harness.emi.residency import ResidencyResult, verify_game_residency

from .model import Endpoint, Evidence, Relationship
from .resolution import Facts, ReviewedImage, read_facts


def _reviewed_endpoint(
    facts: Facts, image: ReviewedImage, address: int
) -> Endpoint | None:
    if image.body(address) is None:
        return None
    boundary = image.layout.find_boundary_at(address)
    symbols, _ = facts.map(image.target.value)
    owners = [row for row in symbols if row.address == address and not row.is_alias]
    if len(owners) != 1 or owners[0].canonical_name != boundary.name:
        return None
    return Endpoint.function(image.function(address))


def region_claimed(region, claims, external, rows, *, start=None):
    addresses = claims.keys() | external | {row.address for row in rows}
    lower = region.virtual_start if start is None else start
    return any(lower <= addr < region.virtual_end for addr in addresses)


def retained_bin_return(data, base, pc, target, region, layout, claims, external, rows):
    """Check an internal return inside an unclaimed retained overlay range."""
    from harness.domain.mips import gated_store_return, shared_call_return

    leaf = gated_store_return(
        data, base, pc, target, region.virtual_start, region.virtual_end
    )
    if not leaf:
        frame = shared_call_return(data, base, pc, target, region)
        if frame and not region_claimed(
            region, claims, external, rows, start=frame["frame_start"]
        ):
            return frame
        return None
    if region_claimed(region, claims, external, rows):
        return None
    slot = layout.find_containing_boundary(leaf["table_slot"])
    if (
        slot
        and slot.kind == "textbin"
        and slot.source is None
        and slot.virtual_end is not None
        and leaf["table_slot"] + 8 <= slot.virtual_end
    ):
        return leaf
    return None


def retained_function_exports(
    manifest, layout, payload, addresses, symbols, bindings, edited, read
):
    """Index each support unit once when mapped names overlay raw assembly labels."""
    from harness.domain.symbols import parse_weak_symbol_bindings

    by_address = defaultdict(list)
    for row in symbols:
        if row.address in addresses:
            by_address[row.address].append(row)
    exports = {}
    origins = None
    for address in addresses:
        entry = layout.find_boundary_at(address)
        if not (
            entry
            and entry.kind == "asm"
            and entry.source is None
            and entry.function_address == address
            and entry.virtual_end is not None
            and payload.load_address
            <= address
            < entry.virtual_end
            <= payload.payload_end
        ):
            continue
        rows = by_address[address]
        if len(rows) != 1:
            continue
        row = rows[0]
        if (
            row.is_alias
            or row.is_raw
            or row.symbol_type
            or row.name in edited
            or bindings.get(row.name) != address
        ):
            continue
        if origins is None:
            origins = defaultdict(list)
            for path in manifest.support_sources:
                if path.endswith("_symbols.c"):
                    weak = parse_weak_symbol_bindings(mask_c_text(read(path).decode()))
                    for key in weak.items():
                        origins[key].append(path)
        paths = origins[row.name, address]
        if len(paths) == 1:
            exports[address] = (row.name, paths[0])
    return exports


def mapped_assembly_call(manifest, caller, kind, target, functions, edited):
    """Require a mapped local JAL from a retained, unedited assembly caller."""
    return (
        manifest.kind == "emi"
        and kind == "jal"
        and caller.kind == "asm"
        and caller.source is None
        and caller.name not in edited
        and functions.get(caller.name) == caller.virtual_start
        and functions.get(f"func_{target:08X}") == target
    )


def unmapped_assembly_pair(
    layout, payload, image, caller, target, claims, external, rows, bindings
):
    """Prove two raw assembly ranges in a single overlay without map entries."""
    from harness.domain.mips import balanced_frame_return

    callee = layout.find_boundary_at(target)
    if not callee or caller == callee:
        return None
    occupied = external | set(bindings.values())
    for region in (caller, callee):
        start, end = region.virtual_start, region.virtual_end
        if (
            region.kind != "asm"
            or region.source is not None
            or region.name in bindings
            or region.name != f"func_{start:08X}"
            or region.function_address != start
            or end is None
            or start % 4
            or end % 4
            or not payload.load_address <= start < end <= payload.payload_end
            or region_claimed(region, claims, occupied, rows)
            or not balanced_frame_return(
                image[start - payload.load_address : end - payload.load_address]
            )
        ):
            return None
    return callee


def unresolved_transfer_blockers(sites_by_owner):
    for owner, sites in sorted(sites_by_owner.items()):
        for site in sites:
            yield (
                owner,
                f"0x{site:08X}",
                "direct transfer encoding outside reviewed function ranges",
            )


def external_prototype(
    text: str, masked: str, spelling: str, address: int
) -> re.Match | None:
    """Require the address tag on the unique file-scope extern prototype itself."""
    declared = re.compile(
        rf"^[ \t]*extern[ \t]+[A-Za-z_]\w*(?:[ \t]+[A-Za-z_]\w*|[ \t]*\*)*(?P<gap>[ \t]+|[ \t]*\n[ \t]*)(?P<symbol>{re.escape(spelling)})\s*\([^;{{}}]*\)[ \t]*;",
        re.MULTILINE,
    )
    matches = tuple(declared.finditer(masked))
    if len(matches) != 1:
        return None
    match = matches[0]
    # A raw declaration inside a conditional cannot establish active linkage.
    if re.search(r"\\\r?\n|\?\?", text) or re.search(
        r"^[ \t]*(?:#|%:)[ \t]*(?:if|ifdef|ifndef|elif|else|endif)\b",
        masked[: match.end()],
        re.MULTILINE,
    ):
        return None
    records = [row for row in declaration_records(text) if spelling in row.names]
    if (
        len(records) != 1
        or records[0].kind != "extern"
        or records[0].diagnostic
        or len(records[0].declarators) != 1
        or records[0].declarators[0].kind != "prototype"
        or masked.count("{", 0, match.start()) != masked.count("}", 0, match.start())
    ):
        return None
    start = match.start()
    while start:
        previous = masked.rfind("\n", 0, start - 1) + 1
        if masked[previous:start].strip():
            break
        start = previous
    end = text.find("\n", match.end())
    if end < 0:
        end = len(text)
    if masked[match.end() : end].strip():
        return None
    # A wrapped return type and identifier belong to one declaration line.
    left, right = match.span("gap")
    if text[left:right] != masked[left:right]:
        return None
    declaration = text[start:left] + " " + text[right:end]
    if parse_declaration_source_tag(declaration, spelling) != address:
        return None
    return match


def _caller_declaration(facts: Facts, identity: FunctionId, address: int):
    manifest, _ = facts.manifest(identity.target.value)
    for path, entry in collect_manifest_source_addresses(
        facts.root,
        manifest,
        read_source=lambda path: facts.file(
            path.relative_to(facts.root).as_posix(), "authored-source"
        )[0].decode(),
    ):
        if entry == identity.address:
            name = path.relative_to(facts.root).as_posix()
            content, evidence = facts.file(name, "address-tagged-caller-declaration")
            text = content.decode()
            if external_prototype(
                text, mask_c_text(text), f"func_{address:08X}", address
            ):
                return evidence
    return None


def _original_calls(
    facts: Facts, identity: FunctionId, context: str | None
) -> tuple[Relationship, ...]:
    target = identity.target.value
    caller = facts.image(target)
    data = caller.body(identity.address)
    if data is None:
        raise ValueError(
            f"call graph requires a complete reviewed function: {identity}"
        )
    manifest, _ = facts.manifest(target)
    bindings: dict[str, int] | None = None
    binding_evidence = {}
    declarations = {}
    resident_target = space_target(manifest.psyq_space, facts.manifests)
    source = Endpoint.function(caller.function(identity.address))
    results = []
    companions = (
        verify_declared_companions(facts.root, manifest) if manifest.companions else []
    )
    transfers = static_jals(data, identity.address)
    residency: dict[tuple[int, int], list[ResidencyResult]] = defaultdict(list)
    for result in verify_game_residency(
        facts.root,
        manifest,
        facts.manifests,
        transfers,
        read_input=lambda name: facts.file(name, "residency-input")[0],
        context=context,
    ):
        row = result.declaration
        residency[(row.caller_address, row.supplier_address)].append(result)

    def read_binding(path):
        name = path.relative_to(facts.root).as_posix()
        if facts.read(name) is None:
            return None
        content, binding_evidence[name] = facts.file(name, "caller-binding-input")
        return content

    def bound(address, supplier=None):
        nonlocal bindings
        if bindings is None:
            bindings = load_target_bindings(
                facts.root, manifest, read_file=read_binding
            )
        raw = f"func_{address:08X}"
        names = {raw}
        if supplier is not None:
            names.update(
                row.canonical_name
                for row in facts.map(supplier)[0]
                if row.address == address
            )
        # A declaration may fill an absent binding, never override one.
        for name, bound_address in bindings.items():
            canonical = "func_" + name[5:].upper() if name.startswith("func_") else name
            if canonical in names and bound_address != address:
                return ()
        if any(bindings.get(name) == address for name in names) or (
            supplier is None and address in bindings.values()
        ):
            return tuple(binding_evidence.values())
        if supplier is not None:
            # A validated loader edge may have a different caller-local name.
            # Require one explicit map owner and its effective binding.
            rows, proof = facts.map(target)
            local = [row for row in rows if row.address == address]
            if (
                len(local) == 1
                and not local[0].is_alias
                and bindings.get(local[0].name) == address
            ):
                return (*binding_evidence.values(), proof)
        if address not in declarations:
            declarations[address] = _caller_declaration(facts, identity, address)
        return (declarations[address],) if declarations[address] else ()

    for site, address in transfers:
        proof = (
            caller.evidence[0],
            replace(caller.evidence[1], address=site),
            caller.evidence[2],
        )
        destination = _reviewed_endpoint(facts, caller, address)
        status = "confirmed" if destination else "unresolved"
        reason = "" if destination else "destination lacks a reviewed local entry"
        candidates = ()
        if not caller.payload.load_address <= address < caller.payload.payload_end:
            declared = [
                row
                for row in companions
                if any(
                    call["caller_address"] == site and call["target_address"] == address
                    for call in row["static_calls"]
                )
            ]
            observed = residency.get((site, address), [])
            if observed:
                candidates = tuple(
                    dict.fromkeys(
                        Endpoint.function(
                            FunctionId(
                                TargetId(
                                    row.supplier, row.declaration.supplier.disc_id
                                ),
                                address,
                            )
                        )
                        for row in observed
                        if row.supplier is not None
                    )
                )
                proof += tuple(
                    dict.fromkeys(
                        Evidence("reviewed-game-residency", path, digest)
                        for row in observed
                        for path, digest in row.inputs
                    )
                )
                if (
                    any(row.status == "ambiguous" for row in observed)
                    or len(candidates) > 1
                ):
                    status, reason = (
                        "ambiguous",
                        "conflicting residency declarations for this context and callsite",
                    )
                elif stale := next(
                    (row for row in observed if row.status == "stale"), None
                ):
                    status, reason = stale.status, stale.reason
                else:
                    row = observed[0]
                    if row.status != "validated":
                        status, reason = row.status, row.reason
                    else:
                        assert row.supplier is not None
                        supplier = facts.image(row.supplier)
                        candidate = _reviewed_endpoint(facts, supplier, address)
                        caller_proof = bound(address, row.supplier)
                        if candidate and caller_proof:
                            destination, status, reason = candidate, "confirmed", ""
                            proof += (
                                supplier.evidence
                                + (facts.map(row.supplier)[1],)
                                + caller_proof
                            )
                        else:
                            reason = "validated residency lacks a reviewed transfer endpoint or caller binding"
            elif declared:
                candidates = tuple(
                    candidate
                    for row in declared
                    if (
                        candidate := _reviewed_endpoint(
                            facts, facts.image(row["companion"]), address
                        )
                    )
                )
                status = "ambiguous" if len(candidates) > 1 else "unresolved"
                reason = "verified companion call is a load-context lead, not runtime residency proof"
            elif manifest.kind == "emi" and resident_target in facts.manifests:
                resident = facts.image(resident_target)
                candidate = _reviewed_endpoint(facts, resident, address)
                if candidate:
                    candidates = (candidate,)
                    caller_proof = bound(address)
                    proof += (
                        resident.evidence
                        + (facts.map(resident_target)[1],)
                        + caller_proof
                    )
                    reason = (
                        "caller binding and resident entry agree; game-code load context is not established"
                        if caller_proof
                        else "resident candidate lacks a reviewed caller binding"
                    )
            if not destination and not candidates and not declared and not observed:
                reason = "no reviewed supplier in the caller's load context"
        if destination and destination.target == target:
            proof += (facts.map(target)[1],)
        results.append(
            Relationship(
                "call", source, destination, status, proof, reason, candidates, address
            )
        )
    for site in indirect_call_sites(data, identity.address):
        results.append(
            Relationship(
                "call",
                source,
                None,
                "unresolved",
                (
                    caller.evidence[0],
                    replace(caller.evidence[1], address=site),
                    caller.evidence[2],
                ),
                "indirect register target is not established by the instruction",
            )
        )
    return tuple(sorted(results, key=lambda row: row.evidence[1].address))


def call_graph(
    root: Path, selector: str, *, context: str | None = None
) -> tuple[Relationship, ...]:
    """Return outgoing direct and indirect calls from an original reviewed function."""
    identity = parse_function_id(selector)
    with read_facts(root) as facts:
        return _original_calls(facts, identity, context)


def isolated_weak_export(
    manifest, symbols, units, source, name, destinations, read, *, binary_address=None
):
    """Recognize a distinct, unused weak export for paired native verification."""
    from harness.domain.symbols import parse_weak_symbol_bindings

    suffix = "_symbols.c" if binary_address is None else "_variables.c"
    if source not in manifest.support_sources or not source.endswith(suffix):
        return None
    unit = units[source]
    if (
        name not in unit["assembly_mentions"]
        or name in unit["dependency_mentions"]
        or name in unit["expanded_mentions"]
        or sum(row.get(name, 0) for row in unit["authored_counts"].values()) != 1
    ):
        return None
    text = mask_c_text(read(source).decode())
    address = parse_weak_symbol_bindings(text).get(name)
    if address is None:
        return None
    if binary_address is None:
        if address in destinations or address >= manifest.load_address:
            return None
    elif address != binary_address or name != f"D_{address:08X}":
        return None
    rows = [row for row in symbols if row.address == address or row.name == name]
    if (
        len(rows) != 1
        or rows[0].address != address
        or rows[0].name != name
        or rows[0].is_alias
        or (rows[0].is_raw and binary_address is None)
        or rows[0].symbol_type
    ):
        return None
    for peer in manifest.sources + manifest.support_sources:
        if peer != source and any(
            name in units[peer][key]
            for key in (
                "mentions",
                "expanded_mentions",
                "assembly_mentions",
                "dependency_mentions",
            )
        ):
            return None
    return {"kind": "export", "address": address}


def independent_functions(
    manifest, layout, payload, symbols, bindings, *, raw_entries=False
):
    """Return named local functions, excluding ambiguous or cross-image entries."""
    excluded = {r.supplier_address for r in manifest.game_residency}
    excluded.update(
        c.target_address for group in manifest.companions for c in group.static_calls
    )
    names = {}
    for row in symbols:
        raw_entry = raw_entries and row.name == f"func_{row.address:08X}"
        if (
            row.address in names
            or row.is_alias
            or row.symbol_type
            or (row.is_raw and not raw_entry)
        ):
            excluded.add(row.address)
        elif bindings.get(row.name) == row.address:
            names[row.address] = row.name
    return {
        step.name: step.virtual_start
        for step in layout.boundaries
        if step.is_function
        and step.name
        and step.virtual_start not in excluded
        and names.get(step.virtual_start) == step.name
        and step.virtual_end is not None
        and payload.load_address
        <= step.virtual_start
        < step.virtual_end
        <= payload.payload_end
    }


def _same_occurrences(unit, name, *lines):
    expected = {str(line): 1 for line in lines}
    return all(
        {str(n): row[name] for n, row in unit[key].items() if name in row} == expected
        for key in ("authored_counts", "expanded_counts")
    )


def _unit_prototype(text, name, line):
    declaration = mask_c_text(text).splitlines()[line - 1]
    if not re.fullmatch(rf"\s*void\s+{re.escape(name)}\s*\(void\)\s*;\s*", declaration):
        return False
    declarations = [row for row in declaration_records(text) if name in row.names]
    return (
        len(declarations) == 1
        and declarations[0].kind == "prototype"
        and not declarations[0].diagnostic
    )


def peer_bin_entry(
    region, entry, functions, raw_functions, requested, new_names, authored_claims
):
    """Identify a retained jump destination without assigning a caller to the bytes."""
    target = entry.virtual_start
    raw = f"func_{target:08X}"
    named = (
        entry.name not in requested | new_names and functions.get(entry.name) == target
    )
    if region.kind == "bin" and raw not in requested:
        if entry.kind == "asm" and entry.source is None:
            return raw_functions.get(raw) == target
        return bool(
            named
            and entry.kind == "c"
            and entry.source
            and authored_claims().get(target) == entry.source
        )
    if region.kind != "textbin" or not named or entry.kind != "asm" or entry.source:
        return False
    claims = authored_claims()
    return target not in claims and not any(
        region.virtual_start <= a < region.virtual_end for a in claims
    )


def executable_imports(manifest, symbols, bindings, candidates, read):
    """Find a unique weak origin for each unedited executable import."""
    from harness.domain.symbols import parse_weak_symbol_bindings

    if not candidates:
        return {}
    mapped = defaultdict(list)
    for row in symbols:
        mapped[row.address].append(row.name)
    origins = defaultdict(list)
    for path in manifest.support_sources:
        if not path.endswith("_symbols.c"):
            continue
        weak = parse_weak_symbol_bindings(mask_c_text(read(path).decode()))
        for name in candidates & weak.keys():
            address = bindings[name]
            if weak[name] == address and mapped[address] == [name]:
                origins[name].append((address, path))
    return {
        (manifest.id.value, name): entries[0]
        for name, entries in origins.items()
        if len(entries) == 1
    }


def support_call_owner(
    text, unit, name, address, symbols, executable_calls, *, leading_import=False
):
    """Identify a copied executable call sequence in an unclaimed support helper.

    This accounts for other spellings only. It cannot authorize a foreign edit
    or establish which executable is resident at runtime.
    """
    from harness.domain.functions import parse_function_records

    if parse_function_records(text, validate_progress=False):
        return None
    mapped = {
        row.name: row.address for row in symbols if not row.is_alias and not row.is_raw
    }
    tagged = []
    leading = None
    for number, (line, code) in enumerate(
        zip(text.splitlines(), mask_c_text(text).splitlines(), strict=True), 1
    ):
        match = re.fullmatch(r"\s*(?:\w+\s*=\s*)?(\w+)\s*\(\s*\)\s*;\s*", code)
        if not match:
            continue
        if leading_import and match[1] == name:
            lines = [number]
            if name not in unit["external_counts"]:
                # A prototype in the translation unit contributes one more
                # occurrence than a declaration supplied by a header.
                if code.strip() != f"{name}();":
                    return None
                before = [
                    int(n)
                    for n, row in unit["authored_counts"].items()
                    if name in row and 0 < int(n) < number
                ]
                if len(before) != 1 or not _unit_prototype(text, name, before[0]):
                    return None
                lines.extend(before)
            if (
                tagged
                or leading is not None
                or mapped.get(name) != address
                or not _same_occurrences(unit, name, *lines)
                or name not in unit["assembly_mentions"]
                or name in unit["unattributed_expansion"]
                or name in unit["dependency_mentions"]
            ):
                return None
            leading = (name, address)
            continue
        tag = re.search(r"/\*\s*@source (0x[0-9a-fA-F]{8}) @kind data\s*\*/\s*$", line)
        if tag and mapped.get(match[1]) == int(tag[1], 16):
            if (
                not _same_occurrences(unit, match[1], number)
                or match[1] not in unit["assembly_mentions"]
                or any(
                    match[1] in unit[key]
                    for key in (
                        "unattributed_expansion",
                        "external_counts",
                        "dependency_mentions",
                    )
                )
            ):
                return None
            tagged.append((match[1], mapped[match[1]]))
    if len(set(tagged)) < 2:
        return None
    if leading_import:
        if leading is None:
            return None
    elif tagged.count((name, address)) != 1:
        return None
    owners = []
    for owner, caller, calls in executable_calls:
        if leading and (not calls or calls[0] != leading or calls.count(leading) != 1):
            continue
        for start in range(len(calls) - len(tagged) + 1):
            if calls[start : start + len(tagged)] == tagged:
                owners.append(
                    {
                        "owner": owner,
                        "caller": caller,
                        "calls": [leading, *tagged] if leading else tagged,
                    }
                )
    return owners[0] if len(owners) == 1 else None


# Retained assembly has no C reference to rename. Pin both the reviewed
# caller range and its shipped image without resolving a loaded supplier.
def retained_loader_call(image, base, region, bindings, pc, destination, entry):
    """Read the requested slot and numerical JAL without inferring residency."""
    import struct

    if (
        region.kind != "bin"
        or region.source
        or region.virtual_end != pc + 24
        or region.virtual_start != pc - 48
        or pc % 4
        or not base <= region.virtual_start < region.virtual_end <= base + len(image)
        or not entry
        or entry.kind != "bin"
        or entry.source
        or not entry.virtual_end
        or not base
        <= entry.virtual_start
        <= destination
        < destination + 8
        <= entry.virtual_end
        <= base + len(image)
        or image[destination - base : destination - base + 8] != bytes(8)
    ):
        return None
    start = region.virtual_start
    code = image[start - base : region.virtual_end - base]
    words = struct.unpack("<18I", code)
    calls = dict(static_jals(code, start))
    if (
        words[:2] != (0x27BDFFE8, 0xAFBF0010)
        or words[3] >> 16 != 0x2404
        or calls.get(start + 8) != bindings.get("initStreamSlot")
        or calls.get(start + 16) != bindings.get("isEmiLoaderReady")
        or words[5:8] != (0, 0x14400005, 0)
        or len(calls) != 4
        or start + 32 not in calls
        or words[9:12] != (0x24040001, 0x08000000 | ((start + 16) >> 2 & 0x03FFFFFF), 0)
        or calls.get(pc) != destination
        or words[13:] != (0, 0x8FBF0010, 0x27BD0018, 0x03E00008, 0)
    ):
        return None
    slot = words[3] & 0xFFFF
    offset = bindings.get("emiSlotLbaTable", 0) - base + slot * 4
    if slot >= 0x8000 or not 0 <= offset <= len(image) - 4:
        return None
    return {
        "function": start,
        "site": pc,
        "kind": "jal",
        "source": None,
        "unmapped_jal": destination,
        "unresolved_supplier": True,
        "requested_slot": slot,
        "lba": struct.unpack_from("<I", image, offset)[0],
        "retained_sha256": hashlib.sha256(code).hexdigest(),
    }


def retained_numeric_call(scope, owner, sites, unit, read):
    """Bind unchanged numeric operands without identifying the loaded supplier."""
    authored = [s for s in sites if s["source"]]
    if not authored or len({(s["source"], s["function"]) for s in authored}) != 1:
        return None
    source = authored[0]["source"]
    caller = authored[0]["function"]
    name = f"func_{scope[1]:08X}"
    calls = [s["site"] for s in authored]
    if (
        any(s["kind"] != "jal" for s in sites)
        or any(
            not s.get("retained_sha256") or not s.get("unresolved_supplier")
            for s in sites
            if not s["source"]
        )
        or name not in unit["assembly_mentions"]
        or any(
            name in unit[key]
            for key in (
                "dependency_mentions",
                "unattributed_expansion",
                "external_counts",
            )
        )
    ):
        return None
    lines = mask_c_text(read(source).decode()).splitlines()
    occurrences = [
        i for i, line in enumerate(lines, 1) if re.search(rf"\b{name}\b", line)
    ]
    uses = [
        i
        for i in occurrences
        if re.search(rf"\b{name}\s*\(", lines[i - 1])
        and not re.match(rf"\s*(?:extern\s+)?\w+\s+{name}\s*\(", lines[i - 1])
    ]
    if len(uses) != len(calls) or len(occurrences) != len(uses) + 1:
        return None
    expected = dict.fromkeys(occurrences, 1)
    for key in ("authored_counts", "expanded_counts"):
        if {
            int(n): row[name] for n, row in unit[key].items() if name in row
        } != expected:
            return None
    return {
        "owner": owner,
        "kind": "call",
        "address": scope[1],
        "caller": caller,
        "sites": calls,
        "lines": uses,
        "unresolved_supplier": True,
    }


def sibling_hook(alias, edited):
    """Recognize two distinct hook stores in one reviewed publisher."""

    return (
        alias.get("kind") == edited.get("kind") == "pointer"
        and alias.get("caller") is not None
        and alias["caller"] == edited.get("caller")
        and alias.get("address") != edited.get("address")
        and alias.get("slot") != edited.get("slot")
        and all(
            isinstance(item.get("slot_address"), int) and item["slot_address"] % 4 == 0
            for item in (alias, edited)
        )
        and alias["slot_address"] != edited["slot_address"]
    )


def unchanged_hook_claims(
    units, owners, spelling, destination, edited, sites, functions, hook_pointer
):
    """Require native checks for unchanged hook publishers in other overlays."""
    claims = {}
    for source, unit in units.items():
        owner = owners[source]
        if (
            owner not in edited
            and owner not in sites
            and spelling in unit["mentions"]
            and functions[owner].get(spelling) == destination
            and (pointer := hook_pointer(owner, source, spelling, destination))
        ):
            claims[source] = {spelling: {"owner": owner, **pointer}}
    return claims


def unused_header_site(unit, name):
    """Locate a single expansion from a header with no local or assembly use."""
    if (
        unit.get("external_counts", {}).get(name) != 1
        or name in unit.get("unattributed_expansion", ())
        or any(
            name in unit[key]
            for key in ("mentions", "assembly_mentions", "dependency_mentions")
        )
        or any(name in counts for counts in unit.get("expanded_counts", {}).values())
    ):
        return None
    sites = [
        (header, int(line))
        for header, lines in unit.get("expanded_headers", {}).items()
        for line, counts in lines.items()
        if counts.get(name) == 1
    ]
    return sites[0] if len(sites) == 1 else None


def condition_call_line(text, line, name):
    """Locate the enclosing short-circuit condition for one direct call."""
    from harness.common.lexicon import c_preprocessing_tokens, expression_end

    lines = mask_c_text(text).splitlines()
    if not re.search(rf"\b{re.escape(name)}\s*\(", lines[line - 1]):
        return None
    start = line - 1
    while start and lines[start - 1].rstrip().endswith(("||", "&&")):
        start -= 1
    if start == line - 1 or not re.match(r"\s*if\s*\(", lines[start]):
        return line
    end = line
    while end < len(lines) and not any(ch in lines[end - 1] for ch in ";{}"):
        end += 1
    tokens = c_preprocessing_tokens(" ".join(lines[start:end]))
    if (
        tokens[:2] == ("if", "(")
        and tokens[-1:] == ("{",)
        and tokens.count(name) == 1
        and expression_end(tokens, 1) == len(tokens) - 1
    ):
        return start + 1
    return line


def paired_condition_line(lines, calls, name):
    """GCC attributes both calls in a short-circuit condition to the if line."""
    if len(calls) != 2 or calls[1] != calls[0] + 1:
        return False
    call = rf"{re.escape(name)}\(\s*&\w+->\w+(?:,\s*&\w+->\w+)+\)\s*>\s*0"
    return bool(
        re.fullmatch(rf"\s*if\s*\(\s*{call}\s*\|\|\s*", lines[calls[0] - 1])
        and re.fullmatch(rf"\s*{call}\s*\)\s*\{{\s*", lines[calls[1] - 1])
    )


def local_header_site(unit, name, manifest):
    headers = [
        (path, int(line))
        for path, lines in unit["expanded_headers"].items()
        for line, counts in lines.items()
        if counts.get(name) == 1
    ]
    if (
        len(headers) != 1
        or unit["external_counts"].get(name) != 1
        or headers[0][0] not in manifest.headers
    ):
        return None
    return headers[0]


@lru_cache(maxsize=64)
def _header_prototype(text, line, name):
    prototype = statement_at(mask_c_text(text).splitlines(), line)
    typed = False
    types = r"void|[us](?:8|16|32)"
    if match := re.search(r"\(\s*(\w+)\s*\*\s*\w+\s*\)", prototype):
        if any(
            row.kind == "struct" and row.names == (match[1],) and not row.diagnostic
            for row in declaration_records(text)
        ):
            types += "|" + re.escape(match[1])
    pointer = rf"(?:const\s+)?(?:{types})\s*\*\s*\w+"
    mixed = r"(?:const\s+)?\w+\s*\*\s*\w+(?:\s*,\s*[us](?:8|16|32)\s+\w+)+"
    if re.fullmatch(
        rf"\s*(?:void|[us](?:8|16|32))\s+{re.escape(name)}\s*\((?:[^;{{}}*()]+|{pointer}(?:\s*,\s*{pointer})*|{mixed})\)\s*;\s*",
        prototype,
    ):
        rows = [row for row in declaration_records(text) if name in row.names]
        typed = (
            len(rows) == 1
            and rows[0].kind == "prototype"
            and not rows[0].diagnostic
            and len(rows[0].declarators) == 1
            and "..." not in prototype
        )
    return prototype, typed


def unused_mapped_prototype(span, bindings, text, unit, lines, name, address):
    """Match a single active prototype to an independently mapped C function."""
    return (
        span
        and span.kind == "c"
        and span.name == name
        and span.virtual_start == address
        and bindings.get(name) == address
        and sum(lines.values()) == 1
        and name not in unit["unattributed_expansion"]
        and _header_prototype(text, int(next(iter(lines))), name)[1]
    )


def has_local_prototype(
    unit, name, manifest, read, *, unused_address=None, typed_argument=False
):
    site = local_header_site(unit, name, manifest)
    if not site:
        return False
    path, line = site
    text = read(path).decode()
    prototype, typed = _header_prototype(text, line, name)
    if typed_argument and typed:
        return True
    if (
        unused_address is not None
        and not any(
            name in unit[k]
            for k in ("mentions", "assembly_mentions", "dependency_mentions")
        )
        and re.fullmatch(
            rf"\s*(?:s16|s32)\s+{re.escape(name)}\s*\([^;{{}}]*\)\s*;\s*", prototype
        )
    ):
        rows = [r for r in declaration_records(text) if name in r.names]
        return (
            len(rows) == 1
            and rows[0].kind == "prototype"
            and not rows[0].diagnostic
            and len(rows[0].declarators) == 1
            and parse_declaration_source_tag(text, name) == unused_address
        )
    if (
        name.startswith("func_")
        and name not in unit["mentions"]
        and name not in unit["assembly_mentions"]
        and name not in unit["dependency_mentions"]
    ):
        declarations = [r for r in declaration_records(text) if name in r.names]
        return (
            len(declarations) == 1
            and declarations[0].kind == "prototype"
            and not declarations[0].diagnostic
            and len(declarations[0].declarators) == 1
            and bool(
                re.fullmatch(
                    rf"\s*void\s+{re.escape(name)}\s*\([^;{{}}]*\)\s*;\s*", prototype
                )
            )
        )
    if not re.fullmatch(rf"\s*void\s+{re.escape(name)}\s*\(void\)\s*;\s*", prototype):
        return False
    return True


def isolated_prototype(unit, text, name, address):
    """Require a single active, address-tagged prototype with no compiled use."""
    match = external_prototype(text, mask_c_text(text), name, address)
    return (
        match is not None
        and name in unit["expanded_mentions"]
        and name not in unit["assembly_mentions"]
        and name not in unit["dependency_mentions"]
        and name not in unit["unattributed_expansion"]
        and name not in unit["external_counts"]
        and _same_occurrences(
            unit, name, text.count("\n", 0, match.start("symbol")) + 1
        )
    )


def tagged_local_calls(unit, name, address, source, sites, read):
    """Account for direct calls to a separately mapped overlay entry."""
    from harness.domain.functions import parse_function_records

    if (
        not source.endswith(".c")
        or name not in unit["assembly_mentions"]
        or name in unit["dependency_mentions"]
        or name in unit["unattributed_expansion"]
        or name in unit["external_counts"]
    ):
        return False
    text = read(source).decode()
    masked = mask_c_text(text)
    prototype = external_prototype(text, masked, name, address)
    if not prototype:
        return False
    numbers = sorted(
        int(n) for n, row in unit["authored_counts"].items() if name in row
    )
    if (
        len(numbers) < 2
        or numbers[0] != masked.count("\n", 0, prototype.start("symbol")) + 1
        or not _same_occurrences(unit, name, *numbers)
    ):
        return False
    lines = masked.splitlines()
    token = re.escape(name)
    direct = re.compile(
        rf"\s*(?:{token}\(\d+, \d+(?:, \d+)?\);|if \(\({token}\(\) & 0xFF\) == 0\) \{{)\s*"
    )
    calls = numbers[1:]
    if not all(direct.fullmatch(lines[n - 1]) for n in calls):
        return False
    local = [site for site in sites if site["source"] == source]
    if len(local) != len(calls) or len({s["site"] for s in local}) != len(calls):
        return False
    return any(
        record.kind == "function"
        and text.count("\n", 0, record.implementation_start) < calls[0]
        and calls[-1] <= text.count("\n", 0, record.implementation_end) + 1
        and all(s["kind"] == "jal" and s["function"] == record.address for s in local)
        for record in parse_function_records(text, validate_progress=False)
    )


def local_function_use(unit, name, address, source, manifest, sites, read):
    """Accept a local definition, or a reviewed direct call and its prototype."""
    from harness.domain.functions import parse_function_records
    from harness.domain.symbols import parse_weak_symbol_bindings

    if name in unit["dependency_mentions"] or not source.endswith(".c"):
        return False
    if name in unit["external_counts"]:
        if not has_local_prototype(unit, name, manifest, read, typed_argument=True):
            return False
        if name not in unit["mentions"] and name not in unit["assembly_mentions"]:
            return name not in unit["unattributed_expansion"]
    if name not in unit["mentions"]:
        return False
    text = read(source).decode()
    if name not in unit["assembly_mentions"]:
        return isolated_prototype(unit, text, name, address)
    lines = [n for n, row in unit["authored_counts"].items() if name in row]
    if len(lines) not in (1, 2):
        return False
    if (
        source in manifest.support_sources
        and parse_weak_symbol_bindings(text).get(name) == address
    ):
        return (
            len(lines) == 1
            and unit["authored_counts"][lines[0]][name] == 1
            and (
                name not in unit["expanded_mentions"]
                or (
                    name in unit["external_counts"]
                    and name not in unit["unattributed_expansion"]
                    and not any(name in row for row in unit["expanded_counts"].values())
                )
            )
        )
    if not _same_occurrences(unit, name, *lines):
        return False
    if len(lines) == 1 and unit.get("expanded_definitions", {}).get(name) == address:
        return True
    if name in unit["unattributed_expansion"]:
        return False
    line_number = max(map(int, lines))
    if len(lines) == 2:
        if name in unit["external_counts"]:
            return False
        prototype = min(map(int, lines))
        if not _unit_prototype(text, name, prototype):
            return False
    for record in parse_function_records(text, validate_progress=False):
        if record.kind != "function" or not (
            text.count("\n", 0, record.implementation_start)
            < line_number
            <= text.count("\n", 0, record.implementation_end) + 1
        ):
            continue
        if (record.spelling, record.address) == (name, address):
            return len(lines) == 1
        if any(
            site["source"] == source
            and site["function"] == record.address
            and site["kind"] == "jal"
            for site in sites
        ):
            line = mask_c_text(text).splitlines()[line_number - 1]
            return bool(re.fullmatch(rf"\s*{re.escape(name)}\s*\(\s*\)\s*;\s*", line))
    return False
