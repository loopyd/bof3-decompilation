"""Bind a native comparison to immutable original instruction coordinates."""

from __future__ import annotations

from hashlib import sha256
from pathlib import Path
from typing import Self

from harness.common.files import read_file
from harness.domain.ids import parse_function_id
from harness.domain.registry import resolve_function
from harness.match._asm_resolve import extract_original_bytes
from harness.match.output import _align_rows
from harness.match.compiler_probes import compiler_observations

from .models import Baseline, Count, Digest, Text, Value


class Instruction(Value):
    boundary: Count
    extra: Count | None
    original: Text | None
    current: Text | None

    @property
    def target(self) -> int:
        return self.boundary if self.extra is None else -self.boundary - 1


class Observation(Value):
    line: Count
    rtl: Text | None
    cse: Text | None


class Evidence(Value):
    baseline: Baseline
    instructions: tuple[Instruction, ...]
    compiler_digest: Digest
    profile: Digest
    observations: tuple[Observation, ...]
    gaps: tuple[Text, ...]

    @classmethod
    def from_packet(cls, root: Path, packet: dict) -> Self:
        gate, diff = packet["gate"], packet["diff"]
        pins, image = gate["input_generation"], diff["original_bytes"]
        ref = parse_function_id(gate["selector"])
        fn = resolve_function(root, ref)
        size = diff["original_size"]
        counts = diff["instruction_count"]
        baseline = Baseline(
            selector=gate["selector"],
            source=diff["source"],
            source_sha256=pins["source"],
            compiler=pins["compiler"],
            target_inputs=pins["target_inputs"],
            start=ref.address,
            end=ref.address + size,
            original_sha256=image["sha256"],
            matching=counts["matching"],
            current=counts["current"],
        )
        if (
            diff["selector"] != baseline.selector
            or gate["bytes"] != "DIFFER"
            or gate["exit_code"] != 1
            or diff["byte_match"] is not False
            or fn.source != root / baseline.source
            or diff["compiler"]["source_sha256"] != pins["source"]
            or sha256(read_file(root, baseline.source, max_bytes=4 << 20)).hexdigest()
            != pins["source"]
        ):
            raise ValueError("stale or foreign partial")
        if (
            any(
                gate["evidence"][key] != diff[key]
                for key in (
                    "original_size",
                    "current_size",
                    "instruction_count",
                    "first_mismatch",
                )
            )
            or counts["original"] != baseline.original
            or diff["current_size"] != baseline.current * 4
        ):
            raise ValueError("comparison differs from native gate")
        original = bytes.fromhex("".join(image["hex"]))
        if (
            int(image["address"], 16) != ref.address
            or len(original) != size
            or image["size"] != size
            or sha256(original).hexdigest() != baseline.original_sha256
            or original
            != extract_original_bytes(
                root / fn.manifest.binary,
                address=ref.address,
                size=size,
                load_address=fn.manifest.load_address,
            )
        ):
            raise ValueError("original bytes do not match the selected image")
        window = diff.get("instruction_window", diff["window"])
        rows = window["rows"]
        left = [r["original"] for r in rows if r["original"] is not None]
        right = [r["current"] for r in rows if r["current"] is not None]
        if (
            window["next_offset"] is not None
            or window["total"] != len(rows)
            or len(left) != baseline.original
            or len(right) != baseline.current
        ):
            raise ValueError("incomplete instruction range")
        instructions = []
        boundary = extra = 0
        for row, aligned in zip(rows, _align_rows(left, right), strict=True):
            if (row["index"], row["original"], row["current"], row["differs"]) != (
                aligned.index,
                aligned.original,
                aligned.current,
                aligned.differs,
            ):
                raise ValueError("inconsistent instruction alignment")
            inserted = aligned.original is None
            instructions.append(
                Instruction(
                    boundary=boundary,
                    extra=extra if inserted else None,
                    original=aligned.original,
                    current=aligned.current,
                )
            )
            if inserted:
                extra += 1
            else:
                boundary += 1
                extra = 0
        if sum(i.original == i.current for i in instructions) != baseline.matching:
            raise ValueError("inconsistent instruction counts")
        observations = []
        gaps = []
        for stage in ("rtl", "cse"):
            info = diff["compiler"]["passes"].get(stage, {})
            if not info.get("available"):
                gaps.append(f"{stage} unavailable")
            elif info.get("next_offset") is not None:
                gaps.append(f"{stage} truncated at {info['next_offset']}")
        for line, pair in compiler_observations(diff)["trace"].items():
            rtl, cse = (pair.get(stage, pair.get("both")) for stage in ("rtl", "cse"))
            if not rtl or not cse:
                gaps.append(
                    f"L{line}: missing {'rtl' if not rtl else 'cse'} observation"
                )
            if any(len(value or "") >= 84 for value in (rtl, cse)):
                gaps.append(f"L{line}: operation summary at display limit")
            observations.append(Observation(line=int(line), rtl=rtl, cse=cse))
        return cls(
            observations=tuple(observations),
            gaps=tuple(gaps),
            baseline=baseline,
            instructions=tuple(instructions),
            compiler_digest=diff["compiler"]["compiler_sha256"],
            profile=diff["compiler"]["profile_sha256"],
        )
