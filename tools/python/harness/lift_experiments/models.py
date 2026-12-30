"""Immutable inputs and results shared by planning and native measurement."""

from __future__ import annotations

from hashlib import sha256
import json
from typing import Annotated, Literal, Self

from pydantic import ConfigDict, Field, StringConstraints, model_validator

from harness.common.models import FrozenHarnessModel
from harness.domain.ids import parse_function_id


type Digest = Annotated[str, StringConstraints(pattern=r"^[a-f0-9]{64}$")]
type Text = Annotated[str, StringConstraints(strip_whitespace=True, min_length=1)]
type Positive = Annotated[int, Field(gt=0)]
type Count = Annotated[int, Field(ge=0)]
type Cause = Literal[
    "allocation",
    "lifetime",
    "scheduling",
    "width",
    "address",
    "lowering",
    "control",
    "aliasing",
    "dependency",
    "cse",
    "unknown",
]


class Value(FrozenHarnessModel):
    model_config = ConfigDict(strict=True, extra="forbid", validate_default=True)

    def digest(self) -> str:
        canonical = json.dumps(
            self.model_dump(mode="json"),
            sort_keys=True,
            separators=(",", ":"),
            allow_nan=False,
        )
        return sha256(canonical.encode()).hexdigest()


class Baseline(Value):
    selector: str
    source: Text
    source_sha256: Digest
    target_inputs: Digest
    compiler: Annotated[str, StringConstraints(pattern=r"^v1:[a-f0-9]{64}$")]
    original_sha256: Digest
    start: Count
    end: Positive
    matching: Count
    current: Positive

    @property
    def original(self) -> int:
        return (self.end - self.start) // 4

    @model_validator(mode="after")
    def check_identity(self) -> Self:
        ref = parse_function_id(self.selector)
        if (
            str(ref) != self.selector
            or self.selector.count("@") != 1
            or ref.address != self.start
        ):
            raise ValueError("expected canonical selector at member start")
        if self.start % 4 or self.end % 4 or not self.start < self.end <= 2**32:
            raise ValueError("invalid instruction range")
        if self.matching > min(self.original, self.current):
            raise ValueError("matching count exceeds available instructions")
        if (
            not self.source.startswith("src/bof3/")
            or not self.source.endswith(".c")
            or any(part in ("", ".", "..") for part in self.source.split("/"))
            or "\\" in self.source
        ):
            raise ValueError("expected an owned source path")
        return self


class Structure(Value):
    version: Literal[1] = 1
    compiler_profile: Digest
    residual: Cause
    operations: tuple[Text, ...]
    dependencies: tuple[tuple[int, int, int], ...]


class FamilySummary(Value):
    family: Text
    donors: tuple[Text, ...]
    samples: Positive
    improved: Count
    distinct: Count


class Budget(Value):
    batches: int = Field(ge=1, le=50)
    candidates: Positive
    workers: Positive
    pairs: Count
    exploration: Count
    proposed: Count

    @model_validator(mode="after")
    def check_capacity(self) -> Self:
        if (
            self.exploration + self.proposed > self.candidates
            or self.workers > self.candidates
        ):
            raise ValueError("budget exceeds candidate capacity")
        return self


class Edit(Value):
    start: Positive
    end: Positive
    replacement: str

    @model_validator(mode="after")
    def check_range(self) -> Self:
        if self.end < self.start or self.replacement.endswith(("\n", "\r")):
            raise ValueError("invalid inclusive source edit")
        return self


class Hypothesis(Value):
    cause: Cause
    target: int
    line: Count
    stage: Literal["rtl", "cse", "emitted"]
    reason: Text


class Proposal(Value):
    family: Text
    origin: Literal["generated", "lifter", "pair"]
    edits: tuple[Edit, ...] = Field(min_length=1)
    hypothesis: Hypothesis
    reads: tuple[Text, ...] = ()
    writes: tuple[Text, ...] = ()
    parents: tuple[Digest, ...] = ()

    @model_validator(mode="after")
    def check_shape(self) -> Self:
        if any(a.end >= b.start for a, b in zip(self.edits, self.edits[1:])):
            raise ValueError("overlapping or unordered edits")
        if (self.origin == "pair" and len(set(self.parents)) != 2) or len(
            self.parents
        ) != (2 if self.origin == "pair" else 0):
            raise ValueError("only combinations have two distinct parents")
        return self


class Candidate(Value):
    identity: Digest
    proposal: Proposal
    alternatives: tuple[Proposal, ...] = ()
    components: tuple[tuple[Text, int], ...]
    samples: Count
    reason: Text


class Plan(Value):
    baseline: Baseline
    history: Digest
    policy: Digest
    seed: int
    budget: Budget
    candidates: tuple[Candidate, ...]
    pool: tuple[Digest, ...] = ()

    def plan_id(self) -> str:
        return self.model_copy(
            update={"budget": self.budget.model_copy(update={"workers": 1})}
        ).digest()

    @model_validator(mode="after")
    def check_candidates(self) -> Self:
        if len(self.candidates) > self.budget.candidates or len(
            {c.identity for c in self.candidates}
        ) != len(self.candidates):
            raise ValueError("duplicate candidates or exceeded capacity")
        return self


class Measurement(Value):
    identity: Digest
    status: Literal["scored"]
    assembly: Digest
    original: Positive
    current: Positive
    matching: Count
    byte_match: bool
    fixed: tuple[int, ...] | None
    lost: tuple[int, ...] | None
    prediction: Literal["fixed", "missed", "unverified"]

    @property
    def score(self) -> float:
        return round(100 * self.matching / max(self.original, self.current), 2)

    @property
    def original_size(self) -> int:
        return self.original * 4

    @property
    def current_size(self) -> int:
        return self.current * 4

    @model_validator(mode="after")
    def check_measurement(self) -> Self:
        if (
            self.matching > min(self.original, self.current)
            or self.byte_match
            and not self.matching == self.original == self.current
        ):
            raise ValueError("contradictory measurement")
        if (self.fixed is None) != (self.lost is None) or (self.fixed is None) != (
            self.prediction == "unverified"
        ):
            raise ValueError("inconsistent attribution coverage")
        if self.prediction == "fixed" and not self.fixed:
            raise ValueError("prediction hit without recovery")
        if set(self.fixed or ()) & set(self.lost or ()):
            raise ValueError("an instruction cannot be both fixed and lost")
        return self


class Unscored(Value):
    identity: Digest
    status: Literal["rejected", "failed", "cancelled", "unrun"]
    reason: Text


type Outcome = Annotated[Measurement | Unscored, Field(discriminator="status")]
