"""Repository-owned persistence for rename plans, records and receipts."""

from __future__ import annotations

import json
import sqlite3
import uuid
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Iterable, Mapping, Sequence

from sqlalchemy import delete, select, func
from pydantic import FiniteFloat, Field
from harness.common.models import FrozenHarnessModel

from harness.repository.core import SqliteRepository
from harness.repository.paths import rename_receipts_path
from harness.repository.sqlite_reader import open_reader
from harness.repository.rename_models import (
    RenameBase,
    RenameMetadataRow,
    RenamePlanRow,
    RenameRecordRow,
    RenameReceiptRow,
)

RENAME_RECEIPTS_SCHEMA = "harness.rename-receipts/v1"


def _now() -> str:
    return datetime.now(timezone.utc).isoformat()


def _identifier() -> str:
    return uuid.uuid4().hex


class BatchProfile(FrozenHarnessModel):
    receipt_id: str
    created_at: str
    passed: bool
    applied: bool
    rows: int = Field(ge=0)
    timings: dict[str, FiniteFloat]


class RenameReceiptRepository(SqliteRepository):
    """SQLAlchemy/Pydantic repository for rename evidence storage."""

    def __init__(self, root: Path, *, read_only: bool = False) -> None:
        self.root = root
        self.read_only = read_only
        self.path = rename_receipts_path(root)
        if read_only:
            connection = open_reader(self.path)
            connection.row_factory = sqlite3.Row
            super().__init__(connection, root=root, owned=True, read_only=True)
            try:
                if self._schema_value() != RENAME_RECEIPTS_SCHEMA:
                    raise ValueError("rename receipts schema is stale")
            except BaseException:
                self.close()
                raise
            return
        self.path.parent.mkdir(parents=True, exist_ok=True)
        connection = sqlite3.connect(self.path)
        connection.row_factory = sqlite3.Row
        connection.execute("PRAGMA foreign_keys = ON")
        super().__init__(connection, root=root, owned=True)
        try:
            self._initialize_schema()
        except BaseException:
            self.close()
            raise

    def _initialize_schema(self) -> None:
        RenameBase.metadata.create_all(self._engine)
        value = self._schema_value()
        if value != RENAME_RECEIPTS_SCHEMA:
            if value is not None:
                self.execute("DROP TABLE IF EXISTS rename_records")
                self.execute("DROP TABLE IF EXISTS rename_receipts")
                self.execute("DROP TABLE IF EXISTS rename_plans")
                self.write(delete(RenameMetadataRow))
                RenameBase.metadata.create_all(self._engine)
            self.write_model(
                RenameMetadataRow,
                {"key": "schema", "value": RENAME_RECEIPTS_SCHEMA},
            )
        self.commit()

    def _schema_value(self) -> str | None:
        records = self.records(RenameMetadataRow, RenameMetadataRow.key == "schema")
        return None if not records else records[0].value

    # Input construction -------------------------------------------------

    def new_plan(
        self,
        *,
        target: str,
        old: str,
        new: str,
        passed: bool,
        payload: Mapping[str, Any],
        address: int | None = None,
        source: str | None = None,
        receipt_id: str | None = None,
        plan_id: str | None = None,
        created_at: str | None = None,
    ) -> Any:
        from harness.repository.schemas import RenamePlanSchema

        return RenamePlanSchema.model_validate(
            {
                "plan_id": plan_id or _identifier(),
                "receipt_id": receipt_id,
                "target": target,
                "old_name": old,
                "new_name": new,
                "address": address,
                "source_path": source,
                "passed": int(bool(passed)),
                "created_at": created_at or _now(),
                "payload": json.dumps(payload, sort_keys=True),
            }
        )

    def new_receipt(
        self,
        *,
        action: str,
        applied: bool,
        passed: bool,
        payload: Mapping[str, Any],
        receipt_id: str | None = None,
        created_at: str | None = None,
    ) -> Any:
        from harness.repository.schemas import RenameReceiptSchema

        return RenameReceiptSchema.model_validate(
            {
                "receipt_id": receipt_id or _identifier(),
                "action": action,
                "applied": int(bool(applied)),
                "passed": int(bool(passed)),
                "created_at": created_at or _now(),
                "payload": json.dumps(payload, sort_keys=True),
            }
        )

    def new_records(
        self, receipt_id: str, records: Iterable[Mapping[str, Any]]
    ) -> list[Any]:
        from harness.repository.schemas import RenameRecordSchema

        return [
            RenameRecordSchema.model_validate(
                {
                    "receipt_id": receipt_id,
                    "ordinal": ordinal,
                    "kind": str(entry["kind"]),
                    "file_path": entry.get("file_path"),
                    "code": entry.get("code"),
                    "message": entry.get("message"),
                    "payload": json.dumps(entry.get("payload", {}), sort_keys=True),
                }
            )
            for ordinal, entry in enumerate(records)
        ]

    # Persistence --------------------------------------------------------

    def record_operation(
        self,
        *,
        target: str,
        old: str,
        new: str,
        action: str,
        applied: bool,
        passed: bool,
        payload: Mapping[str, Any],
        records: Iterable[Mapping[str, Any]] = (),
        address: int | None = None,
        source: str | None = None,
        plan_id: str | None = None,
        receipt_id: str | None = None,
        created_at: str | None = None,
    ) -> tuple[Any, Any]:
        receipt = self.new_receipt(
            action=action,
            applied=applied,
            passed=passed,
            payload=payload,
            receipt_id=receipt_id,
            created_at=created_at,
        )
        plan = self.new_plan(
            target=target,
            old=old,
            new=new,
            address=address,
            source=source,
            passed=passed,
            payload=payload,
            receipt_id=receipt.receipt_id,
            plan_id=plan_id,
            created_at=created_at,
        )
        self.record_many(
            [(receipt, [plan], self.new_records(receipt.receipt_id, records))]
        )
        return plan, receipt

    def record_many(
        self,
        operations: Iterable[tuple[Any, Sequence[Any], Sequence[Any]]],
    ) -> list[Any]:
        """Validate and persist many receipt/plan/record tuples in one transaction."""
        materialized = list(operations)
        if not materialized:
            return []
        receipts, plans, records = [], [], []
        for receipt, receipt_plans, receipt_records in materialized:
            for plan in receipt_plans:
                if plan.receipt_id != receipt.receipt_id:
                    raise ValueError("rename plan receipt linkage mismatch")
            for record in receipt_records:
                if record.receipt_id != receipt.receipt_id:
                    raise ValueError("rename record receipt linkage mismatch")
            receipts.append(receipt)
            plans.extend(receipt_plans)
            records.extend(receipt_records)
        with self.transaction():
            self.write_schemas(RenameReceiptRow, receipts)
            self.write_schemas(RenamePlanRow, plans)
            self.write_schemas(RenameRecordRow, records)
        return receipts

    # Queries ------------------------------------------------------------

    def batch_profiles(self, limit: int) -> list[BatchProfile]:
        """Project bounded phase data without loading complete native receipts."""
        if not 1 <= limit <= 100:
            raise ValueError("profile limit must be between 1 and 100")
        receipt = RenameReceiptRow
        statement = (
            select(
                receipt.receipt_id,
                receipt.created_at,
                receipt.passed,
                receipt.applied,
                func.json_array_length(receipt.payload, "$.records").label("rows"),
                func.json_extract(receipt.payload, "$.timings").label("seconds"),
            )
            .where(
                receipt.action == "batch",
                func.json_type(receipt.payload, "$.timings") == "object",
            )
            .order_by(receipt.created_at.desc(), receipt.receipt_id.desc())
            .limit(limit)
        )
        return [
            BatchProfile.model_validate({**row, "timings": json.loads(row["seconds"])})
            for row in self.query(statement)
        ]

    def latest_plan(self, *, target: str, old: str, new: str) -> Any | None:
        found = self.model_records(
            RenamePlanRow,
            select(RenamePlanRow)
            .where(
                RenamePlanRow.target == target,
                RenamePlanRow.old_name == old,
                RenamePlanRow.new_name == new,
            )
            .order_by(RenamePlanRow.created_at.desc(), RenamePlanRow.plan_id.desc())
            .limit(1),
        )
        return found[0] if found else None

    def plans(
        self,
        *,
        target: str | None = None,
        receipt_id: str | None = None,
        limit: int | None = None,
    ) -> list[Any]:
        statement = select(RenamePlanRow)
        if target is not None:
            statement = statement.where(RenamePlanRow.target == target)
        if receipt_id is not None:
            statement = statement.where(RenamePlanRow.receipt_id == receipt_id)
        statement = statement.order_by(
            RenamePlanRow.created_at.desc(), RenamePlanRow.plan_id.desc()
        )
        if limit is not None:
            statement = statement.limit(limit)
        return self.model_records(RenamePlanRow, statement)

    def receipts(
        self,
        *,
        target: str | None = None,
        plan_id: str | None = None,
        action: str | None = None,
        limit: int | None = None,
    ) -> list[Any]:
        statement = select(RenameReceiptRow)
        if target is not None or plan_id is not None:
            statement = statement.join(
                RenamePlanRow, RenamePlanRow.receipt_id == RenameReceiptRow.receipt_id
            )
        if target is not None:
            statement = statement.where(RenamePlanRow.target == target)
        if plan_id is not None:
            statement = statement.where(RenamePlanRow.plan_id == plan_id)
        if action is not None:
            statement = statement.where(RenameReceiptRow.action == action)
        statement = statement.order_by(
            RenameReceiptRow.created_at.desc(),
            RenameReceiptRow.receipt_id.desc(),
        )
        if target is not None or plan_id is not None:
            statement = statement.distinct()
        if limit is not None:
            statement = statement.limit(limit)
        return self.model_records(RenameReceiptRow, statement)

    def latest_receipt(
        self,
        *,
        target: str | None = None,
        plan_id: str | None = None,
        action: str | None = None,
    ) -> Any | None:
        rows = self.receipts(target=target, plan_id=plan_id, action=action, limit=1)
        return rows[0] if rows else None

    def records_for(self, receipt_id: str) -> list[Any]:
        return self.model_records(
            RenameRecordRow,
            select(RenameRecordRow)
            .where(RenameRecordRow.receipt_id == receipt_id)
            .order_by(RenameRecordRow.ordinal),
        )

    def receipt_payload(self, receipt_id: str) -> dict[str, Any]:
        rows = self.records(RenameReceiptRow, RenameReceiptRow.receipt_id == receipt_id)
        if not rows:
            raise KeyError(receipt_id)
        return json.loads(rows[0].payload)

    def plan_payload(self, plan_id: str) -> dict[str, Any]:
        rows = self.records(RenamePlanRow, RenamePlanRow.plan_id == plan_id)
        if not rows:
            raise KeyError(plan_id)
        return json.loads(rows[0].payload)


def open_rename_repository(
    root: Path, *, read_only: bool = False
) -> RenameReceiptRepository:
    return RenameReceiptRepository(root, read_only=read_only)


__all__ = [
    "RENAME_RECEIPTS_SCHEMA",
    "RenameReceiptRepository",
    "open_rename_repository",
]
