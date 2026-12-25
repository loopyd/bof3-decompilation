"""Shared SQLAlchemy-backed repository core for harness SQLite stores."""

from __future__ import annotations

import sqlite3
from contextlib import contextmanager
from pathlib import Path
from time import perf_counter_ns
from typing import Any, Iterable, Mapping

from sqlalchemy import create_engine, event, insert, select
from sqlalchemy.exc import DBAPIError
from sqlalchemy.orm import Session
from sqlalchemy.pool import StaticPool

from harness.common import profiling


def _start_statement(conn, cursor, statement, parameters, context, many):
    context.profile_start = perf_counter_ns()
    if work := profiling.active:
        work.add("sql_statements")
        if context.isinsert or context.isupdate or context.isdelete:
            work.add("sql_writes")


def _finish_statement(conn, cursor, statement, parameters, context, many):
    if work := profiling.active:
        work.elapsed("sql_ns", context.profile_start)


def _native_error(error: BaseException) -> BaseException:
    original = getattr(error, "orig", None)
    if isinstance(original, sqlite3.Error):
        return original
    return error


class SqliteRepository:
    """Own SQLAlchemy engine/session over one SQLite connection."""

    def __init__(
        self,
        connection: sqlite3.Connection,
        *,
        root: Path | None = None,
        owned: bool = True,
        read_only: bool = False,
    ) -> None:
        if not isinstance(connection, sqlite3.Connection):
            raise TypeError("repository connection must be a sqlite3.Connection")
        if connection.in_transaction:
            raise ValueError(
                "finish the caller's SQLite transaction before attaching a repository"
            )
        self.connection = connection
        self.root = root
        self.read_only = read_only
        self._owned = owned
        self._closed = False
        self._previous_query_only = (
            connection.execute("PRAGMA query_only").fetchone()[0]
            if read_only and not owned
            else None
        )
        self._engine = create_engine(
            "sqlite://",
            creator=lambda: connection,
            poolclass=StaticPool,
            pool_reset_on_return=None,
        )

        @event.listens_for(self._engine, "connect")
        def _pragma(dbapi_connection, _record) -> None:
            if read_only:
                dbapi_connection.execute("PRAGMA query_only = ON")

        if profiling.active:
            event.listen(self._engine, "before_cursor_execute", _start_statement)
            event.listen(self._engine, "after_cursor_execute", _finish_statement)
        self._session = Session(self._engine, close_resets_only=False)

    @classmethod
    def from_sqlite(
        cls,
        connection: sqlite3.Connection,
        *,
        root: Path | None = None,
        owned: bool = False,
        read_only: bool = False,
    ) -> "SqliteRepository":
        return cls(connection, root=root, owned=owned, read_only=read_only)

    @property
    def session(self) -> Session:
        return self._session

    def commit(self) -> None:
        try:
            self._session.commit()
        except DBAPIError as error:
            self._session.rollback()
            raise _native_error(error) from None

    def rollback(self) -> None:
        self._session.rollback()

    def close(self) -> None:
        if self._closed:
            return
        self._closed = True
        try:
            self._session.close()
        finally:
            try:
                self._engine.dispose(close=self._owned)
            finally:
                if self._owned:
                    self.connection.close()
                elif self._previous_query_only is not None:
                    self.connection.execute(
                        f"PRAGMA query_only = {self._previous_query_only}"
                    )

    def __enter__(self) -> "SqliteRepository":
        return self

    def __exit__(self, exc_type: object, *_exc: object) -> None:
        try:
            if exc_type is not None:
                self.rollback()
        finally:
            self.close()

    @contextmanager
    def transaction(self):
        """Commit on success and roll back on failure or interruption."""
        try:
            yield self
            self.commit()
        except BaseException:
            self.rollback()
            raise

    def rows(
        self, sql: str, params: Iterable[object] | Mapping[str, object] = ()
    ) -> list[dict[str, Any]]:
        try:
            result = self._session.connection().exec_driver_sql(
                sql, tuple(params) if not isinstance(params, Mapping) else params
            )
            if not result.returns_rows:
                return []
            return [dict(row) for row in result.mappings().all()]
        except DBAPIError as error:
            raise _native_error(error) from None

    def row(
        self, sql: str, params: Iterable[object] | Mapping[str, object] = ()
    ) -> dict[str, Any] | None:
        try:
            result = self._session.connection().exec_driver_sql(
                sql, params if isinstance(params, Mapping) else tuple(params)
            )
            if not result.returns_rows:
                return None
            first = result.mappings().first()
            return None if first is None else dict(first)
        except DBAPIError as error:
            raise _native_error(error) from None

    def scalar(
        self, sql: str, params: Iterable[object] = (), default: Any = None
    ) -> Any:
        found = self.row(sql, params)
        if found is None:
            return default
        return next(iter(found.values()))

    def execute(self, sql: str, params: Iterable[object] = ()) -> int:
        try:
            result = self._session.connection().exec_driver_sql(sql, tuple(params))
            return result.rowcount
        except DBAPIError as error:
            self._session.rollback()
            raise _native_error(error) from None

    def execute_many(self, statement: Any, rows: Iterable[Any]) -> None:
        try:
            materialized = list(rows)
            if not materialized:
                return
            connection = self._session.connection()
            if isinstance(statement, str):
                connection.exec_driver_sql(
                    statement, [tuple(row) for row in materialized]
                )
            else:
                self._session.execute(statement, materialized)
        except DBAPIError as error:
            self._session.rollback()
            raise _native_error(error) from None

    def query(self, statement: Any) -> list[dict[str, Any]]:
        try:
            result = self._session.execute(statement)
            return [dict(row) for row in result.mappings().all()]
        except DBAPIError as error:
            raise _native_error(error) from None

    def validated(self, model: type, values: Any) -> dict[str, Any]:
        """Validate mapping/entity values through the model's Pydantic v2 schema."""
        from harness.repository.schemas import validate_record

        return validate_record(model, values)

    def write_model(self, model: type, values: Any) -> None:
        self.write(insert(model), self.validated(model, values))

    def write_models(self, model: type, rows: Iterable[Any]) -> None:
        materialized = list(rows)
        if not materialized:
            return
        self.write_schemas(model, self.validated_many(model, materialized))

    def entities(self, model: type, *criteria: Any) -> list[Any]:
        try:
            return list(self._session.scalars(select(model).where(*criteria)).all())
        except DBAPIError as error:
            raise _native_error(error) from None

    def records(self, model: type, *criteria: Any) -> list[Any]:
        from harness.repository.schemas import schema_for

        schema = schema_for(model)
        return [
            schema.model_validate(entity) for entity in self.entities(model, *criteria)
        ]

    def validated_many(self, model: type, rows: Iterable[Any]) -> list[Any]:
        from harness.repository.schemas import batch_adapter

        return batch_adapter(model).validate_python(rows)

    def write_schemas(self, model: type, schemas: Iterable[Any]) -> None:
        values = [schema.model_dump() for schema in schemas]
        if values:
            self.execute_many(insert(model), values)

    def model_records(self, model: type, statement: Any) -> list[Any]:
        from harness.repository.schemas import schema_for

        try:
            entities = list(self._session.scalars(statement).all())
        except DBAPIError as error:
            raise _native_error(error) from None
        schema = schema_for(model)
        return [schema.model_validate(entity) for entity in entities]

    def write(self, statement: Any, values: Any = None) -> None:
        try:
            if values is not None:
                self._session.execute(statement, values)
            else:
                self._session.execute(statement)
        except DBAPIError as error:
            self._session.rollback()
            raise _native_error(error) from None

    def bulk(self, statement: Any, values: list[Any]) -> None:
        try:
            self._session.execute(
                statement, values, execution_options={"synchronize_session": None}
            )
        except DBAPIError as error:
            self._session.rollback()
            raise _native_error(error) from None
