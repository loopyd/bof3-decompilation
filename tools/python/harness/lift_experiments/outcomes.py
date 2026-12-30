"""Reconcile native diagnostics with plan predictions and the pinned baseline."""

from __future__ import annotations

from hashlib import sha256
import json
from pathlib import Path

from harness.common.files import read_file
from harness.common.io import unique_object
from harness.match.compiler_probes import prediction_result
from harness.match.sweep_receipts import instruction_attribution, validate_measurement

from .execution import BatchResult, NativeResult
from .models import Digest, Measurement, Outcome, Plan, Unscored, Value


class BatchOutcomes(Value):
    plan: Digest
    outcomes: tuple[Outcome, ...]
    blocker: str | None = None
    cleanup_uncertain: bool = False

    def totals(self) -> dict[str, int]:
        return {
            key: sum(item.status == key for item in self.outcomes)
            for key in ("scored", "failed", "cancelled", "rejected", "unrun")
        }

    def completed(self, plan: Plan) -> tuple[Measurement, ...]:
        if (
            self.plan != plan.plan_id()
            or self.blocker
            or self.cleanup_uncertain
            or not self.outcomes
            or tuple(m.identity for m in self.outcomes)
            != tuple(c.identity for c in plan.candidates)
            or not all(
                isinstance(m, Measurement) and m.original == plan.baseline.original
                for m in self.outcomes
            )
        ):
            raise ValueError("incomplete or foreign batch; no ranking or promotion")
        return tuple(m for m in self.outcomes if isinstance(m, Measurement))

    @classmethod
    def reconcile(cls, root: Path, plan: Plan, batch: BatchResult, diff: dict):
        by_id = {j.identity: j for j in batch.results}
        if (
            len(by_id) != len(batch.results)
            or set(by_id) != {c.identity for c in plan.candidates}
            or diff["selector"] != plan.baseline.selector
            or diff["original_bytes"]["sha256"] != plan.baseline.original_sha256
        ):
            raise ValueError("batch or baseline identity mismatch")
        results = []
        for candidate in plan.candidates:
            result = by_id[candidate.identity]
            if isinstance(result, Unscored):
                results.append(result)
                continue
            try:
                results.append(
                    read_measurement(
                        root, result, candidate.proposal.hypothesis.target, diff
                    )
                )
            except (OSError, ValueError, KeyError, TypeError) as exc:
                results.append(
                    Unscored(
                        identity=candidate.identity,
                        status="failed",
                        reason=f"invalid evidence: {exc}",
                    )
                )
        return cls(
            plan=plan.plan_id(),
            outcomes=tuple(results),
            blocker=batch.blocker,
            cleanup_uncertain=batch.cleanup_uncertain,
        )


def attribute(identity: Digest, target: int, item: dict, diff: dict) -> Measurement:
    validate_measurement(item, diff)
    counts = item["instruction_count"]
    if any(
        item[f"{side}_size"] != 4 * counts[side] for side in ("original", "current")
    ):
        raise ValueError("instruction and byte ranges differ")
    changes = instruction_attribution(item, diff)
    return Measurement(
        identity=identity,
        status="scored",
        assembly=sha256(item["patch"].encode()).hexdigest(),
        original=counts["original"],
        current=counts["current"],
        matching=counts["matching"],
        byte_match=item["byte_match"],
        fixed=tuple(changes["fixed"]) if changes else None,
        lost=tuple(changes["introduced"]) if changes else None,
        prediction=prediction_result({"fix": target}, changes),
    )


def native_diagnostics(root: Path, result: NativeResult, diff: dict) -> dict:
    directory = root / result.directory
    path = root / result.report
    if (
        directory.parent != root / "out"
        or not directory.name.startswith("lane-")
        or not path.is_relative_to(directory)
        or path.name != "summary.json"
    ):
        raise ValueError("foreign measurement path")
    data = read_file(root, result.report, max_bytes=4 << 20)
    if sha256(data).hexdigest() != result.report_sha256:
        raise ValueError("measurement changed")
    item = json.loads(data, object_pairs_hook=unique_object)
    if (
        item["original_sha256"] != diff["original_bytes"]["sha256"]
        or item["source"] != str(root / diff["source"])
        or int(item["address"], 16) != int(diff["selector"].split("@")[1], 16)
    ):
        raise ValueError("foreign native measurement")
    patch = path.with_name("diff.patch")
    if Path(item["outputs"]["diff"]) != patch:
        raise ValueError("foreign patch path")
    item.update(
        selector=diff["selector"],
        variant=result.identity,
        patch=read_file(
            root, patch.relative_to(root).as_posix(), max_bytes=4 << 20
        ).decode(),
    )
    return {
        key: item[key]
        for key in (
            "selector",
            "variant",
            "byte_match",
            "original_size",
            "current_size",
            "instruction_count",
            "first_mismatch",
            "patch",
        )
    }


def read_measurement(
    root: Path, result: NativeResult, target: int, diff: dict
) -> Measurement:
    return attribute(
        result.identity, target, native_diagnostics(root, result, diff), diff
    )
