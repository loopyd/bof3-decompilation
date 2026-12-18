"""Shared stdlib SQLite repository core for harness stores."""

from __future__ import annotations

import sqlite3
from pathlib import Path
from typing import Any, Iterable, Mapping

from harness.repository.orm import (
    Delete,
    Insert,
    Select,
    Update,
    compile_delete,
    compile_insert,
    compile_select,
    compile_update,
)


class SqliteRepository:
    """Own one SQLite connection shared by repository stores."""

    def __init__(
        self,
        connection: sqlite3.Connection,
        *,
        root: Path | None = None,
        owned: bool = True,
        read_only: bool = False,
    ) -> None:
        self.connection = connection
        self.root = root
        self.read_only = read_only
        self._owned = owned
        self.statements: list[str] = []
        if read_only:
            connection.execute("PRAGMA query_only = ON")

    @classmethod
    def from_sqlite(
        cls,
        connection: sqlite3.Connection,
        *,
        root: Path | None = None,
        owned: bool = False,
        read_only: bool = False,
    ) -> "SqliteRepository":
        if connection.in_transaction:
            connection.commit()
        return cls(connection, root=root, owned=owned, read_only=read_only)

    def commit(self) -> None:
        self.connection.commit()

    def rollback(self) -> None:
        self.connection.rollback()

    def close(self) -> None:
        if self._owned:
            self.connection.close()

    def __enter__(self) -> "SqliteRepository":
        return self

    def __exit__(self, *_exc: object) -> None:
        self.close()

    @staticmethod
    def _dict_rows(cursor: sqlite3.Cursor) -> list[dict[str, Any]]:
        keys = [column[0] for column in cursor.description or ()]
        rows = cursor.fetchall()
        return [
            dict(row) if isinstance(row, sqlite3.Row) else dict(zip(keys, row))
            for row in rows
        ]

    def rows(
        self, sql: str, params: Iterable[object] | Mapping[str, object] = ()
    ) -> list[dict[str, Any]]:
        try:
            self.statements.append(sql)
            cursor = self.connection.execute(
                sql, tuple(params) if not isinstance(params, Mapping) else params
            )
            return self._dict_rows(cursor) if cursor.description else []
        except sqlite3.Error:
            raise

    def row(self, sql: str, params: Iterable[object] = ()) -> dict[str, Any] | None:
        found = self.rows(sql, params)
        return found[0] if found else None

    def scalar(
        self, sql: Any, params: Iterable[object] = (), default: Any = None
    ) -> Any:
        if isinstance(sql, Select):
            rows = self.query(sql)
            if not rows:
                return default
            return next(iter(rows[0].values()))
        found = self.row(sql, params)
        if found is None:
            return default
        return next(iter(found.values()))

    def execute(self, sql: Any, params: Iterable[object] = ()) -> int:
        try:
            if isinstance(sql, (Insert, Update, Delete)):
                return self._write_statement(sql, params if params else None)
            self.statements.append(sql)
            cursor = self.connection.execute(sql, tuple(params))
            return cursor.rowcount
        except sqlite3.Error:
            self.connection.rollback()
            raise

    def execute_many(self, sql: str, rows: Iterable[tuple]) -> None:
        try:
            self.statements.append(sql)
            self.connection.executemany(sql, [tuple(row) for row in rows])
        except sqlite3.Error:
            self.connection.rollback()
            raise

    def query(self, statement: Any) -> list[dict[str, Any]]:
        if isinstance(statement, Select):
            sql, params = compile_select(statement)
            return self.rows(sql, params)
        if isinstance(statement, str):
            return self.rows(statement)
        raise TypeError(f"unsupported query statement: {type(statement).__name__}")

    def validated(self, model: type, values: Any) -> dict[str, Any]:
        from harness.repository.schemas import validate_record

        return validate_record(model, values)

    def write_model(self, model: type, values: Any) -> None:
        self.write(Insert(model.__table__), self.validated(model, values))

    def write_models(self, model: type, rows: Iterable[Any]) -> None:
        materialized = list(rows)
        if not materialized:
            return
        self.write_schemas(model, self.validated_many(model, materialized))

    def entities(self, model: type, *criteria: Any) -> list[Any]:
        statement = compile_select(Select((model,)).where(*criteria))
        sql, params = statement
        rows = self.rows(sql, params)
        return [model(**row) for row in rows]

    def records(self, model: type, *criteria: Any) -> list[Any]:
        from harness.repository.schemas import schema_for

        schema = schema_for(model)
        return [
            schema.model_validate(entity) for entity in self.entities(model, *criteria)
        ]

    def validated_many(self, model: type, rows: Iterable[Any]) -> list[Any]:
        from pydantic import TypeAdapter
        from harness.repository.schemas import schema_for

        schema = schema_for(model)
        return TypeAdapter(list[schema]).validate_python(list(rows))

    def write_schemas(self, model: type, schemas: Iterable[Any]) -> None:
        values = [schema.model_dump() for schema in schemas]
        if values:
            self.write(Insert(model.__table__), values)

    def model_records(self, model: type, statement: Any) -> list[Any]:
        from harness.repository.schemas import schema_for

        if not isinstance(statement, Select):
            raise TypeError("model queries require a select statement")
        sql, params = compile_select(statement)
        rows = self.rows(sql, params)
        schema = schema_for(model)
        return [schema.model_validate(row) for row in rows]

    def _write_statement(self, statement: Any, values: Any = None) -> int:
        if isinstance(statement, Insert):
            sql, rows = compile_insert(statement, values)
            self.statements.append(sql)
            if isinstance(values, list):
                self.connection.executemany(sql, rows)
                return 0
            self.connection.execute(sql, rows[0])
            return 0
        if isinstance(statement, Update):
            sql, params = compile_update(statement)
            self.statements.append(sql)
            return self.connection.execute(sql, params).rowcount
        if isinstance(statement, Delete):
            sql, params = compile_delete(statement)
            self.statements.append(sql)
            return self.connection.execute(sql, params).rowcount
        raise TypeError(f"unsupported write statement: {type(statement).__name__}")

    def write(self, statement: Any, values: Any = None) -> None:
        try:
            self._write_statement(statement, values)
        except sqlite3.Error:
            self.connection.rollback()
            raise
