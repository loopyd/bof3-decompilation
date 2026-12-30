"""Bind a private body experiment to its independent Pi reviewer decision."""

from __future__ import annotations

from hashlib import sha256
import json
from pathlib import Path
from typing import Annotated, Literal

from pydantic import StringConstraints, TypeAdapter

from harness.common.files import atomic_write, read_file
from harness.common.io import unique_object
from harness.match.sweep_receipts import scratch_file

from .eligibility import BodyReview
from .models import Digest, Text, Value

type RunId = Annotated[
    str, StringConstraints(pattern=r"^[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}$")
]


class ReviewRequest(Value):
    packet: Text
    packet_digest: Digest
    selector: Text
    baseline: Digest
    source_sha256: Digest
    candidate: Digest
    proposal: Digest
    local_widths: tuple[tuple[Text, Text, Text], ...] = ()

    @property
    def path(self) -> Path:
        return Path(self.packet).with_name(f"proposal-{self.candidate}.c")

    def stage(self, root: Path, content: bytes) -> None:
        if not self.path.exists():
            atomic_write(root, str(self.path), content, exclusive=True)
        self.verify()

    def verify(self) -> None:
        packet = Path(self.packet)
        for path, expected in (
            (packet, self.packet_digest),
            (packet.with_name("baseline.c"), self.source_sha256),
            (self.path, self.candidate),
        ):
            if sha256(scratch_file(path)).hexdigest() != expected:
                raise ValueError("semantic review input drift")


class Decision(Value):
    workflow: Literal["accepted", "blocked"]
    purpose: Literal["measure-body"]
    request: Digest
    arithmetic: Text
    accesses: Text
    control_flow: Text
    ranges: tuple[tuple[Text, Text], ...] = ()


class PublicationDecision(Value):
    workflow: Literal["accepted"]
    purpose: Literal["publish-partial"]
    lane: Text
    target: Text
    selector: Text
    packet: Text
    baseline_sha256: Digest
    candidate_sha256: Digest
    retained_sha256: Digest
    findings: Text

    @classmethod
    def verify(
        cls,
        root: Path,
        run: str,
        packet: Path,
        selector: str,
        baseline: str,
        promotion: dict,
    ) -> None:
        receipt = cls.model_validate(reviewer_output(root, run))
        if (
            receipt.packet != str(packet)
            or receipt.selector != selector
            or receipt.target != selector.split("@")[0]
            or receipt.baseline_sha256 != baseline
            or receipt.candidate_sha256 != promotion["source_sha256"]
            or receipt.retained_sha256 != promotion["retained_sha256"]
        ):
            raise ValueError("publication review does not match the selected gain")


def reviewer_output(root: Path, run: str) -> dict:
    TypeAdapter(RunId).validate_python(run, strict=True)
    prefix = f".pi/sessions/subagent-artifacts/{run}_bof3-reviewer"
    meta = json.loads(
        read_file(root, prefix + "_meta.json", max_bytes=1 << 20),
        object_pairs_hook=unique_object,
    )
    if (
        meta["runId"] != run
        or meta["agent"] != "bof3-reviewer"
        or meta["exitCode"] != 0
    ):
        raise ValueError("expected a completed independent reviewer")
    raw = read_file(root, prefix + "_output.md", max_bytes=32 << 10).decode().strip()
    if raw.startswith("```json\n") and raw.endswith("\n```"):
        raw = raw[8:-4]
    return json.loads(raw, object_pairs_hook=unique_object)


class ReviewedBody(Value):
    run: RunId
    request: ReviewRequest
    decision: Decision

    @classmethod
    def load(cls, root: Path, request: ReviewRequest, run: RunId) -> ReviewedBody:
        request.verify()
        try:
            decision = Decision.model_validate_json(
                json.dumps(reviewer_output(root, run))
            )
        except ValueError as error:
            raise ValueError("expected an independent measure-body decision") from error
        if decision.request != request.digest():
            raise ValueError("foreign body review")
        if decision.workflow == "accepted" and tuple(
            name for name, _ in decision.ranges
        ) != tuple(name for name, _, _ in request.local_widths):
            raise ValueError("review must establish the range of each changed local")
        return cls(run=run, request=request, decision=decision)

    def approval(self, baseline: str, content: bytes) -> BodyReview | None:
        if (
            self.decision.workflow != "accepted"
            or baseline != self.request.baseline
            or sha256(content).hexdigest() != self.request.candidate
        ):
            return None
        self.request.verify()
        return BodyReview(
            baseline=baseline,
            candidate=self.request.candidate,
            reviewer=self.run,
            arithmetic=self.decision.arithmetic,
            accesses=self.decision.accesses,
            control_flow=self.decision.control_flow,
            ranges=self.decision.ranges,
        )
