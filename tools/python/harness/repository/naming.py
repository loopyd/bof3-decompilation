"""Target-scoped naming projections from the validated reverse index."""

from hashlib import sha256
import json
import sqlite3
from pathlib import Path

from sqlalchemy import func, select

from .models import (
    Call,
    DataReference,
    Function,
    SelectedMapFingerprint,
    SourceFingerprint,
    Target,
)
from .reverse_index import ReverseIndexRepository, open_index_repository
from .paths import reverse_index_path
from .schema import create_schema
from .validation import StaleNamingSources, require_stable_layout


def open_packet_index(root: Path, *, targets, manifests) -> ReverseIndexRepository:
    try:
        return open_index_repository(
            reverse_index_path(root),
            root,
            targets=targets,
            manifests=manifests,
            naming_projection=True,
        )
    except StaleNamingSources as drift:
        from harness.analysis.index_build import TargetIndexBuilder

        build = TargetIndexBuilder(drift.repository, drift.target)
    connection = sqlite3.connect(":memory:")
    try:
        create_schema(connection)
        with ReverseIndexRepository(connection, root=root, owned=False) as index:
            build.populate_naming(index)
            index.commit()
        require_stable_layout(root, build.repository, targets=frozenset({build.target}))
        return ReverseIndexRepository(connection, root=root, read_only=True)
    except BaseException:
        connection.close()
        raise


def input_fingerprints(
    index: ReverseIndexRepository, target: str
) -> tuple[str, dict[str, str]]:
    inputs = index.query(
        select(Target.binary_sha256, Target.snapshot_sha256).where(Target.id == target)
    )
    for model in (SelectedMapFingerprint, SourceFingerprint):
        inputs.extend(
            index.query(
                select(model.source_path, model.sha256)
                .where(model.target_id == target)
                .order_by(model.source_path)
            )
        )
    generation = sha256(json.dumps(inputs, sort_keys=True).encode()).hexdigest()
    return generation, {
        row["source_path"]: row["sha256"] for row in inputs if "source_path" in row
    }


def functions(index: ReverseIndexRepository, target: str, addresses: set[int]):
    rows = index.query(
        select(
            Function.address,
            Function.compiled_symbol,
            Function.source,
            Function.lift_status,
        ).where(Function.target_id == target, Function.address.in_(addresses))
    )
    return {row["address"]: row for row in rows}


def consumers(index: ReverseIndexRepository, target: str, addresses: set[int]):
    calls = (
        select(
            Function.address, Call.caller.label("consumer"), func.count().label("sites")
        )
        .join(Call, Call.callee == Function.id)
        .where(Function.target_id == target, Function.address.in_(addresses))
        .group_by(Function.address, Call.caller)
    )
    refs = (
        select(
            DataReference.address,
            DataReference.function_id.label("consumer"),
            func.count().label("sites"),
        )
        .where(DataReference.target_id == target, DataReference.address.in_(addresses))
        .group_by(DataReference.address, DataReference.function_id)
    )
    for kind, statement in (("call", calls), ("data", refs)):
        for row in index.query(statement.order_by("address", "consumer")):
            yield row["address"], kind, row["consumer"], row["sites"]
