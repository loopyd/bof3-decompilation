"""Target-local raw data addresses passed to authored function templates."""

import re
from pathlib import Path

from harness.build.expansion import expand_function_members
from harness.common.files import read_file
from harness.common.lexicon import mask_c_text
from harness.domain.functions import parse_function_records
from harness.domain.layout import parse_splat_layout
from harness.domain.mips import data_references
from harness.domain.symbols import (
    load_target_bindings,
    map_path,
    resolve_address_symbol,
)
from harness.domain.tags import parse_declaration_kind_tag, parse_declaration_source_tag
from harness.domain.target_units import authored_path, split_units, unit_path
from harness.match._asm_resolve import extract_original_bytes
from harness.match.storage import capture_data_binding


def capture_raw_storage(root, manifest, address, spelling, read, *, manifests):
    if resolve_address_symbol(spelling) != address or spelling != f"D_{address:08X}":
        raise ValueError("raw data spelling does not encode the selected address")
    name = map_path(root, manifest.id.value).relative_to(root).as_posix()
    bindings = load_target_bindings(
        root,
        manifest,
        manifests=manifests,
        read_file=lambda path: read(path.relative_to(root).as_posix()),
    )
    if address in bindings.values() or spelling in bindings:
        raise ValueError("raw address already has a reviewed binding")

    def storage_input(path):
        data = read(path)
        if path == name:
            data += f"\n{spelling} = 0x{address:08X};\n".encode()
        return data

    storage = capture_data_binding(
        root, manifest, address, spelling, storage_input, manifests=manifests
    )
    if storage["kind"] not in {"textbin", "data", "rodata"}:
        raise ValueError("raw address is not in initialized target storage")
    return storage


def section_bounds(text, target):
    units = split_units(text)
    markers = list(re.finditer(r"(?m)^[ \t]*/\* @target (\S+) \*/[ \t]*\r?\n", text))
    if [m[1] for m in markers] != list(units):
        raise ValueError("unrecognized target section markers")
    index = list(units).index(target)
    end = markers[index + 1].start() if index + 1 < len(markers) else len(text)
    return markers[index].end(), end


def raw_argument_source(
    root: Path, manifest, spelling, address, paths, manifests, *, mapped=False
):
    if len(paths) != 1 or paths[0].suffix != ".c":
        raise ValueError("raw argument requires a single owned C unit")
    path = paths[0]
    relative = path.relative_to(root).as_posix()
    target = manifest.id.value
    if relative in manifest.target_sources:
        relative = unit_path(target, relative)
        path = root / relative
    authored = authored_path(manifest, relative)
    source = read_file(root, relative).decode()
    if authored != relative:
        text = read_file(root, authored).decode()
        start, end = section_bounds(text, target)
        if (
            split_units(text)[target] != source
            or len(re.findall(rf"\b{spelling}\b", mask_c_text(text[start:end]))) != 2
        ):
            raise ValueError("raw argument is not confined to the target section")
    masked = mask_c_text(source)
    if (
        relative not in (*manifest.sources, *manifest.support_sources)
        or len(
            re.findall(rf"\b{spelling}\b", masked if authored != relative else source)
        )
        != 2
        or not re.search(rf"(?m)^\s*extern\s+(?:const\s+)?\w+\s+{spelling}\s*;", masked)
        or parse_declaration_source_tag(source, spelling) != address
        or parse_declaration_kind_tag(source, spelling)
        not in {"data", "rodata", "table"}
    ):
        raise ValueError("raw argument needs one matching tagged data extern and use")
    members = list(parse_function_records(source))
    records = [
        row
        for row in members
        if row.kind == "template"
        and row.status == "exact"
        and re.search(
            rf"[(,]\s*&\s*{spelling}\s*[,)]",
            masked[row.implementation_start : row.implementation_end],
        )
    ]
    if len(records) != 1 or any(r.status != "exact" for r in members):
        raise ValueError("raw address is not a literal exact template argument")
    record = records[0]
    member = expand_function_members(root, path)[record.address]
    body = mask_c_text(member.implementation).partition("{")[2]
    layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
    caller = layout.find_boundary_at(record.address)
    if (
        not caller
        or caller.kind != "c"
        or caller.source != relative
        or caller.name != member.symbol
        or caller.virtual_end is None
        or len(re.findall(rf"\b{spelling}\b", body)) != 1
        or not re.search(rf"&\s*{spelling}\b", body)
    ):
        raise ValueError(
            "raw argument lacks a unique expanded address use in its owner"
        )
    original = extract_original_bytes(
        root / manifest.binary,
        address=record.address,
        size=caller.virtual_end - record.address,
        load_address=manifest.load_address,
    )
    if [kind for _, dest, kind, _ in data_references(original) if dest == address] != [
        "address"
    ]:
        raise ValueError("raw argument lacks a unique original address materialization")
    capture = capture_data_binding if mapped else capture_raw_storage
    capture(
        root,
        manifest,
        address,
        spelling,
        lambda name: (root / name).read_bytes(),
        manifests=manifests,
    )
    return authored


def verify_raw_argument(root, plan, combined):
    from .foreign import ProspectiveForeignEdit, _inventory
    from .preservation import verify_prospective_view

    source = plan.raw_argument
    target = plan.target
    text = combined.before[source].decode()
    if plan.target_section:
        text = split_units(text)[target]
        source = unit_path(target, source)
    records = parse_function_records(text)
    selectors = [f"{target}@{r.address:08x}" for r in records]
    inventory = _inventory(root)
    view = verify_prospective_view(
        root,
        target,
        selectors,
        combined.before,
        combined.after,
        authored_sources=[plan.raw_argument],
        target_section_source=plan.raw_argument if plan.target_section else None,
        symbol_renames=[(plan.old, plan.new)],
        data_rows=[
            dict(
                address=plan.address,
                old=plan.old,
                new=plan.new,
                raw_argument=not plan.mapped_argument,
            )
        ],
        data_census=True,
    )
    imports = view["data_consumers"]
    expected = dict(imports["pre"][source])
    if (
        expected.pop(plan.old, None) != plan.address
        or plan.new in expected
        or imports["post"][source] != {**expected, plan.new: plan.address}
        or {address for path, _, address in view["exact_definitions"] if path == source}
        != {r.address for r in records}
        or view["delivery_blockers"]
    ):
        raise ValueError(
            "raw argument requires unchanged exact native coverage and imports"
        )
    census = {
        "inventory": inventory,
        "inputs": view["inputs"],
        "programs": view["programs"],
    }
    proof = ProspectiveForeignEdit(
        before=combined.before,
        after=combined.after,
        proofs={target: view},
        relationship_inputs={},
        manifest_inventory=inventory,
        census_inputs=census,
        requests={},
        spans=combined.replacements,
        sources={target: [plan.raw_argument]},
    )
    proof.verify_current(root)
    return {**census, "owned_composition": combined, "consumer_proof": proof}
