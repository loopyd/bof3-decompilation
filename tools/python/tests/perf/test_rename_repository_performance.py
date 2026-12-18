"""Measured performance contracts for rename and repository fast operations.

Targets recorded on the BOF3 harness workstation (2026-12-17) with SQLAlchemy
2.0/Pydantic v2 repository paths:

- bulk rename plan/receipt/record persistence: 2,000 operations <= 1.0 s with
  exactly three executemany INSERT statements (plans, receipts, records);
- rename receipt/plan/record queries: 200 rows <= 0.25 s and one SELECT each;
- reverse-index bulk Pydantic-validated symbol write/read: 5,000 rows <= 0.5 s
  with one statement per batch.

These bounds leave generous headroom over measured local timings while
forbidding per-row N+1 SQL round trips.
"""

from __future__ import annotations

import sqlite3
import time
from pathlib import Path

from sqlalchemy import event

from harness.repository.models import Symbol
from harness.repository.rename_store import open_rename_repository
from harness.repository.reverse_index import ReverseIndexRepository
from harness.repository.schema import create_schema

BULK_RENAME_OPERATIONS = 2_000
BULK_RENAME_TARGET_SECONDS = 1.0
QUERY_ROWS = 200
RENAME_QUERY_TARGET_SECONDS = 0.25
RECORD_QUERY_TARGET_SECONDS = 0.05
REVERSE_BULK_ROWS = 5_000
REVERSE_BULK_TARGET_SECONDS = 0.5


def _statements(engine) -> list[str]:
    statements: list[str] = []

    def record(_conn, _cursor, statement, _params, _context, _many) -> None:
        statements.append(statement)

    event.listen(engine, "before_cursor_execute", record)
    return statements


def test_rename_receipt_bulk_persistence_meets_target(tmp_path: Path) -> None:
    repository = open_rename_repository(tmp_path)
    try:
        operations = []
        for index in range(BULK_RENAME_OPERATIONS):
            receipt = repository.new_receipt(
                action="rename",
                applied=True,
                passed=True,
                payload={"index": index},
            )
            plan = repository.new_plan(
                target="exe/test",
                old=f"old_{index}",
                new=f"new_{index}",
                passed=True,
                payload={"index": index},
                receipt_id=receipt.receipt_id,
            )
            records = repository.new_records(
                receipt.receipt_id,
                [
                    {
                        "kind": "edit",
                        "file_path": f"src/{index}.c",
                        "payload": {"file": f"src/{index}.c"},
                    }
                ],
            )
            operations.append((receipt, [plan], records))
        statements = _statements(repository._engine)
        started = time.perf_counter()
        repository.record_many(operations)
        elapsed = time.perf_counter() - started
        assert elapsed <= BULK_RENAME_TARGET_SECONDS, (
            f"{BULK_RENAME_OPERATIONS} rename operations took {elapsed:.3f}s"
        )
        inserts = [
            sql for sql in statements if sql.lstrip().upper().startswith("INSERT")
        ]
        assert len(inserts) == 3, statements
    finally:
        repository.close()


def test_rename_receipt_queries_meet_targets(tmp_path: Path) -> None:
    repository = open_rename_repository(tmp_path)
    try:
        operations = []
        for index in range(BULK_RENAME_OPERATIONS):
            receipt = repository.new_receipt(
                action="rename",
                applied=True,
                passed=True,
                payload={"index": index},
            )
            plan = repository.new_plan(
                target="exe/test",
                old=f"old_{index}",
                new=f"new_{index}",
                passed=True,
                payload={"index": index},
                receipt_id=receipt.receipt_id,
            )
            records = repository.new_records(
                receipt.receipt_id,
                [
                    {
                        "kind": "edit",
                        "file_path": f"src/{index}.c",
                        "payload": {"file": f"src/{index}.c"},
                    }
                ],
            )
            operations.append((receipt, [plan], records))
        repository.record_many(operations)

        statements = _statements(repository._engine)
        started = time.perf_counter()
        receipts = repository.receipts(target="exe/test", limit=QUERY_ROWS)
        receipt_elapsed = time.perf_counter() - started
        assert len(receipts) == QUERY_ROWS
        assert receipt_elapsed <= RENAME_QUERY_TARGET_SECONDS
        assert len(statements) == 1

        statements.clear()
        started = time.perf_counter()
        plans = repository.plans(target="exe/test", limit=QUERY_ROWS)
        plan_elapsed = time.perf_counter() - started
        assert len(plans) == QUERY_ROWS
        assert plan_elapsed <= RENAME_QUERY_TARGET_SECONDS
        assert len(statements) == 1

        statements.clear()
        started = time.perf_counter()
        records = repository.records_for(receipts[0].receipt_id)
        record_elapsed = time.perf_counter() - started
        assert len(records) == 1
        assert record_elapsed <= RECORD_QUERY_TARGET_SECONDS
        assert len(statements) == 1
    finally:
        repository.close()


def test_reverse_repository_bulk_pydantic_round_trip_meets_target() -> None:
    connection = sqlite3.connect(":memory:")
    create_schema(connection)
    connection.execute(
        "INSERT INTO targets VALUES ('t', 'b', 'h', 0, 'rizin', 'v', 's', 'sh')"
    )
    connection.commit()
    repository = ReverseIndexRepository.from_sqlite(connection)
    try:
        rows = [
            {
                "target_id": "t",
                "address": index,
                "name": f"D_{index:08X}",
                "kind": "data",
            }
            for index in range(REVERSE_BULK_ROWS)
        ]
        statements = _statements(repository._engine)
        started = time.perf_counter()
        repository.write_models(Symbol, rows)
        write_elapsed = time.perf_counter() - started
        assert write_elapsed <= REVERSE_BULK_TARGET_SECONDS
        inserts = [
            sql for sql in statements if sql.lstrip().upper().startswith("INSERT")
        ]
        assert len(inserts) == 1, statements

        statements.clear()
        started = time.perf_counter()
        loaded = repository.records(Symbol)
        read_elapsed = time.perf_counter() - started
        assert len(loaded) == REVERSE_BULK_ROWS
        assert read_elapsed <= REVERSE_BULK_TARGET_SECONDS
        assert len(statements) == 1
    finally:
        repository.close()
