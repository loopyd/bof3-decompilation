"""Choose reproducible batches independently of enumeration and worker order."""

from __future__ import annotations

from collections.abc import Mapping
from hashlib import sha256

from .eligibility import Screening
from .models import Baseline, Budget, Candidate, Digest, FamilySummary, Plan
from .ranking import RankingPolicy


class Planner:
    def __init__(self, policy: RankingPolicy, seed: int):
        self.policy = policy
        self.seed = seed

    def _priority(self, candidate: Candidate):
        tie = sha256(f"{self.seed}:{candidate.identity}".encode()).hexdigest()
        return -sum(score for _, score in candidate.components), tie, candidate.identity

    def select(
        self,
        baseline: Baseline,
        history: Digest,
        screening: Screening,
        budget: Budget,
        summaries: Mapping[str, FamilySummary],
        matched_lines: frozenset[int],
    ) -> Plan:
        ranked = sorted(
            (
                self.policy.rank(item, summaries.get(item.identity), matched_lines)
                for item in screening.eligible
            ),
            key=self._priority,
        )
        selected = {}

        def reserve(pool, limit, reason):
            families = set()
            for candidate in pool:
                if len(selected) >= budget.candidates or not limit:
                    break
                if candidate.identity in selected:
                    continue
                if reason == "exploration" and candidate.proposal.family in families:
                    continue
                if (
                    candidate.proposal.origin == "pair"
                    and sum(c.proposal.origin == "pair" for c in selected.values())
                    >= budget.pairs
                ):
                    continue
                families.add(candidate.proposal.family)
                selected[candidate.identity] = candidate.model_copy(
                    update={"reason": f"{reason}: {candidate.reason}"}
                )
                limit -= 1

        reserve(
            (
                c
                for c in ranked
                if any(p.origin == "lifter" for p in (c.proposal, *c.alternatives))
            ),
            budget.proposed,
            "lifter",
        )
        reserve((c for c in ranked if not c.samples), budget.exploration, "exploration")
        reserve(ranked, budget.candidates, "rank")
        return Plan(
            baseline=baseline,
            history=history,
            policy=self.policy.digest(),
            seed=self.seed,
            budget=budget,
            candidates=tuple(selected.values()),
            pool=tuple(sorted(item.digest() for item in screening.eligible)),
        )
