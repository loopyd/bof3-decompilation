"""Rank structurally compatible original functions by parameter agreement."""

from __future__ import annotations

import hashlib
import re
from collections import defaultdict
from itertools import groupby
from pathlib import Path
from typing import Any

from harness.common.models import HarnessRecord, dataclass
from harness.domain.mips import normalized_instruction_stream
from harness.domain.psx import payload_for
from harness.familiars.indexed import outgoing_calls

SIMILARITY_PERCENT = 90
_GENERATED = re.compile(
    r"(?:generated\s+by|auto[- ]?generated|do\s+not\s+edit|@generated)", re.IGNORECASE
)


@dataclass(frozen=True, slots=True)
class FunctionShape(HarnessRecord):
    metrics: tuple[int | None, ...]
    words: tuple[int, ...]
    calls: tuple[tuple[int, str], ...]
    accesses: tuple[tuple[int, str, str], ...]


@dataclass(frozen=True, slots=True)
class Member(HarnessRecord):
    function: str
    target: str
    address: int
    digest: str
    source: str | None
    parameters: tuple[tuple[int, str, int], ...]
    calls: tuple[tuple[int, str, int | None], ...]
    accesses: tuple[tuple[int, str, str, int], ...]

    def local_jump(self, parameter: tuple[int, str, int], size: int) -> int | None:
        index, field, value = parameter
        if field != "address26":
            return None
        destination = ((self.address + index * 4 + 4) & 0xF0000000) | (value << 2)
        offset = destination - self.address
        return offset if 0 <= offset < size else None

    def describe(self) -> dict:
        return {
            "function": self.function,
            "target": self.target,
            "address": f"0x{self.address:08X}",
            "reviewed_sha256": self.digest,
            "source": self.source,
            "parameters": [
                {"instruction": i, "field": field, "value": value}
                for i, field, value in self.parameters
            ],
            "call_shape": [list(row) for row in self.calls],
            "data_reference_shape": [list(row) for row in self.accesses],
        }


class SimilarityFamily:
    """Score the entire family, never admitting a chain of weaker pairwise matches."""

    def __init__(self, shape: FunctionShape, first: Member) -> None:
        self.shape = shape
        self.members = [first]
        self.differences: set[int] = set()
        self.relocations: set[int] = set()

    @property
    def budget(self) -> int:
        return 4 * len(self.shape.words)

    def add(self, member: Member) -> bool:
        first = self.members[0]
        changed = self.differences.copy()
        relocations = self.relocations.copy()
        for left, right in zip(first.parameters, member.parameters, strict=True):
            if left[:2] != right[:2]:
                return False
            if left[1] == "address26":
                local = first.local_jump(left, self.budget)
                if local != member.local_jump(right, self.budget):
                    return False
                if local is not None:
                    if left[2] != right[2]:
                        relocations.add(left[0])
                    continue
            if left[2] != right[2]:
                changed.add(left[0])
        if 100 * len(changed) > (100 - SIMILARITY_PERCENT) * self.budget:
            return False
        self.differences = changed
        self.relocations = relocations
        self.members.append(member)
        return True

    def ordinal_stems(self) -> list[str]:
        stems = defaultdict(set)
        for member in self.members:
            if member.source:
                name = Path(member.source).stem
                stems[re.sub(r"[0-9]+$", "", name)].add(name)
        return sorted(stem for stem, names in stems.items() if stem and len(names) > 1)

    def proposal(self, target: str | None, *, include_identical=False) -> dict | None:
        if not include_identical and not self.differences and not self.relocations:
            return None
        members = [m.describe() for m in self.members]
        vectors = [m["parameters"] for m in members]
        deltas = [
            {
                "instruction": column[0]["instruction"],
                "field": column[0]["field"],
                "values": [v["value"] for v in column],
            }
            for column in zip(*vectors, strict=True)
            if column[0]["instruction"] in self.differences
            or column[0]["instruction"] in self.relocations
        ]
        count, blocks, edges, complexity, loops = self.shape.metrics
        key = "\0".join(m.function for m in self.members)
        targets = {m.target for m in self.members}
        first = members[0]
        return {
            "id": "near_duplicate:" + hashlib.sha256(key.encode()).hexdigest()[:16],
            "kind": "parameterized_near_duplicate",
            "target_scope": target
            or (first["target"] if len(targets) == 1 else "cross_target_report_only"),
            "members": members,
            "parameter_vectors": vectors,
            "immediate_deltas": deltas,
            "evidence": {
                "instruction_count": count,
                "similarity_percent": round(
                    100 * (self.budget - len(self.differences)) / self.budget, 4
                ),
                "threshold_percent": SIMILARITY_PERCENT,
                "local_jump_relocations": sorted(self.relocations),
                "ordinal_stems": self.ordinal_stems(),
                "cfg": {
                    "basic_blocks": blocks,
                    "edges": edges,
                    "cyclomatic_complexity": complexity,
                    "loops": loops,
                },
                "call_shape": first["call_shape"],
                "data_reference_shape": first["data_reference_shape"],
                "reviewed_boundaries": True,
                "analyzer_boundary_agreement": True,
                "normalization": "Exact opcode, register, funct, branch and access/call shape; each varying immediate or address except equivalent local jumps costs one of four points per instruction. Destinations require review.",
            },
        }


class SimilaritySearch:
    def __init__(self, connection, root: Path, target: str | None) -> None:
        self.repository = connection
        self.root = root
        self.target = target
        self.generated: dict[Path, bool] = {}
        self.groups: dict[FunctionShape, list[SimilarityFamily]] = defaultdict(list)

    def _target_members(self, target, rows, binary, load_address):
        content = binary.read_bytes()
        payload = payload_for(content, load_address, binary_name=binary.as_posix())
        addresses = {row[0]: row[2] for row in rows}
        ids = list(addresses)
        calls = defaultdict(list)
        for edge in outgoing_calls(self.repository, ids):
            calls[edge.caller].append(
                (
                    edge.callsite - addresses[edge.caller],
                    "resolved" if edge.callee else edge.provenance,
                    edge.destination_address,
                )
            )
        references = defaultdict(list)
        for ref in self.repository.similarity_references(ids):
            owner = ref["function_id"]
            references[owner].append(
                (
                    ref["source"] - addresses[owner],
                    ref["access_kind"],
                    ref["opcode"],
                    ref["address"],
                )
            )
        for selector, _, address, size, digest, *metrics, source in rows:
            if source:
                path = self.root / source
                if path not in self.generated:
                    self.generated[path] = path.is_file() and bool(
                        _GENERATED.search(
                            path.read_text(encoding="utf-8", errors="replace")
                        )
                    )
                if self.generated[path]:
                    continue
            start = payload.binary_offset + address - payload.load_address
            if (
                start < payload.binary_offset
                or start + size > len(content)
                or size != metrics[0] * 4
            ):
                raise ValueError(f"function bytes outside target payload: {selector}")
            data = content[start : start + size]
            if hashlib.sha256(data).hexdigest() != digest:
                raise ValueError(f"stale reviewed function bytes: {selector}")
            stream = normalized_instruction_stream(data)
            member = Member(
                selector,
                target,
                address,
                digest,
                source,
                stream.parameters,
                tuple(calls[selector]),
                tuple(references[selector]),
            )
            shape = FunctionShape(
                tuple(metrics),
                stream.words,
                tuple(row[:2] for row in member.calls),
                tuple(row[:3] for row in member.accesses),
            )
            yield shape, member

    def search(
        self, limit: int, member_id: str | None = None, *, intake=False
    ) -> list[dict[str, Any]]:
        if type(limit) is not int or limit < 0:
            raise ValueError("limit must be non-negative")
        targets = {
            name: (self.root / path, load)
            for name, path, load in self.repository.target_rows()
        }
        rows = self.repository.near_duplicate_functions(self.target, member_id)
        self.groups.clear()
        self.generated.clear()
        for target, batch in groupby(rows, key=lambda row: row[1]):
            for shape, member in self._target_members(
                target, list(batch), *targets[target]
            ):
                families = self.groups[shape]
                if not any(family.add(member) for family in families):
                    families.append(SimilarityFamily(shape, member))
        results = [
            row
            for families in self.groups.values()
            for family in families
            if not intake
            or (
                len(family.members) >= 2
                and any(m.function == member_id for m in family.members)
            )
            if (row := family.proposal(self.target, include_identical=intake))
            is not None
        ]
        results.sort(
            key=lambda row: (
                -row["evidence"]["instruction_count"],
                -len(row["members"]),
                row["id"],
            )
        )
        return results if limit == 0 else results[:limit]


def near_duplicates_payload(
    connection, root: Path, *, target: str | None, limit: int, member: str | None = None
) -> list[dict[str, Any]]:
    return SimilaritySearch(connection, root, target).search(limit, member)
