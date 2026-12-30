"""SQLAlchemy repository for the disposable matching receipt cache."""

from __future__ import annotations

import json
import sqlite3
import zlib
from collections.abc import Iterable
from pathlib import Path
from typing import Any

from sqlalchemy import Integer, LargeBinary, Text, inspect, select
from sqlalchemy.dialects.sqlite import insert as sqlite_insert
from sqlalchemy.orm import DeclarativeBase, Mapped, mapped_column

from harness.repository.central import open_store
from harness.repository.core import SqliteRepository
from harness.repository.memory import InMemoryCache

STATUS_CACHE_SCHEMA = "harness.decomp-status-cache/v12"


class StatusCacheBase(DeclarativeBase):
    pass


class CacheMetadata(StatusCacheBase):
    __tablename__ = "status_metadata"

    key: Mapped[str] = mapped_column(Text, primary_key=True)
    value: Mapped[str] = mapped_column(Text, nullable=False)


class CacheResult(StatusCacheBase):
    __tablename__ = "status_results"

    target: Mapped[str] = mapped_column(Text, primary_key=True)
    source: Mapped[str] = mapped_column(Text, primary_key=True)
    address: Mapped[int] = mapped_column(Integer, primary_key=True)
    fingerprint: Mapped[str] = mapped_column(Text, nullable=False)
    record: Mapped[str] = mapped_column(Text, nullable=False)


class CacheInspection(StatusCacheBase):
    __tablename__ = "status_inspections"

    key: Mapped[str] = mapped_column(Text, primary_key=True)
    value: Mapped[bytes] = mapped_column(LargeBinary, nullable=False)


_MAX_INSPECTION_BYTES = 8 << 20


def _compress_inspection(raw: str) -> bytes:
    data = raw.encode()
    if len(data) > _MAX_INSPECTION_BYTES:
        raise ValueError("oversized status inspection")
    return zlib.compress(data, level=3)


def _decompress_inspection(data: bytes) -> str:
    stream = zlib.decompressobj()
    raw = stream.decompress(data, _MAX_INSPECTION_BYTES + 1)
    if not stream.eof or stream.unused_data or len(raw) > _MAX_INSPECTION_BYTES:
        raise ValueError("invalid compressed status inspection")
    return raw.decode()


def _validate_identity(target: str, source: str, address: int) -> dict[str, str]:
    from harness.common.directory import validate_repo_path
    from harness.domain.ids import normalize_target_id

    if not isinstance(target, str) or normalize_target_id(target).value != target:
        raise ValueError("status cache target must be canonical")
    validate_repo_path(source)
    if type(address) is not int or not 0 <= address <= 0xFFFFFFFF:
        raise ValueError("status cache address must be an unsigned 32-bit integer")
    return {"target": target, "source": source, "address": f"0x{address:08X}"}


class StatusCacheRepository(SqliteRepository):
    """Receipt storage for match-status results and compiler inspections."""

    def __init__(self, root: Path, *, read_only: bool = False) -> None:
        self._pending_inspections: dict[str, str] = {}
        self._inspections = InMemoryCache[str, str | None](
            "status.inspections", maxsize=1024
        )
        connection = open_store(root, read_only=read_only)
        connection.row_factory = sqlite3.Row
        super().__init__(connection, root=root, owned=True, read_only=read_only)
        try:
            if read_only:
                if not inspect(self._engine).has_table(CacheMetadata.__tablename__):
                    raise FileNotFoundError("status cache not initialized")
                if self._schema_value() != STATUS_CACHE_SCHEMA:
                    raise ValueError("status cache schema is stale")
            else:
                self._initialize_schema()
            columns = inspect(self._engine).get_columns(CacheInspection.__tablename__)
            if not any(
                column["name"] == "value" and isinstance(column["type"], LargeBinary)
                for column in columns
            ):
                raise ValueError("status inspections require explicit BLOB migration")
        except BaseException:
            self.close()
            raise

    def _initialize_schema(self) -> None:
        StatusCacheBase.metadata.create_all(self._engine)
        value = self._schema_value()
        if value == STATUS_CACHE_SCHEMA:
            self.commit()
            return
        if value is not None:
            CacheResult.__table__.drop(self._engine)
            CacheInspection.__table__.drop(self._engine)
            StatusCacheBase.metadata.create_all(self._engine)
        validated_metadata = self.validated(
            CacheMetadata, {"key": "schema", "value": STATUS_CACHE_SCHEMA}
        )
        self.write(
            sqlite_insert(CacheMetadata)
            .values(**validated_metadata)
            .on_conflict_do_update(
                index_elements=["key"],
                set_={"value": STATUS_CACHE_SCHEMA},
            )
        )
        self.commit()

    def _schema_value(self) -> str | None:
        records = self.records(CacheMetadata, CacheMetadata.key == "schema")
        return None if not records else records[0].value

    def prefetch_inspections(self, keys: Iterable[str]) -> None:
        missing = [key for key in dict.fromkeys(keys) if key not in self._inspections]
        for start in range(0, len(missing), 500):
            batch = missing[start : start + 500]
            rows = self.query(
                select(CacheInspection.key, CacheInspection.value).where(
                    CacheInspection.key.in_(batch)
                )
            )
            found = {}
            for row in self.validated_many(CacheInspection, rows):
                try:
                    found[row.key] = _decompress_inspection(row.value)
                except (ValueError, zlib.error):
                    continue
            for key in batch:
                self._inspections.set(key, found.get(key))

    def get_inspection(self, key: str) -> dict[str, Any] | None:
        if key in self._pending_inspections:
            return json.loads(self._pending_inspections[key])
        if key not in self._inspections:
            self.prefetch_inspections([key])
        raw = self._inspections.get(key)
        if raw is None:
            return None
        try:
            value = json.loads(raw)
        except ValueError:
            return None
        return value if isinstance(value, dict) else None

    def put_inspection(self, key: str, value: dict[str, Any]) -> None:
        if self.read_only:
            return
        self._pending_inspections[key] = json.dumps(value, sort_keys=True)
        self._inspections.set(key, self._pending_inspections[key])
        if len(self._pending_inspections) >= 64:
            self._flush_inspections()

    def _flush_inspections(self) -> None:
        if self.read_only:
            self._pending_inspections.clear()
            return
        if not self._pending_inspections:
            return
        validated = self.validated_many(
            CacheInspection,
            (
                {"key": key, "value": _compress_inspection(value)}
                for key, value in self._pending_inspections.items()
            ),
        )
        statement = sqlite_insert(CacheInspection)
        statement = statement.on_conflict_do_update(
            index_elements=["key"], set_={"value": statement.excluded.value}
        )
        with self.transaction():
            self.write(statement, [row.model_dump() for row in validated])
        self._pending_inspections.clear()

    def get(
        self, target: str, source: str, address: int, fingerprint: str
    ) -> dict[str, Any] | None:
        expected = _validate_identity(target, source, address)
        rows = self.query(
            select(CacheResult.record).where(
                CacheResult.target == target,
                CacheResult.source == source,
                CacheResult.address == address,
                CacheResult.fingerprint == fingerprint,
            )
        )
        if not rows:
            return None
        try:
            record = json.loads(next(iter(rows[0].values())))
        except json.JSONDecodeError:
            return None
        if not isinstance(record, dict) or any(
            record.get(name) != value for name, value in expected.items()
        ):
            return None
        return record

    def observations(
        self, target: str, members: set[tuple[str, int]]
    ) -> dict[tuple[str, int], tuple[str, dict | None]]:
        """Fetch requested summaries before paying for live tool fingerprints."""
        result = {}
        for source, address in members:
            _validate_identity(target, source, address)
        sources = sorted({source for source, _ in members})
        for start in range(0, len(sources), 500):
            rows = self.query(
                select(
                    CacheResult.target,
                    CacheResult.source,
                    CacheResult.address,
                    CacheResult.fingerprint,
                    CacheResult.record,
                ).where(
                    CacheResult.target == target,
                    CacheResult.source.in_(sources[start : start + 500]),
                )
            )
            for row in self.validated_many(CacheResult, rows):
                key = row.source, row.address
                if key not in members:
                    continue
                expected = _validate_identity(target, *key)
                try:
                    record = json.loads(row.record)
                except (ValueError, TypeError):
                    record = None
                if not isinstance(record, dict) or any(
                    record.get(k) != v for k, v in expected.items()
                ):
                    result[key] = ("", None)
                else:
                    result[key] = (row.fingerprint, record)
        return result

    def put(
        self,
        target: str,
        source: str,
        address: int,
        fingerprint: str,
        record: dict[str, Any],
    ) -> None:
        self.put_many(target, [(source, address, fingerprint, record)])

    def put_many(
        self,
        target: str,
        entries: Iterable[tuple[str, int, str, dict[str, Any]]],
    ) -> None:
        if self.read_only:
            raise ValueError("cannot write a read-only status cache")
        rows = []
        for source, address, fingerprint, record in entries:
            expected = _validate_identity(target, source, address)
            if not isinstance(record, dict) or any(
                record.get(name) != value for name, value in expected.items()
            ):
                raise ValueError("status cache record differs from function identity")
            rows.append(
                {
                    "target": target,
                    "source": source,
                    "address": address,
                    "fingerprint": fingerprint,
                    "record": json.dumps(record, sort_keys=True),
                }
            )
        if not rows:
            return
        statement = sqlite_insert(CacheResult)
        with self.transaction():
            self.write(
                statement.on_conflict_do_update(
                    index_elements=["target", "source", "address"],
                    set_={
                        "fingerprint": statement.excluded.fingerprint,
                        "record": statement.excluded.record,
                    },
                    where=(CacheResult.fingerprint != statement.excluded.fingerprint)
                    | (CacheResult.record != statement.excluded.record),
                ),
                [row.model_dump() for row in self.validated_many(CacheResult, rows)],
            )

    def close(self) -> None:
        try:
            self._flush_inspections()
        finally:
            super().close()
