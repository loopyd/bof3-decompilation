"""Explain candidate priority using only a frozen evidence cohort."""

from __future__ import annotations

from typing import Literal

from .eligibility import Eligible
from .models import Candidate, Count, FamilySummary, Value


class RankingPolicy(Value):
    version: Literal[1] = 1
    evidence: Count = 15
    success: Count = 40
    novelty: Count = 20
    work: Count = 1
    risk: Count = 3

    def rank(
        self,
        item: Eligible,
        summary: FamilySummary | None,
        matched_lines: frozenset[int],
    ) -> Candidate:
        proposal = item.proposals[0]
        if summary and summary.family != proposal.family:
            raise ValueError("foreign family summary")
        samples = summary.samples if summary else 0
        improvements = summary.improved if summary else 0
        distinct = summary.distinct if summary else 0
        lines = {i for edit in proposal.edits for i in range(edit.start, edit.end + 1)}
        cost = len(lines) + sum(len(e.replacement.splitlines()) for e in proposal.edits)
        risk = (
            len(lines & matched_lines)
            + len(proposal.writes)
            + int("*" in proposal.reads)
        )
        components = (
            (
                "evidence",
                self.evidence * (1 + int(proposal.hypothesis.stage != "emitted")),
            ),
            ("success", self.success * (improvements + 1) // (samples + 2)),
            ("novelty", self.novelty * (distinct + 1) // (samples + 1)),
            ("work", -self.work * cost),
            ("risk", -self.risk * risk),
        )
        return Candidate(
            identity=item.identity,
            proposal=proposal,
            alternatives=item.proposals[1:],
            components=components,
            samples=samples,
            reason=f"{proposal.family}: {improvements} gains and {distinct} distinct results in {samples} samples; {cost} lines of work, {risk} risk units",
        )
