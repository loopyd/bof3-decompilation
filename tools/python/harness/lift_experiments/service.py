"""Share pinned planning, bounded inspection and private measurement across lift actions."""

from __future__ import annotations

from hashlib import sha256
import json
from pathlib import Path
from threading import Event
from time import time

from pydantic import Field

from harness.common.files import atomic_write, read_file
from harness.common.io import unique_object
from harness.common.lease import acquire_lease
from harness.match.sweep_receipts import scratch_file, token_fingerprint
from harness.repository.experiments import (
    CacheKey,
    ExperimentRepository,
    Snapshot,
    Receipt,
    Sample,
)

from .classification import classify, Classification, structure
from .eligibility import Eligibility
from .execution import NativeBatch
from .evidence import Evidence
from .models import Budget, Count, Digest, Plan, Proposal, Value
from .outcomes import BatchOutcomes
from .planning import Planner
from .ranking import RankingPolicy
from .renewal import Attempt
from .review import ReviewRequest, ReviewedBody, RunId
from .receipts import record_batch
from .transformations import Transformations


class Options(Value):
    request_review: Digest | None = None
    review_run: RunId | None = None
    seed: int = 41
    budget: Budget = Budget(
        batches=50, candidates=8, workers=1, pairs=4, exploration=1, proposed=1
    )
    proposals: tuple[Proposal, ...] = Field(default=(), max_length=64)
    offset: Count = 0
    limit: int = Field(default=4, ge=1, le=16)
    plan: Digest | None = None
    candidates: tuple[Digest, ...] = ()


class Session(Value):
    snapshot: Snapshot
    attempt: Attempt
    proposals: tuple[Proposal, ...]
    packet_digest: Digest
    blocked: bool = False
    pending: ReviewRequest | None = None
    reviews: tuple[ReviewedBody, ...] = ()

    def reviewer(self, root: Path):
        accepted = {}
        for saved in self.reviews:
            if (
                saved.request.packet != self.attempt.packet
                or saved.request.packet_digest != self.packet_digest
                or ReviewedBody.load(root, saved.request, saved.run) != saved
            ):
                raise ValueError("review provenance changed")
            accepted[saved.request.candidate] = saved

        def lookup(baseline, content):
            item = accepted.get(sha256(content).hexdigest())
            if item and item.decision.workflow == "blocked":
                raise ValueError("independent reviewer rejected body")
            return item.approval(baseline, content) if item else None

        return lookup


def experiment(
    root: Path, path: Path, fields: dict, deadline: int, *, execute=False, selector=None
):
    if not deadline or deadline <= time():
        raise ValueError("expired experiment deadline")
    options = Options.model_validate_json(json.dumps(fields))
    if (
        path.name != "packet.json"
        or path.parent.parent != Path("out")
        or not path.parent.name.startswith("lane-")
    ):
        raise ValueError("expected a private lane packet")
    raw = scratch_file(path)
    packet = json.loads(raw, object_pairs_hook=unique_object)
    if packet.get("experiment_deadline") != deadline:
        raise ValueError("deadline differs from the assigned experiment")
    evidence = Evidence.from_packet(root, packet)
    baseline = evidence.baseline
    if selector and selector != baseline.selector:
        raise ValueError("foreign selector")
    forms = Transformations(
        read_file(root, baseline.source, max_bytes=4 << 20).decode(), evidence
    )
    policy = RankingPolicy()
    state = path.with_name("experiment.json")
    with (
        acquire_lease(root, str(path.with_name("experiment.lock"))),
        ExperimentRepository(root) as db,
    ):
        previous = scratch_file(state) if state.exists() else None
        if previous:
            session = Session.model_validate_json(previous)
            if (
                session.blocked
                or session.packet_digest != sha256(raw).hexdigest()
                or session.attempt.baseline != baseline
                or session.attempt.deadline != deadline
            ):
                raise ValueError("stale or blocked experiment")
            if ("budget" in fields and options.budget != session.attempt.budget) or (
                "seed" in fields and options.seed != session.attempt.seed
            ):
                raise ValueError("planning inputs changed")
        else:
            if execute:
                raise ValueError("missing experiment plan")
            if "budget" not in fields:
                options = options.model_copy(
                    update={
                        "budget": options.budget.model_copy(
                            update={"batches": packet["sweep_limit"]}
                        )
                    }
                )
            if options.budget.batches > packet["sweep_limit"]:
                raise ValueError("budget exceeds assigned sweep limit")
            snapshot = db.freeze()
            attempt = Attempt(
                packet=str(path),
                baseline=baseline,
                history=snapshot.digest(),
                policy=policy.digest(),
                seed=options.seed,
                budget=options.budget,
                deadline=float(deadline),
            )
            session = Session(
                snapshot=snapshot,
                attempt=attempt,
                proposals=(),
                packet_digest=sha256(raw).hexdigest(),
            )
        if session.attempt.packet != str(path) or len(
            list(path.parent.glob("*.response.json"))
        ) != len(session.attempt.batches):
            raise ValueError("inconsistent packet history; reconcile before probing")
        if options.review_run or options.request_review:
            if (
                execute
                or options.proposals
                or (options.review_run and options.request_review)
            ):
                raise ValueError("review must be a separate planning step")
            if session.attempt.remaining <= 0 or any(
                o.outcome.byte_match for o in session.attempt.observations
            ):
                raise ValueError("closed attempt")
        if options.review_run:
            if not session.pending:
                raise ValueError("no pending body review")
            reviewed = ReviewedBody.load(root, session.pending, options.review_run)
            session = session.model_copy(
                update={"reviews": session.reviews + (reviewed,), "pending": None}
            )
        elif session.pending:
            raise ValueError("resolve pending body review before continuing")
        db.verify_snapshot(session.snapshot)
        attempt = session.attempt
        planner = Planner(policy, attempt.seed)
        analysis = db.cached(
            CacheKey.classification(evidence),
            Classification,
            lambda: classify(evidence),
        )
        if options.proposals:
            if execute:
                raise ValueError("replan before dispatching additional proposals")
            if any(p.origin != "lifter" for p in options.proposals):
                raise ValueError("external proposals require lifter origin")
            session = session.model_copy(
                update={
                    "proposals": tuple(
                        sorted(
                            set(session.proposals + options.proposals),
                            key=lambda p: p.digest(),
                        )
                    )
                }
            )
        generated = forms.generate(
            packet["diff"],
            packet["experiment_hints"],
            analysis,
            attempt.budget.candidates * 4,
        )
        eligibility = Eligibility(
            forms,
            review=session.reviewer(root),
            prior=lambda content: bool(
                sha256(content).hexdigest() in packet.get("prior_sources", {})
                or "tokens:" + str(token_fingerprint(content.decode()))
                in packet.get("prior_sources", {})
                or db.duplicates(baseline, content, session.snapshot)
            ),
        )
        screened = eligibility.screen((*generated, *attempt.pairs, *session.proposals))
        if options.request_review:
            proposal = next(
                (p for p in screened.pending if p.digest() == options.request_review),
                None,
            )
            if not proposal:
                raise ValueError("proposal not eligible for independent review")
            content = forms.render(proposal.edits).encode()
            request = ReviewRequest(
                packet=str(path),
                packet_digest=session.packet_digest,
                selector=baseline.selector,
                baseline=baseline.digest(),
                source_sha256=baseline.source_sha256,
                candidate=sha256(content).hexdigest(),
                proposal=proposal.digest(),
                local_widths=forms.local_widths(content.decode()),
            )
            request.stage(root, content)
            session = session.model_copy(update={"pending": request})
            atomic_write(
                root,
                str(state),
                session.model_dump_json().encode(),
                expected=previous,
                exclusive=previous is None,
            )
            return dict(
                route="review-body",
                selector=baseline.selector,
                packet=str(path),
                request=request.digest(),
                candidate=str(request.path),
                candidate_sha256=request.candidate,
                local_widths=request.local_widths,
                source_sha256=request.source_sha256,
                packet_digest=request.packet_digest,
                probe_deadline=deadline,
                remaining=attempt.remaining,
            )
        summaries = {}
        for item in screened.eligible:
            proposal = item.proposals[0]
            shape = structure(
                evidence, proposal.hypothesis.cause, proposal.hypothesis.target
            )
            for summary in db.summaries(shape, session.snapshot):
                if summary.family == proposal.family:
                    summaries[item.identity] = summary
        key = CacheKey.plan(
            evidence,
            session.snapshot,
            policy.digest(),
            attempt.budget,
            attempt.seed,
            (attempt.history, *(item.digest() for item in screened.eligible)),
        )
        matched = frozenset(
            o.line for o in evidence.observations if o.rtl and o.rtl == o.cse
        )
        plan = db.cached(
            key, Plan, lambda: attempt.rank(planner, screened, summaries, matched)
        )
        if options.plan and options.plan != plan.plan_id():
            raise ValueError("stale plan identity")
        start = options.offset
        end = start + options.limit
        reply = dict(
            selector=baseline.selector,
            packet=str(path),
            source_lines=len(forms.lines),
            baseline=baseline.model_dump(),
            history=attempt.history,
            policy=policy.digest(),
            seed=attempt.seed,
            budget=attempt.budget.model_dump(),
            remaining=attempt.remaining,
            plan=plan.plan_id(),
            total=len(plan.candidates),
            candidates=[c.model_dump(mode="json") for c in plan.candidates[start:end]],
            rejected=[r.model_dump() for r in screened.rejected[start:end]],
            rejected_total=len(screened.rejected),
            reviewable=[
                dict(
                    proposal=p.digest(),
                    family=p.family,
                    edits=[e.model_dump() for e in p.edits],
                    hypothesis=p.hypothesis.model_dump(),
                )
                for p in screened.pending[start:end]
            ],
            reviewable_total=len(screened.pending),
            reviewed=[
                {
                    "run": review.run,
                    "candidate": review.request.candidate,
                    "decision": review.decision.workflow,
                }
                for review in session.reviews
            ],
            findings=[f.model_dump(mode="json") for f in analysis.findings[start:end]],
            observations=[o.model_dump() for o in analysis.observations[start:end]],
            gaps=analysis.gaps[start:end],
            next_offset=end
            if end
            < max(
                len(plan.candidates),
                len(screened.rejected),
                len(screened.pending),
                len(analysis.findings),
                len(analysis.observations),
                len(analysis.gaps),
            )
            else None,
        )
        if options.review_run:
            reply["candidates"] = [
                dict(identity=c.identity, family=c.proposal.family)
                for c in plan.candidates
            ]
            reply["reviewed"] = reply["reviewed"][-1:]
            for field in ("findings", "observations", "gaps", "rejected", "reviewable"):
                reply.pop(field)
            reply["next_offset"] = 0
        if execute:
            if (
                not options.plan
                or not options.candidates
                or len(set(options.candidates)) != len(options.candidates)
                or not attempt.remaining
                or any(o.outcome.byte_match for o in attempt.observations)
            ):
                raise ValueError("missing selection or closed attempt")
            selected = tuple(
                c for c in plan.candidates if c.identity in options.candidates
            )
            if len(selected) != len(options.candidates):
                raise ValueError("unknown candidate")
            chosen = plan.model_copy(update={"candidates": selected})
            batch = NativeBatch(root, baseline).execute(
                chosen, eligibility, deadline, Event()
            )
            results = BatchOutcomes.reconcile(root, chosen, batch, packet["diff"])
            reply.update(
                batch=results.model_dump(mode="json"),
                totals=results.totals(),
                complete=batch.complete
                and all(m.status == "scored" for m in results.outcomes),
            )
            if reply["complete"]:
                reply["sweep_batch"] = record_batch(
                    root, path, chosen, batch, results, packet["diff"], eligibility
                )
                attempt = attempt.advance(chosen, results)
                samples = []
                for c, m in zip(selected, results.completed(chosen), strict=True):
                    content = forms.render(c.proposal.edits)
                    shape = structure(
                        evidence,
                        c.proposal.hypothesis.cause,
                        c.proposal.hypothesis.target,
                    )
                    samples.append(
                        Sample(
                            source=sha256(content.encode()).hexdigest(),
                            tokens=token_fingerprint(content),
                            family=c.proposal.family,
                            structure=shape.digest(),
                            outcome=m,
                        )
                    )
                db.record(
                    Receipt(
                        batch=results.digest(),
                        baseline=baseline,
                        submitted=len(selected),
                        samples=tuple(samples),
                    )
                )
                session = session.model_copy(update={"attempt": attempt})
                reply["remaining"] = attempt.remaining
                if (
                    attempt.best
                    and not attempt.best.outcome.byte_match
                    and packet.get("retain_improvement")
                ):
                    best = attempt.best
                    names = list(path.parent.glob(f"*-{best.candidate.identity}.c"))
                    if len(names) != 1:
                        raise ValueError("missing or ambiguous retained candidate")
                    reply["best_candidate"] = dict(
                        variant=names[0].name,
                        matching=best.outcome.matching,
                        score=best.outcome.score,
                    )
                    reply["sweep_batch"]["improved_candidates"] = [names[0].name]
                else:
                    reply["sweep_batch"]["improved_candidates"] = []
                reply["sweeps_remaining"] = attempt.remaining
                reply["next_action"] = (
                    "review_exact"
                    if reply["sweep_batch"]["exact_candidates"]
                    else "require_new_evidence"
                    if attempt.remaining
                    else "final_gate"
                )
            else:
                session = session.model_copy(update={"blocked": True})
        encoded = session.model_dump_json().encode()
        if previous != encoded:
            atomic_write(
                root, str(state), encoded, expected=previous, exclusive=previous is None
            )
        return reply
