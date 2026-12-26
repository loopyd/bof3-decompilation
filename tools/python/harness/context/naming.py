"""Read-only naming-lane facts from one target's explicit claims and own bytes."""

from __future__ import annotations

from harness.common.paths import (
    target_symbols_path,
    target_config_dir,
    TARGET_MANIFEST_NAME,
    TARGET_SYMBOLS_NAME,
)

import hashlib
import json
from pathlib import Path
import re
import shlex
import struct

from ..domain.ids import parse_function_id
from ..domain.mips import data_references
from ..familiars.context import call_leads
from ..familiars.shape import same_shape
from ..domain.symbols import parse_map
from ..domain.tags import function_source_addresses
from .base import ContextSection
from .headers import header_sections
from .stable import load_manifest


_DISPATCH = re.compile(r"EMI_DEFINE_DISPATCHER\(\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*\)")
_MAX_SOURCE_BYTES = 48000
_MAX_SPAN_BYTES = 4096


def _pin(root: Path, path: Path) -> dict:
    data = path.read_bytes()
    return {
        "path": path.relative_to(root).as_posix(),
        "sha256": hashlib.sha256(data).hexdigest(),
        "bytes": len(data),
    }


def canonical_lead_sections(
    root: Path, leads: tuple[str, ...]
) -> tuple[list[ContextSection], list[dict], list[str]]:
    """Resolve only supplied sibling selectors; never inspect their payloads."""
    sections = []
    records = []
    gaps = []
    emitted_sources = set()
    for value in sorted(set(leads)):
        function = parse_function_id(value)
        manifest = load_manifest(root, function.target.value)
        if manifest is None:
            gaps.append(f"unknown canonical lead target: {function.target}")
            continue
        map_path = target_symbols_path(root, manifest.id)
        try:
            symbols = parse_map(map_path.read_text(), source=str(map_path))
        except (OSError, UnicodeError, ValueError) as error:
            gaps.append(f"{value}: canonical lead map unavailable or invalid: {error}")
            continue
        names = [row.name for row in symbols if row.address == function.address]
        owners = []
        for relative in dict.fromkeys((*manifest.sources, *manifest.support_sources)):
            path = root / relative
            if Path(relative).is_absolute() or not path.resolve().is_relative_to(
                root.resolve()
            ):
                raise ValueError(f"canonical lead claim leaves repository: {relative}")
            if (
                path.suffix != ".c"
                or relative == manifest.psyq_source
                or not path.is_file()
            ):
                continue
            text = path.read_text()
            if function.address in function_source_addresses(text):
                owners.append(_pin(root, path))
                if relative not in emitted_sources:
                    if len(text.encode()) <= _MAX_SOURCE_BYTES:
                        sections.append(
                            ContextSection(f"canonical source lead: {relative}", text)
                        )
                        emitted_sources.add(relative)
                    else:
                        gaps.append(
                            f"canonical source exceeds context bound: {relative}"
                        )
        if len(owners) != 1 or not names:
            gaps.append(f"{value}: canonical lead needs one source and a map name")
        records.append(
            {
                "selector": str(function),
                "map_names": names,
                "map": _pin(root, map_path),
                "sources": owners,
                "proof": "source and map lead only; original foreign bytes not read or claimed equal",
            }
        )
    return sections, records, gaps


def _lane_commands(target: str, selectors: list[str]) -> dict[str, str]:
    def pipe(node, **fields):
        batch = json.dumps([{node: fields}], separators=(",", ":"))
        return f"printf '%s\\n' {shlex.quote(batch)} | bin/harness"

    def naming(command, **fields):
        return pipe(
            "naming",
            command=command,
            target=target,
            json=True,
            decode_json=True,
            **fields,
        )

    receipt = "out/NEW_LANE/check.json"
    return {
        "inventory": naming("list", selectors=selectors),
        "dry": naming("rename", old="OLD", new="NEW", dry_run=True),
        "apply": naming("rename", old="OLD", new="NEW"),
        "check": naming("check", selectors=selectors, output=receipt),
        "gate": pipe(
            "lift gate",
            target_id=target,
            naming_check=receipt,
            json=True,
            decode_json=True,
        ),
    }


def naming_lane_sections(
    root: Path, target: str, selectors: tuple[str, ...], *, leads: tuple[str, ...] = ()
) -> list[ContextSection]:
    """Prefill selected identities without compiling, mutating or reading foreign media."""
    manifest = load_manifest(root, target)
    if manifest is None:
        raise ValueError(f"unknown naming target: {target}")
    for relative in (
        manifest.binary,
        manifest.splat,
        *manifest.sources,
        *manifest.support_sources,
        *manifest.headers,
    ):
        path = root / relative
        if Path(relative).is_absolute() or not path.resolve().is_relative_to(
            root.resolve()
        ):
            raise ValueError(f"naming context claim leaves repository: {relative}")
    from ..domain.layout import parse_splat_layout

    functions = tuple(
        sorted(
            (parse_function_id(value) for value in selectors),
            key=lambda value: value.address,
        )
    )
    if not functions or len({f.address for f in functions}) != len(functions):
        raise ValueError("naming-lane requires distinct selectors")
    if any(f.target.value != target for f in functions):
        raise ValueError("naming-lane selectors must belong to TARGET")
    config = target_config_dir(root, target)
    map_path, splat_path = config / TARGET_SYMBOLS_NAME, root / manifest.splat
    symbols = parse_map(map_path.read_text(), source=str(map_path))
    names = {symbol.address: symbol.name for symbol in symbols}
    aliases: dict[int, list[str]] = {}
    for symbol in symbols:
        aliases.setdefault(symbol.address, []).append(symbol.name)
    splat_text = splat_path.read_text()
    layout = parse_splat_layout(splat_path, manifest.load_address)
    claimed = tuple(dict.fromkeys((*manifest.sources, *manifest.support_sources)))
    source_bytes = {
        rel: (root / rel).read_bytes()
        for rel in claimed
        if rel != manifest.psyq_source
        and Path(rel).suffix == ".c"
        and (root / rel).is_file()
    }
    texts = {
        rel: data.decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")
        for rel, data in source_bytes.items()
    }
    sources: dict[int, list[str]] = {}
    members_by_source = {
        rel: function_source_addresses(text) for rel, text in texts.items()
    }
    for rel, addresses in members_by_source.items():
        for address in addresses:
            sources.setdefault(address, []).append(rel)
    binary = root / manifest.binary
    payload = binary.read_bytes() if binary.is_file() else None
    gaps = (
        [] if payload is not None else [f"own payload unavailable: {manifest.binary}"]
    )
    # The boundary SHA-1 is an input identity, not a compiled-byte measurement.
    sha1 = re.search(r"^\s*sha1:\s*['\"]?([0-9a-fA-F]{40})", splat_text, re.MULTILINE)
    if (
        payload is not None
        and sha1
        and hashlib.sha1(payload).hexdigest() != sha1[1].lower()
    ):
        raise ValueError("own payload does not match reviewed Splat SHA-1")
    selected_sources: set[str] = set()
    rows = []
    streams: list[tuple[str, bytes]] = []
    for function in functions:
        address = function.address
        owners = tuple(dict.fromkeys(sources.get(address, ())))
        if len(owners) != 1:
            gaps.append(f"{function}: expected one metadata owner, found {len(owners)}")
        selected_sources.update(owners)
        boundary = layout.find_boundary_at(address)
        offset = (
            boundary.file_start
            if boundary is not None
            else address - manifest.load_address
        )
        following = boundary.file_end if boundary is not None else None
        row = {
            "selector": str(function),
            "address": f"0x{address:08X}",
            "name": names.get(address),
            "map_names": aliases.get(address, []),
            "sources": list(owners),
            "payload_offset": offset,
            "next_reviewed_offset": following,
        }
        if (
            payload is not None
            and boundary is not None
            and boundary.is_function
            and following is not None
            and 0 <= offset < following <= len(payload)
        ):
            span = payload[offset:following]
            row["original_span"] = {
                "bytes": len(span),
                "sha256": hashlib.sha256(span).hexdigest(),
            }
            if len(span) % 4 == 0 and len(span) <= _MAX_SPAN_BYTES:
                words = struct.unpack(f"<{len(span) // 4}I", span)
                row["original_span"]["little_endian_words"] = [
                    f"{word:08X}" for word in words
                ]
                row["call_leads"] = call_leads(span, address, names, limit=64)
                row["direct_data_references"] = [
                    {
                        "offset": off,
                        "address": f"0x{dest:08X}",
                        "kind": kind,
                        "opcode": opcode,
                        "local_name": names.get(dest),
                    }
                    for off, dest, kind, opcode in data_references(span)
                ]
                streams.append((str(function), span))
                from harness.domain.mips import pointer_load

                # Exact macro-shaped dispatcher facts, not a general disassembler.
                if (
                    len(words) == 17
                    and pointer_load(words, 2) is not None
                    and words[4] & 0xFFFF0000 == 0x90420000
                    and words[7] & 0xFFFF0000 == 0x3C010000
                    and words[9] & 0xFFFF0000 == 0x8C220000
                    and all(
                        words[index] == expected
                        for index, expected in {
                            2: 0x27BDFFE8,
                            3: 0xAFBF0010,
                            5: 0,
                            6: 0x00021080,
                            8: 0x00220821,
                            10: 0,
                            11: 0x0040F809,
                            12: 0,
                            13: 0x8FBF0010,
                            14: 0x27BD0018,
                            15: 0x03E00008,
                            16: 0,
                        }.items()
                    )
                ):
                    low = words[9] & 0xFFFF
                    table = ((words[7] & 0xFFFF) << 16) + (
                        low - 0x10000 if low & 0x8000 else low
                    )
                    position = table - manifest.load_address
                    members = []
                    for index in range(16):
                        pos = position + index * 4
                        if not 0 <= pos <= len(payload) - 4:
                            break
                        value = struct.unpack_from("<I", payload, pos)[0]
                        if (
                            not manifest.load_address
                            <= value
                            < manifest.load_address + len(payload)
                        ):
                            break
                        members.append(
                            {
                                "index": index,
                                "address": f"0x{value:08X}",
                                "name": names.get(value),
                                "sources": sources.get(value, []),
                            }
                        )
                    row["dispatcher"] = {
                        "record_offset": words[4] & 0xFFFF,
                        "table": f"0x{table:08X}",
                        "table_window": members,
                        "window_limit": 16,
                        "runtime_bound": "not established; original index is unclamped",
                    }
            else:
                gaps.append(
                    f"{function}: span words omitted; request a bounded own-byte window if needed"
                )
        else:
            gaps.append(f"{function}: complete reviewed byte interval unavailable")
        rows.append(row)
    selected_names = {row["name"] for row in rows if row["name"]}
    raw_names = {f"func_{f.address:08X}" for f in functions}
    reference = re.compile(
        r"\b(?:" + "|".join(map(re.escape, sorted(selected_names | raw_names))) + r")\b"
    )
    references = []
    local_dispatchers = []
    for rel, text in texts.items():
        for match in _DISPATCH.finditer(text):
            local_dispatchers.append(
                {
                    "source": rel,
                    "variant": match[1],
                    "name": match[2],
                    "table": match[3],
                }
            )
        if rel in selected_sources:
            continue
        hits = [
            f"{index}: {line}"
            for index, line in enumerate(text.splitlines(), 1)
            if reference.search(line)
        ]
        if hits:
            references.append(
                {
                    "path": rel,
                    "hits": hits,
                    "kind": "lexical lead; distinguish comments from calls",
                }
            )
    shape_groups: list[list[tuple[str, bytes]]] = []
    for selector, data in streams:
        group = next(
            (members for members in shape_groups if same_shape(members[0][1], data)),
            None,
        )
        if group is None:
            shape_groups.append([(selector, data)])
        else:
            group.append((selector, data))
    pairs = []
    for members in shape_groups:
        if len(members) < 2:
            continue
        anchor, data = members[0]
        pairs.append(
            {
                "anchor": anchor,
                "comparisons": [
                    {
                        "selector": selector,
                        "same_shape": same_shape(data, other),
                        "different_byte_offsets": [
                            i for i, (a, b) in enumerate(zip(data, other)) if a != b
                        ],
                        "different_words": [
                            {
                                "offset": offset,
                                "anchor": f"{int.from_bytes(data[offset : offset + 4], 'little'):08X}",
                                "member": f"{int.from_bytes(other[offset : offset + 4], 'little'):08X}",
                            }
                            for offset in range(0, len(data), 4)
                            if data[offset : offset + 4] != other[offset : offset + 4]
                        ],
                    }
                    for selector, other in members[1:]
                ],
                "basis": "harness.familiars.shape.same_shape on complete owned spans; semantic same-role and finer-contrast review still required",
            }
        )
    selected_addresses = {f.address for f in functions}
    group_members = [
        {
            "path": rel,
            "sha256": hashlib.sha256(source_bytes[rel]).hexdigest(),
            "bytes": len(source_bytes[rel]),
            "members": [
                {
                    "address": f"0x{address:08X}",
                    "name": names.get(address),
                    "selected": address in selected_addresses,
                }
                for address in members_by_source[rel]
            ],
        }
        for rel in sorted(selected_sources)
    ]
    sections = []
    for rel in sorted(selected_sources):
        text = texts[rel]
        if len(text.encode()) > _MAX_SOURCE_BYTES:
            gaps.append(
                f"{rel}: full source exceeds {_MAX_SOURCE_BYTES} bytes; read its selected function ranges explicitly"
            )
        else:
            sections.append(ContextSection(rel, text))
    header_context, header_inputs, header_gaps = header_sections(
        root, {rel: texts[rel] for rel in sorted(selected_sources)}, manifest.headers
    )
    sections.extend(header_context)
    gaps.extend(header_gaps)
    canonical_context, canonical_leads, canonical_gaps = canonical_lead_sections(
        root, leads
    )
    sections.extend(canonical_context)
    gaps.extend(canonical_gaps)
    facts = {
        "target": target,
        "selectors": rows,
        "load_address": f"0x{manifest.load_address:08X}",
        "inputs": [
            _pin(root, config / TARGET_MANIFEST_NAME),
            _pin(root, map_path),
            _pin(root, splat_path),
        ],
        "payload": _pin(root, binary)
        if payload is not None
        else {"path": manifest.binary, "available": False},
        "source_members": group_members,
        "local_dispatcher_name_leads": local_dispatchers,
        "canonical_source_leads": canonical_leads,
        "owned_reference_leads": references,
        "shape_pairs": pairs,
        "ordinal_check_contract": {
            "mechanical_comparator": "harness.familiars.shape.same_shape",
            "eligible_siblings": "another address in this target, or another target sharing a claimed source parent; it must carry a name with the proposed stem, and the same address is not its own sibling",
            "allowed_differences": "equal-length complete instruction streams with equal opcode/register operands and differences only in licensed immediate/address fields, including load/store record offsets and table bases",
            "not_proven": "Mechanical shape is necessary but does not establish the same semantic role or absence of finer contrast. It does not authorize foreign-payload reads.",
            "execution": "Use this owned-span comparison, named source leads and the rename dry run. A refusal or unresolved semantic question goes to the parent; do not inspect or recursively search checker internals.",
        },
        "headers": header_inputs,
        "commands": _lane_commands(target, [str(f) for f in functions]),
        "artifact_convention": {
            "ownership": "Use caller-supplied report and receipt paths when present. Otherwise choose a new lane-local directory under out/; do not inspect another lane to copy its convention.",
            "receipt_names": "Within that new directory use check.json, gate.stdout.log, gate.stderr.log and report.json. A combined rename keeps its receipt and full PRE copies in the harness-managed bundle out/naming/<target>/<OLD>-to-<NEW>/ rather than lane-local receipt files. Each attempt needs distinct new paths.",
            "report": "Use the caller's structured report path, or report.json in the new directory. Optional Markdown is a pointer only, not a second table or rationale.",
            "filename_authority": "The successful dry run's renames and edits fields declare the exact source paths. Apply must match that preview. Verify only those named paths and hashes; do not list the source directory or search other targets for a free filename. The allocator handles collisions.",
            "unexpected_path": "If a planned or resulting path is missing or inconsistent, preserve receipts and ask the parent instead of discovering another convention or allocation.",
        },
        "execution_handoff": {
            "naming_receipts": "Naming list/check support --json and exclusive --output. Rename prints its result JSON on stdout and keeps its receipt and PRE copies in the harness-managed bundle. Use the exact commands above.",
            "gate_log": "Save gate stdout and stderr separately. Never overwrite naming receipts. Replace NEW_LANE with a fresh lane directory and OLD/NEW with reviewed names.",
            "reconciliation_owner": "The parent owns starting/final dirty-tree reconciliation, HEAD, cross-target change checks and Git. Use its supplied scope and baseline, not worker git status/diff/log/rev-parse commands.",
            "unexpected_state": "If a supplied baseline or file is inconsistent, ask the parent. Do not inspect Git to recreate the handoff or prove another target was untouched.",
            "failure": "Preserve every invocation and request parent recovery on an unexpected invocation failure; do not improvise flags or retry a failed native verdict.",
        },
        "limits": [
            "No compilation, mutation, analyzer/index access or foreign payload read.",
            "This packet is not live measurement, a PRE snapshot, naming acceptance or a scope grant.",
            "Metadata and canonical names are leads. Inspect original instructions and consumers before choosing names.",
            "Shape normalization does not prove an ordinal licence. A table base alone need not distinguish roles.",
            "Source-reference leads cover only this manifest's explicit claims, not a whole-repository absence proof.",
            "Familiars call leads and data references are bounded static evidence, not negative coverage or ABI proof.",
            "Splat intervals are reviewed layout inputs; confirm complete function and delay-slot coverage before naming.",
            "Table windows stop at 16 entries and never establish runtime bounds.",
        ],
        "gaps": gaps,
    }
    return [
        ContextSection(
            "naming lane facts", json.dumps(facts, separators=(",", ":")) + "\n"
        ),
        *sections,
    ]
