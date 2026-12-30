"""Propose bounded independent pairs from complementary native instruction effects."""

from __future__ import annotations

from itertools import combinations, islice

from .models import Digest, Plan, Proposal, Text, Value
from .outcomes import BatchOutcomes


class Exclusion(Value):
    parents: tuple[Digest, Digest]
    reason: Text


class PairSelection(Value):
    proposals: tuple[Proposal, ...]
    excluded: tuple[Exclusion, ...]
    truncated: bool


def conflict(left: Proposal, right: Proposal) -> str | None:
    if any(
        x.start <= y.end and y.start <= x.end for x in left.edits for y in right.edits
    ):
        return "overlapping source ranges"
    if "*" in (*left.reads, *right.reads, *left.writes, *right.writes):
        return "uncertain aliasing or control effects"
    if set(left.writes).intersection(right.reads + right.writes) or set(
        right.writes
    ).intersection(left.reads):
        return "conflicting value dependencies"
    return None


def select_pairs(plan: Plan, batch: BatchOutcomes) -> PairSelection:
    measurements = batch.completed(plan)
    parents = sorted(
        (
            (c, m)
            for c, m in zip(plan.candidates, measurements, strict=True)
            if m.fixed and not m.byte_match and not c.proposal.parents
        ),
        key=lambda pair: (-len(pair[1].fixed), len(pair[1].lost), pair[0].identity),
    )
    ranked = []
    excluded = []
    limit = plan.budget.pairs
    for (a, x), (b, y) in islice(combinations(parents, 2), limit):
        ids = (a.identity, b.identity)
        left, right = a.proposal, b.proposal
        reason = conflict(left, right)
        first, second = set(x.fixed), set(y.fixed)
        if not reason and (not first - second or not second - first):
            reason = "no complementary fixes"
        if reason:
            excluded.append(Exclusion(parents=ids, reason=reason))
            continue
        risk = (set(x.lost) | set(y.lost)) - (first | second)
        edits = tuple(sorted(left.edits + right.edits, key=lambda e: e.start))
        prediction = left.hypothesis.model_copy(
            update={
                "target": min(first - second),
                "reason": f"Test whether {left.family} and {right.family} preserve complementary fixes in combination",
            }
        )
        pair = Proposal(
            origin="pair",
            family=f"{left.family}+{right.family}",
            parents=ids,
            edits=edits,
            hypothesis=prediction,
            reads=tuple(sorted(set(left.reads + right.reads))),
            writes=tuple(sorted(set(left.writes + right.writes))),
        )
        ranked.append((len(risk) - len(first | second), ids, pair))
    return PairSelection(
        proposals=tuple(item[2] for item in sorted(ranked)),
        excluded=tuple(excluded),
        truncated=len(parents) * (len(parents) - 1) // 2 > limit,
    )
