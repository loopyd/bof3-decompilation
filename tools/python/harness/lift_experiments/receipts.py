"""Record verified isolated measurements for the lane's native gate and review."""

from __future__ import annotations

from hashlib import sha256
import json
from pathlib import Path
from uuid import uuid4

from harness.common.files import atomic_write
from harness.match.sweep_receipts import token_fingerprint

from .execution import BatchResult
from .models import Plan
from .outcomes import BatchOutcomes, native_diagnostics
from .eligibility import Eligibility


def record_batch(
    root: Path,
    packet: Path,
    plan: Plan,
    batch: BatchResult,
    results: BatchOutcomes,
    diff: dict,
    eligibility: Eligibility,
) -> dict:
    measured = results.completed(plan)
    key = uuid4().hex
    directory = packet.parent
    variants = []
    ownership = {}
    probes = {}
    exact = []
    improved = []
    for candidate, result, score in zip(
        plan.candidates, batch.results, measured, strict=True
    ):
        proposal = candidate.proposal
        data = native_diagnostics(root, result, diff)
        if sha256(data["patch"].encode()).hexdigest() != score.assembly:
            raise ValueError("changed measurement patch")
        content = eligibility.forms.render(
            proposal.edits, eligibility.declaration
        ).encode()
        name = f"{key}-{candidate.identity}.c"
        path = directory / name
        atomic_write(root, str(path), content, exclusive=True)
        stat = path.lstat()
        digest = sha256(content).hexdigest()
        ownership[name] = [stat.st_dev, stat.st_ino, digest]
        probe = proposal.hypothesis
        probes[name] = dict(
            line=probe.line,
            stage=probe.stage,
            cause=probe.cause,
            fix=probe.target,
            why=probe.reason,
        )
        data.update(
            variant=str(path),
            candidate_id=candidate.identity,
            source_sha256=digest,
            tokens_sha256=token_fingerprint(content.decode()),
            consumer_images=result.consumer_images,
        )
        variants.append(data)
        if score.byte_match:
            exact.append(str(path))
        elif (
            score.current == score.original == plan.baseline.current
            and score.matching > plan.baseline.matching
        ):
            improved.append(name)
    info = dict(
        id=key,
        plan=plan.plan_id(),
        baseline_sha256=plan.baseline.source_sha256,
        submitted=len(variants),
        scored=len(variants),
        failed=0,
        unrun=0,
    )
    row = dict(
        exit_code=0,
        status="ok",
        probes=probes,
        result=dict(route="isolated", batch=info, variants=variants, retained=None),
    )
    response = directory / f"{key}.response.json"
    encoded = json.dumps([row], separators=(",", ":")).encode()
    atomic_write(
        root,
        str(directory / f"{key}.generated.json"),
        json.dumps(ownership).encode(),
        exclusive=True,
    )
    atomic_write(root, str(response), encoded, exclusive=True)
    return dict(
        **info,
        response_path=str(response),
        response_sha256=sha256(encoded).hexdigest(),
        exact_candidates=exact,
        improved_candidates=improved,
    )
