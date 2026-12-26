"""Repeated normalized instruction intervals from complete reviewed functions."""

from __future__ import annotations

import hashlib
from bisect import bisect_left
from collections import defaultdict
from pathlib import Path
from typing import TYPE_CHECKING, Any

from harness.domain.layout import parse_splat_layout
from harness.domain.manifests import load_target_manifests
from harness.domain.mips import normalized_instruction_stream
from harness.domain.psx import (
    is_psx_exe,
    payload_for,
    reviewed_range_digest,
    validate_psx_header,
)
from harness.domain.sdk_map import load_sdk_map, project_symbols, sdk_map_path
from harness.macros.facts import _GENERATED
from harness.macros.repeats import member_intervals, repeated_intervals

if TYPE_CHECKING:
    from harness.repository.reverse_index import ReverseIndexRepository

MINIMUM_USES = 4


def validate_minimum(value: object) -> int:
    if type(value) is not int or value < 1:
        raise ValueError("block min_instructions must be a positive integer")
    return value


def _corpus(connection: ReverseIndexRepository, root: Path, minimum: int):
    root = root.resolve()
    captured = connection.macro_layout
    manifests = captured.manifests if captured else load_target_manifests(root)
    sdk_map = load_sdk_map(
        sdk_map_path(root), read_file=captured.files.read if captured else None
    )
    source_hashes = {}
    current_target = None
    functions = []
    words: list[int] = []
    positions: list[tuple[int, int]] = []
    for raw in connection.block_reviewed_functions():
        identity, target, address, size, expected, source, status = raw
        if size < minimum * 4 or size % 4 or address % 4:
            continue
        if target != current_target:
            current_target = target
            manifest = manifests[target]
            binary = (root / manifest.binary).read_bytes()
            if is_psx_exe(binary):
                validate_psx_header(
                    binary, manifest.load_address, binary_name=manifest.binary
                )
            payload = payload_for(
                binary, manifest.load_address, binary_name=manifest.binary
            )
            layout = (
                captured.splats[target]
                if captured
                else parse_splat_layout(root / manifest.splat, manifest.load_address)
            )
            boundaries = {row.virtual_start: row for row in reversed(layout.boundaries)}
            sdk = frozenset(
                symbol.address
                for symbol in project_symbols(
                    sdk_map,
                    target=target,
                    space=manifest.psyq_space,
                    manifests=manifests,
                )
                if not symbol.is_raw
            )
        boundary = boundaries.get(address)
        if (
            address in sdk
            or boundary is None
            or not boundary.is_function
            or boundary.virtual_size != size
        ):
            continue
        if reviewed_range_digest(payload, address, address + size, binary=binary) != (
            expected,
            size,
        ):
            raise ValueError(f"stale reviewed assembly block input: {identity}")
        source_hash = None
        if source:
            if source not in source_hashes:
                path = (root / source).resolve()
                if not path.is_relative_to(root) or not path.is_file():
                    raise ValueError(f"stale assembly block source: {identity}")
                content = path.read_bytes()
                source_hashes[source] = (
                    path.relative_to(root).as_posix(),
                    None
                    if _GENERATED.search(content.decode("utf-8", errors="replace"))
                    else hashlib.sha256(content).hexdigest(),
                )
            source, source_hash = source_hashes[source]
            if source_hash is None:
                continue
        offset = payload.binary_offset + address - payload.load_address
        data = binary[offset : offset + size]
        stream = normalized_instruction_stream(data)
        if not any(stream.words):
            continue
        function_index = len(functions)
        functions.append(
            {
                "function": identity,
                "target": target,
                "address": address,
                "source_path": source,
                "source_sha256": source_hash,
                "lift_status": status,
                "reviewed_sha256": expected,
                "data": data,
                "stream": stream,
            }
        )
        words.extend(stream.words)
        positions.extend((function_index, index) for index in range(len(stream.words)))
        words.append(-function_index - 1)
        positions.append((-1, -1))
    return functions, words, positions


def _nonoverlapping(functions, positions, starts, size):
    ordered = sorted(
        {positions[start] for start in starts},
        key=lambda item: (
            functions[item[0]]["target"],
            functions[item[0]]["address"] + item[1] * 4,
            item[0],
        ),
    )
    ends: dict[str, int] = {}
    selected = []
    for function_index, offset in ordered:
        function = functions[function_index]
        address = function["address"] + offset * 4
        if address < ends.get(function["target"], -1):
            continue
        ends[function["target"]] = address + size * 4
        selected.append((function_index, offset))
    return selected


def block_opportunities_payload(
    connection: ReverseIndexRepository,
    root: Path,
    *,
    min_instructions: int,
    target: str | None = None,
    member: str | None = None,
) -> list[dict[str, Any]]:
    """Find repeated sub-function intervals; all output remains evidence-blocked."""
    minimum = validate_minimum(min_instructions)
    functions, words, positions = _corpus(connection, root, minimum)
    groups = []
    eligible_functions = {
        index
        for index, function in enumerate(functions)
        if (target is None or function["target"] == target)
        and (member is None or function["function"] == member)
    }
    if not eligible_functions:
        return []
    if member is None:
        intervals = repeated_intervals(words, minimum)
    else:
        selected_starts = {
            start
            for start, (index, offset) in enumerate(positions)
            if index in eligible_functions
            and offset + minimum <= len(functions[index]["stream"].words)
        }
        intervals = member_intervals(words, minimum, selected_starts)
    for size, parent_size, starts in intervals:
        if not any(positions[start][0] in eligible_functions for start in starts):
            continue
        selected = _nonoverlapping(functions, positions, starts, size)
        if len(selected) < MINIMUM_USES:
            low, high = max(minimum, parent_size + 1), size - 1
            best = None
            while low <= high:
                middle = (low + high) // 2
                eligible = _nonoverlapping(functions, positions, starts, middle)
                if len(eligible) >= MINIMUM_USES:
                    best = middle, eligible
                    low = middle + 1
                else:
                    high = middle - 1
            if best is None:
                continue
            size, selected = best
        if not any(i in eligible_functions for i, _ in selected):
            continue
        function_index, offset = selected[0]
        shape = functions[function_index]["stream"].words[offset : offset + size]
        if not any(shape):
            continue
        groups.append((size, selected, shape, len(starts)))
    groups.sort(key=lambda group: (-group[0], -len(group[1]), group[2]))
    retained = defaultdict(list)
    candidates = []
    for size, selected, shape, raw_count in groups:
        identity_set = tuple(index for index, _offset in selected)
        if any(
            all(
                parent_offset <= offset and offset + size <= parent_offset + parent_size
                for (_index, offset), (_parent_index, parent_offset) in zip(
                    selected, parent
                )
            )
            for parent_size, parent in retained[identity_set]
        ):
            continue
        retained[identity_set].append((size, selected))
        members = []
        for function_index, offset in selected:
            function = functions[function_index]
            start = function["address"] + offset * 4
            parameters = function["stream"].parameters
            first = bisect_left(parameters, (offset,))
            last = bisect_left(parameters, (offset + size,), lo=first)
            members.append(
                {
                    key: value
                    for key, value in function.items()
                    if key not in {"data", "stream", "address"}
                }
                | {
                    "start_address": f"0x{start:08X}",
                    "end_address": f"0x{start + size * 4:08X}",
                    "function_offset": offset * 4,
                    "instruction_count": size,
                    "block_sha256": hashlib.sha256(
                        function["data"][offset * 4 : (offset + size) * 4]
                    ).hexdigest(),
                    "parameters": [
                        {"instruction": index - offset, "field": field, "value": value}
                        for index, field, value in parameters[first:last]
                    ],
                }
            )
        pattern = hashlib.sha256(
            b"".join(word.to_bytes(4, "little") for word in shape)
        ).hexdigest()
        candidates.append(
            {
                "id": "assembly_block:" + pattern[:16],
                "kind": "assembly_block",
                "instruction_count": size,
                "pattern": pattern,
                "target_scope": "cross_target"
                if len({row["target"] for row in members}) > 1
                else members[0]["target"],
                "members": members,
                "evidence": {
                    "support": len(members),
                    "raw_occurrences": raw_count,
                    "minimum_uses": MINIMUM_USES,
                    "normalized_words": [f"0x{word:08X}" for word in shape],
                },
            }
        )
    candidates.sort(
        key=lambda row: (-row["instruction_count"], -len(row["members"]), row["id"])
    )
    return candidates
