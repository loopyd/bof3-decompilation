"""Advance a pinned attempt at deterministic batch boundaries."""

from __future__ import annotations

from collections.abc import Iterable, Mapping
from time import time

from .composition import select_pairs
from .eligibility import Eligibility, Screening
from .models import (
    Baseline,
    Budget,
    Candidate,
    Digest,
    FamilySummary,
    Measurement,
    Plan,
    Proposal,
    Text,
    Value,
)
from .outcomes import BatchOutcomes
from .planning import Planner


class Observation(Value):
    candidate: Candidate
    outcome: Measurement


class Renewal(Value):
    packet: Text
    remaining: int
    best: Observation | None
    plan: Plan | None
    reason: Text


class Attempt(Value):
    packet: Text
    baseline: Baseline
    history: Digest
    policy: Digest
    seed: int
    budget: Budget
    deadline: float
    batches: tuple[Digest, ...] = ()
    observations: tuple[Observation, ...] = ()
    pairs: tuple[Proposal, ...] = ()

    @property
    def remaining(self) -> int:
        return self.budget.batches - len(self.batches)

    @property
    def best(self) -> Observation | None:
        return max(
            (
                o
                for o in self.observations
                if o.outcome.current == self.baseline.original
                and o.outcome.matching > self.baseline.matching
            ),
            key=lambda o: (o.outcome.byte_match, o.outcome.matching),
            default=None,
        )

    def advance(self, plan: Plan, result: BatchOutcomes) -> Attempt:
        if (
            self.remaining <= 0
            or plan.plan_id() in self.batches
            or plan.baseline != self.baseline
            or plan.history != self.history
            or plan.budget != self.budget
            or plan.seed != self.seed
            or plan.policy != self.policy
        ):
            raise ValueError("foreign, repeated or exhausted plan")
        scores = result.completed(plan)
        measured = tuple(
            Observation(candidate=c, outcome=m)
            for c, m in zip(plan.candidates, scores, strict=True)
        )
        known = {o.candidate.identity for o in self.observations}
        if any(o.candidate.identity in known for o in measured):
            raise ValueError("duplicate measurement")
        return self.model_copy(
            update={
                "observations": self.observations + measured,
                "batches": self.batches + (plan.plan_id(),),
                "history": result.digest(),
                "pairs": self.pairs + select_pairs(plan, result).proposals,
            }
        )

    def renew(
        self,
        planner: Planner,
        eligibility: Eligibility,
        proposals: Iterable[Proposal],
        prior: Mapping[str, FamilySummary],
        matched_lines: frozenset[int],
    ) -> Renewal:
        def result(reason, plan=None):
            return Renewal(
                packet=self.packet,
                remaining=self.remaining,
                best=self.best,
                plan=plan,
                reason=reason,
            )

        if any(o.outcome.byte_match for o in self.observations):
            return result("exact candidate requires review")
        if self.remaining <= 0:
            return result("sweep limit reached")
        if time() >= self.deadline:
            return result("probe deadline expired")
        if eligibility.forms.evidence.baseline != self.baseline:
            raise ValueError("renewal baseline drift")
        screened = eligibility.screen((*self.pairs, *proposals))
        plan = self.rank(planner, screened, prior, matched_lines)
        if not plan.candidates:
            reasons = sorted({x.reason for x in screened.rejected})
            return result(
                "no safe unmeasured work: "
                + (
                    "; ".join(reasons)
                    or "no remaining eligible dependency in supplied pool"
                )
            )
        return result("continue in current packet", plan)

    def rank(
        self,
        planner: Planner,
        screening: Screening,
        prior: Mapping[str, FamilySummary],
        matched_lines: frozenset[int],
    ) -> Plan:
        if planner.policy.digest() != self.policy or planner.seed != self.seed:
            raise ValueError("ranking policy drift")
        known = {o.candidate.identity for o in self.observations}
        pool = tuple(item for item in screening.eligible if item.identity not in known)
        summaries = dict(prior)
        for item in pool:
            family = item.proposals[0].family
            observations = [
                o.outcome
                for o in self.observations
                if o.candidate.proposal.family == family
            ]
            if not observations:
                continue
            old = prior.get(item.identity)
            summaries[item.identity] = FamilySummary(
                family=family,
                donors=tuple(
                    sorted({self.baseline.selector, *(old.donors if old else ())})
                ),
                samples=len(observations) + (old.samples if old else 0),
                improved=sum(
                    m.matching > self.baseline.matching
                    and m.current == self.baseline.original
                    for m in observations
                )
                + (old.improved if old else 0),
                distinct=len({m.assembly for m in observations})
                + (old.distinct if old else 0),
            )
        return planner.select(
            self.baseline,
            self.history,
            screening.model_copy(update={"eligible": pool}),
            self.budget,
            summaries,
            matched_lines,
        )
