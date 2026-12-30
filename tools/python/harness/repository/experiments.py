"""Index generation-pinned native experiment receipts in the shared reverse store."""

from __future__ import annotations

from hashlib import sha256
from pathlib import Path
from typing import Literal
from collections.abc import Callable

from pydantic import model_validator

from sqlalchemy import Index, String, select
from sqlalchemy.dialects.sqlite import insert
from sqlalchemy.orm import DeclarativeBase, Mapped, mapped_column

from harness.common import profiling
from harness.lift_experiments.models import (
    Baseline,
    FamilySummary,
    Structure,
    Measurement,
    Outcome,
    Positive,
    Text,
    Value,
    Digest,
)
from harness.repository.central import open_store
from harness.repository.core import SqliteRepository


class Sample(Value):
    source: Digest
    tokens: Digest | None
    family: Text
    structure: Digest
    outcome: Outcome


class Receipt(Value):
    declaration: Digest | None = None
    batch: Text
    baseline: Baseline
    submitted: Positive
    samples: tuple[Sample, ...]

    def verify(self) -> None:
        if (
            len(self.samples) != self.submitted
            or len({s.outcome.identity for s in self.samples}) != self.submitted
        ):
            raise ValueError("incomplete or duplicate candidate set")
        if any(
            not isinstance(s.outcome, Measurement)
            or s.outcome.original != self.baseline.original
            for s in self.samples
        ):
            raise ValueError("incomplete or foreign measurement")


class Snapshot(Value):
    declaration: Digest | None = None
    batches: tuple[tuple[Text, Digest], ...]

    @model_validator(mode="after")
    def check_order(self):
        names = tuple(name for name, _ in self.batches)
        if names != tuple(sorted(set(names))):
            raise ValueError("expected unique ordered batches")
        return self

    @property
    def ids(self) -> tuple[str, ...]:
        return tuple(name for name, _ in self.batches)


class CacheKey(Value):
    version: Literal[1] = 1
    layer: Literal["classification", "summary", "plan"]
    inputs: tuple[Digest, ...]

    @classmethod
    def classification(cls, evidence: Value, declaration: Digest | None = None):
        inputs = (
            (evidence.digest(),)
            if declaration is None
            else (evidence.digest(), declaration)
        )
        return cls(layer="classification", inputs=inputs)

    @classmethod
    def summary(cls, structure: Structure, snapshot: Snapshot):
        return cls(layer="summary", inputs=(structure.digest(), snapshot.digest()))

    @classmethod
    def plan(
        cls,
        evidence: Value,
        snapshot: Snapshot,
        policy: Digest,
        budget: Value,
        seed: int,
        candidates: tuple[Digest, ...],
    ):
        return cls(
            layer="plan",
            inputs=(
                evidence.digest(),
                snapshot.digest(),
                policy,
                budget.digest(),
                sha256(str(seed).encode()).hexdigest(),
                *sorted(candidates),
            ),
        )


class ExperimentBase(DeclarativeBase):
    pass


class Batch(ExperimentBase):
    __tablename__ = "lift_experiment_batches_v2"
    declaration: Mapped[str | None]
    batch: Mapped[str] = mapped_column(primary_key=True)
    digest: Mapped[str]
    baseline: Mapped[str]
    selector: Mapped[str]
    compiler: Mapped[str]


class Result(ExperimentBase):
    __tablename__ = "lift_experiment_results_v2"
    batch: Mapped[str] = mapped_column(primary_key=True)
    identity: Mapped[str] = mapped_column(primary_key=True)
    ordinal: Mapped[int]
    generation: Mapped[str]
    source: Mapped[str]
    tokens: Mapped[str | None] = mapped_column(String)
    structure: Mapped[str]
    family: Mapped[str]
    payload: Mapped[str]
    __table_args__ = (
        Index("lift_source_v2", "generation", "source"),
        Index("lift_tokens_v2", "generation", "tokens"),
        Index("lift_structure_v2", "structure", "family"),
    )


class Analysis(ExperimentBase):
    __tablename__ = "lift_experiment_analysis_v1"
    key: Mapped[str] = mapped_column(primary_key=True)
    digest: Mapped[str]
    payload: Mapped[str]


class ExperimentRepository(SqliteRepository):
    def __init__(self, root: Path):
        super().__init__(open_store(root), root=root)
        try:
            with self.transaction():
                self.execute("BEGIN IMMEDIATE")
                ExperimentBase.metadata.create_all(self.session.connection())
        except BaseException:
            self.close()
            raise

    def cached[T: Value](
        self, key: CacheKey, model: type[T], load: Callable[[], T]
    ) -> T:
        def count(event: str):
            if profiling.active is not None:
                profiling.active.add(f"lift_experiments.{key.layer}.{event}")

        identity = key.digest()
        with self.transaction():
            row = self.row(
                "SELECT payload, digest FROM lift_experiment_analysis_v1 WHERE key=?",
                (identity,),
            )
        if row is not None:
            try:
                value = model.model_validate_json(row["payload"])
                if value.digest() == row["digest"]:
                    count("hit")
                    return value
            except ValueError:
                pass
            count("invalidation")
        count("miss")
        value = load()
        if not isinstance(value, model):
            raise TypeError("unexpected experiment cache value")
        statement = insert(Analysis).values(
            key=identity, digest=value.digest(), payload=value.model_dump_json()
        )
        with self.transaction():
            self.write(
                statement.on_conflict_do_update(
                    index_elements=[Analysis.key],
                    set_={
                        "digest": statement.excluded.digest,
                        "payload": statement.excluded.payload,
                    },
                )
            )
        return value

    def freeze(
        self, *, exclude: tuple[str, ...] = (), declaration: Digest | None = None
    ) -> Snapshot:
        rows = self.query(
            select(Batch.batch, Batch.digest)
            .where(Batch.selector.not_in(exclude), Batch.declaration == declaration)
            .order_by(Batch.batch)
        )
        return Snapshot(
            declaration=declaration,
            batches=tuple((row["batch"], row["digest"]) for row in rows),
        )

    def verify_snapshot(self, snapshot: Snapshot) -> None:
        rows = self.query(
            select(Batch.batch, Batch.digest)
            .where(
                Batch.batch.in_(snapshot.ids), Batch.declaration == snapshot.declaration
            )
            .order_by(Batch.batch)
        )
        if tuple((row["batch"], row["digest"]) for row in rows) != snapshot.batches:
            raise ValueError("history snapshot unavailable")

    def duplicates(
        self, baseline: Baseline, content: bytes, snapshot: Snapshot
    ) -> tuple[Sample, ...]:
        from harness.match.sweep_receipts import token_fingerprint

        self.verify_snapshot(snapshot)
        source = sha256(content).hexdigest()
        tokens = token_fingerprint(content.decode())
        equivalent = Result.source == source
        if tokens is not None:
            equivalent |= Result.tokens == tokens
        matches = self.query(
            select(Result.payload)
            .where(
                Result.generation == baseline.digest(),
                Result.batch.in_(snapshot.ids),
                equivalent,
            )
            .order_by(Result.batch, Result.ordinal)
        )
        return tuple(Sample.model_validate_json(row["payload"]) for row in matches)

    def summaries(
        self, structure: Structure, snapshot: Snapshot
    ) -> tuple[FamilySummary, ...]:
        self.verify_snapshot(snapshot)
        rows = self.query(
            select(Batch.selector, Batch.baseline, Result.family, Result.payload)
            .join(Batch, Batch.batch == Result.batch)
            .where(
                Result.structure == structure.digest(), Batch.batch.in_(snapshot.ids)
            )
            .order_by(Result.family, Batch.selector, Result.identity)
        )
        groups = {}
        for row in rows:
            outcome = Sample.model_validate_json(row["payload"]).outcome
            base = Baseline.model_validate_json(row["baseline"])
            improved = (
                outcome.matching > base.matching and outcome.current == base.original
            )
            groups.setdefault(row["family"], []).append(
                (row["selector"], outcome.assembly, improved)
            )
        return tuple(
            FamilySummary(
                family=family,
                donors=tuple(sorted({d for d, _, _ in samples})),
                samples=len(samples),
                improved=sum(gain for _, _, gain in samples),
                distinct=len({(d, a) for d, a, _ in samples}),
            )
            for family, samples in groups.items()
        )

    def record(self, receipt: Receipt) -> bool:
        receipt.verify()
        base = receipt.baseline
        digest = receipt.digest()
        generation = base.digest()
        rows = [
            dict(
                batch=receipt.batch,
                identity=s.outcome.identity,
                ordinal=i,
                generation=generation,
                source=s.source,
                tokens=s.tokens,
                structure=s.structure,
                family=s.family,
                payload=s.model_dump_json(),
            )
            for i, s in enumerate(receipt.samples)
        ]
        with self.transaction():
            added = self.query(
                insert(Batch)
                .values(
                    batch=receipt.batch,
                    digest=digest,
                    baseline=base.model_dump_json(),
                    selector=base.selector,
                    compiler=base.compiler,
                    declaration=receipt.declaration,
                )
                .on_conflict_do_nothing()
                .returning(Batch.digest)
            )
            if not added:
                if (
                    self.query(
                        select(Batch.digest).where(Batch.batch == receipt.batch)
                    )[0]["digest"]
                    != digest
                ):
                    raise ValueError("batch identity conflict")
                return False
            self.write_models(Result, rows)
        return True
