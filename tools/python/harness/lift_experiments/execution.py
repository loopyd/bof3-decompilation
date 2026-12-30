"""Admit private native work only after verifying the live baseline."""

from __future__ import annotations

from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait
from contextlib import closing
from contextvars import copy_context
from hashlib import sha256
import json
from math import isfinite
from pathlib import Path
from threading import Event
from time import monotonic_ns, time

from harness.analysis.coordination import stable_sources
from harness.build.candidate import CandidateInput
from harness.common.files import read_file
from harness.common.process import ProcessCleanupError, process_admission
from harness.common.resources import compile_jobs, cpu_capacity
from harness.domain.ids import parse_function_id
from harness.domain.registry import resolve_function
from harness.match.isolated import measure, verify_baseline
from harness.match.status_cache import target_fingerprint
from harness.match.status_programs import StatusPrograms

from .declarations import DeclarationResolver, ReviewedDeclaration
from .models import Baseline, Digest, Text, Unscored, Value, Plan
from .eligibility import Eligibility


class NativeJob(Value):
    identity: Digest
    content: bytes


class NativeResult(Value):
    identity: Digest
    directory: Text
    started: int
    ended: int
    report: Text
    report_sha256: Digest
    consumer_images: tuple[tuple[Text, Digest], ...] = ()


class BatchResult(Value):
    results: tuple[NativeResult | Unscored, ...]
    blocker: str | None = None
    cleanup_uncertain: bool = False

    @property
    def complete(self) -> bool:
        return (
            bool(self.results)
            and not self.blocker
            and not self.cleanup_uncertain
            and all(isinstance(r, NativeResult) for r in self.results)
        )


class NativeBatch:
    def __init__(
        self,
        root: Path,
        baseline: Baseline,
        *,
        declaration: ReviewedDeclaration | None = None,
        resolver: DeclarationResolver | None = None,
    ):
        self.root = root
        self.baseline = baseline
        self.ref = parse_function_id(baseline.selector)
        self.source = root / baseline.source
        self.declaration = declaration
        self.resolver = resolver

    def _generation(self):
        fn = resolve_function(self.root, self.ref)
        if (
            fn.source != self.source
            or sha256(
                read_file(self.root, self.baseline.source, max_bytes=4 << 20)
            ).hexdigest()
            != self.baseline.source_sha256
            or target_fingerprint(self.root, fn.manifest) != self.baseline.target_inputs
        ):
            raise ValueError("stale candidate source or target generation")
        with closing(StatusPrograms(self.root)) as programs:
            compiler = programs.fingerprint(self.source, for_handoff=True)
            programs.validate()
        if compiler != self.baseline.compiler:
            raise ValueError("stale candidate compiler generation")
        if self.declaration:
            if self.resolver is None:
                raise ValueError("missing declaration resolver")
            facts = self.declaration.facts
            current = self.resolver.resolve(
                self.baseline, facts.helper, facts.callee, facts.replacement
            )
            self.declaration.require_current(current.facts)
            if current.digest() != self.declaration.digest():
                raise ValueError("stale independent review")

    def _check_consumers(self, result, candidate, check):
        if not self.declaration:
            return ()
        facts = self.declaration.facts
        edit = facts.replacement
        lines = candidate.image.decode_text().splitlines()
        if (
            lines[edit.start - 1 : edit.start - 1 + len(edit.replacement.splitlines())]
            != edit.replacement.splitlines()
        ):
            raise ValueError("candidate does not contain the reviewed declaration")
        observed = {self.baseline.selector: result["function_image"]["current_sha256"]}
        group = Path(result["outputs"]["directory"]) / "fullgroup.json"
        if group.is_file():
            document = json.loads(
                read_file(
                    self.root,
                    group.relative_to(self.root).as_posix(),
                    max_bytes=4 << 20,
                )
            )
            if (
                document["source_image"]["sha256"] != candidate.image.sha256
                or not document["all_data_bytes_match"]
            ):
                raise ValueError("unverified grouped source image")
            for member in document["members"]:
                observed[str(parse_function_id(member["selector"]))] = member[
                    "current_sha256"
                ]
        for consumer in facts.consumers:
            check()
            ref = parse_function_id(consumer.selector)
            source = resolve_function(self.root, ref).source
            if source is None:
                raise ValueError("missing consumer source")
            if source != self.source:
                content = read_file(
                    self.root,
                    source.relative_to(self.root).as_posix(),
                    max_bytes=4 << 20,
                )
                isolated = CandidateInput.stage(
                    self.root, source, content, consumer.source
                )
                observed[consumer.selector] = measure(self.root, ref, isolated)[
                    "function_image"
                ]["current_sha256"]
            if (
                consumer.selector != self.baseline.selector
                and observed.get(consumer.selector) != consumer.image
            ):
                raise ValueError(f"missing or changed consumer: {consumer.selector}")
        if set(observed) != {c.selector for c in facts.consumers}:
            raise ValueError("consumer coverage differs from review")
        return tuple(sorted(observed.items()))

    def _measure(self, job, check):
        check()
        started = monotonic_ns()
        candidate = CandidateInput.stage(
            self.root, self.source, job.content, self.baseline.source_sha256
        )
        check()
        result = measure(self.root, self.ref, candidate)
        check()
        images = self._check_consumers(result, candidate, check)
        report = Path(result["outputs"]["summary"]).relative_to(self.root).as_posix()
        return NativeResult(
            identity=job.identity,
            consumer_images=images,
            directory=candidate.directory.relative_to(self.root).as_posix(),
            started=started,
            ended=monotonic_ns(),
            report=report,
            report_sha256=sha256(
                read_file(self.root, report, max_bytes=4 << 20)
            ).hexdigest(),
        )

    def execute(
        self, plan: Plan, eligibility: Eligibility, deadline: float, cancelled: Event
    ) -> BatchResult:
        if (
            plan.baseline != self.baseline
            or eligibility.forms.evidence.baseline != self.baseline
            or eligibility.declaration != self.declaration
        ):
            raise ValueError("plan scope differs from execution")
        proposals = tuple(c.proposal for c in plan.candidates)
        screened = eligibility.screen(proposals)
        accepted = {item.identity: item for item in screened.eligible}
        if screened.rejected or set(accepted) != {c.identity for c in plan.candidates}:
            raise ValueError("selected candidates no longer eligible")
        jobs = []
        for candidate in plan.candidates:
            content = eligibility.forms.render(
                candidate.proposal.edits, self.declaration
            ).encode()
            if sha256(content).hexdigest() != accepted[candidate.identity].source:
                raise ValueError("candidate rendering changed")
            jobs.append(NativeJob(identity=candidate.identity, content=content))
        return self.run(tuple(jobs), plan.budget.workers, deadline, cancelled)

    def run(
        self,
        jobs: tuple[NativeJob, ...],
        workers: int,
        deadline: float,
        cancelled: Event,
    ) -> BatchResult:
        if (
            workers < 1
            or not isfinite(deadline)
            or not jobs
            or len({j.identity for j in jobs}) != len(jobs)
        ):
            raise ValueError(
                "expected distinct jobs, a deadline and a positive worker allowance"
            )
        stopped = Event()
        results = {}
        blocker = None
        uncertain = False

        def check():
            if cancelled.is_set() or stopped.is_set():
                raise InterruptedError("batch cancelled")
            if time() >= deadline:
                raise TimeoutError("probe deadline expired")

        try:
            check()
            with stable_sources(self.root), process_admission(check):
                check()
                self._generation()
                verified = verify_baseline(self.root, self.ref)
                if (
                    verified["function_image"]["original_sha256"]
                    != self.baseline.original_sha256
                    or verified["original_size"]
                    != self.baseline.end - self.baseline.start
                    or verified["current_size"] != self.baseline.current * 4
                    or verified["instruction_count"]["matching"]
                    != self.baseline.matching
                ):
                    raise ValueError("original baseline differs from plan")
                if self.declaration:
                    for consumer in self.declaration.facts.consumers:
                        check()
                        pre = (
                            verified
                            if consumer.selector == self.baseline.selector
                            else verify_baseline(
                                self.root, parse_function_id(consumer.selector)
                            )
                        )
                        if pre["function_image"]["current_sha256"] != consumer.image:
                            raise ValueError(
                                f"consumer baseline drift: {consumer.selector}"
                            )
                self._generation()
                capacity = min(cpu_capacity(), compile_jobs(len(jobs), workers))
                pending = {}
                cursor = 0
                with ThreadPoolExecutor(max_workers=capacity) as pool:
                    while pending or (not stopped.is_set() and cursor < len(jobs)):
                        while (
                            not stopped.is_set()
                            and cursor < len(jobs)
                            and len(pending) < capacity
                        ):
                            if cancelled.is_set() or time() >= deadline:
                                stopped.set()
                                blocker = (
                                    "cancelled"
                                    if cancelled.is_set()
                                    else "deadline expired"
                                )
                                break
                            job = jobs[cursor]
                            pending[
                                pool.submit(
                                    copy_context().run, self._measure, job, check
                                )
                            ] = job.identity
                            cursor += 1
                        if not pending:
                            break
                        done, _ = wait(pending, return_when=FIRST_COMPLETED)
                        for future in done:
                            identity = pending.pop(future)
                            try:
                                results[identity] = future.result()
                            except Exception as error:
                                stopped.set()
                                uncertain |= isinstance(error, ProcessCleanupError)
                                reason = str(error) or type(error).__name__
                                if not blocker or isinstance(
                                    error, ProcessCleanupError
                                ):
                                    blocker = reason
                                status = (
                                    "cancelled"
                                    if isinstance(
                                        error, (InterruptedError, TimeoutError)
                                    )
                                    else "failed"
                                )
                                results[identity] = Unscored(
                                    identity=identity, status=status, reason=reason
                                )
                if not blocker and not uncertain:
                    self._generation()
                    check()
        except (OSError, ValueError, RuntimeError) as error:
            uncertain |= isinstance(error, ProcessCleanupError)
            blocker = str(error) or type(error).__name__
            for identity, result in results.items():
                if isinstance(result, NativeResult):
                    results[identity] = Unscored(
                        identity=identity, status="failed", reason=blocker
                    )

        def disposition(job):
            if job.identity in results:
                return results[job.identity]
            return Unscored(
                identity=job.identity, status="unrun", reason=blocker or "not admitted"
            )

        return BatchResult(
            results=tuple(map(disposition, jobs)),
            blocker=blocker,
            cleanup_uncertain=uncertain,
        )
