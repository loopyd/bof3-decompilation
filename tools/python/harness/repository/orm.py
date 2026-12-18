"""Small stdlib SQLite ORM and expression compiler for repository stores."""

from __future__ import annotations

import sqlite3
from typing import Any, Iterable


class SQLType:
    sql = ""


class Text(SQLType):
    sql = "TEXT"


class Integer(SQLType):
    sql = "INTEGER"


class ServerDefault:
    def __init__(self, expression: str) -> None:
        self.expression = expression


def text(expression: str) -> ServerDefault:
    return ServerDefault(expression)


class ForeignKey:
    def __init__(
        self,
        target: str,
        *,
        ondelete: str | None = None,
        deferrable: bool | None = None,
        initially: str | None = None,
    ) -> None:
        self.target = target
        self.ondelete = ondelete
        self.deferrable = deferrable
        self.initially = initially


class ForeignKeyConstraint:
    def __init__(
        self,
        columns: Iterable[str],
        targets: Iterable[str],
        *,
        name: str | None = None,
        ondelete: str | None = None,
        deferrable: bool | None = None,
        initially: str | None = None,
    ) -> None:
        self.columns = list(columns)
        self.targets = list(targets)
        self.name = name
        self.ondelete = ondelete
        self.deferrable = deferrable
        self.initially = initially


class PrimaryKeyConstraint:
    def __init__(self, *columns: str, name: str | None = None) -> None:
        self.columns = list(columns)
        self.name = name


class UniqueConstraint:
    def __init__(self, *columns: str, name: str | None = None) -> None:
        self.columns = list(columns)
        self.name = name


class CheckConstraint:
    def __init__(self, sqltext: str, name: str | None = None) -> None:
        self.sqltext = sqltext
        self.name = name


class Index:
    def __init__(
        self,
        name: str,
        *columns: str,
        unique: bool = False,
        sqlite_where: Any = None,
        **_: Any,
    ) -> None:
        self.name = name
        self.columns = list(columns)
        self.unique = unique
        self.sqlite_where = sqlite_where
        self.table: Table | None = None


class Column:
    def __init__(
        self,
        type_: Any,
        *constraints: Any,
        primary_key: bool = False,
        nullable: bool | None = None,
        unique: bool = False,
        server_default: Any = None,
        default: Any = None,
        **_: Any,
    ) -> None:
        self.type = type_() if isinstance(type_, type) else type_
        self.primary_key = primary_key
        self.nullable = nullable
        self.unique = unique
        self.server_default = server_default
        self.default = default
        self.constraints = list(constraints)
        self.foreign_keys = [
            item for item in constraints if isinstance(item, ForeignKey)
        ]
        self.name = ""
        self.key = ""
        self.table: Table | None = None

    __hash__ = object.__hash__

    def __set_name__(self, owner: type, name: str) -> None:
        self.name = name
        self.key = name

    def __get__(self, instance: Any, owner: type | None = None) -> Any:
        if instance is None:
            return self
        return instance.__dict__.get(self.name)

    def __set__(self, instance: Any, value: Any) -> None:
        instance.__dict__[self.name] = value

    def sql_name(self) -> str:
        if self.table is None:
            return f'"{self.name}"'
        return f'"{self.table.name}"."{self.name}"'

    def expression(self, operator: str, value: Any) -> Expr:
        if isinstance(value, Column):
            return Expr(f"{self.sql_name()} {operator} {value.sql_name()}")
        if value is None:
            if operator == "=":
                return Expr(f"{self.sql_name()} IS NULL")
            if operator == "!=":
                return Expr(f"{self.sql_name()} IS NOT NULL")
        return Expr(f"{self.sql_name()} {operator} ?", [value])

    def __eq__(self, other: Any) -> Expr:
        return self.expression("=", other)

    def __ne__(self, other: Any) -> Expr:
        return self.expression("!=", other)

    def __lt__(self, other: Any) -> Expr:
        return self.expression("<", other)

    def __le__(self, other: Any) -> Expr:
        return self.expression("<=", other)

    def __gt__(self, other: Any) -> Expr:
        return self.expression(">", other)

    def __ge__(self, other: Any) -> Expr:
        return self.expression(">=", other)

    def in_(self, values: Iterable[Any]) -> Expr:
        items = list(values)
        if not items:
            return Expr("0")
        return Expr(
            f"{self.sql_name()} IN ({','.join('?' for _ in items)})",
            items,
        )

    def is_(self, value: Any) -> Expr:
        return Expr(
            f"{self.sql_name()} IS {'NULL' if value is None else '?'}",
            [] if value is None else [value],
        )

    def is_not(self, value: Any) -> Expr:
        return Expr(
            f"{self.sql_name()} IS NOT {'NULL' if value is None else '?'}",
            [] if value is None else [value],
        )

    def like(self, value: Any) -> Expr:
        return Expr(f"{self.sql_name()} LIKE ?", [value])

    def desc(self) -> Order:
        return Order(self, "DESC")

    def asc(self) -> Order:
        return Order(self, "ASC")


class Order:
    def __init__(self, column: Column, direction: str) -> None:
        self.column = column
        self.direction = direction

    def compile(self) -> str:
        return f'"{self.column.name}" {self.direction}'


class Expr:
    def __init__(self, sql: str, params: Iterable[Any] = ()) -> None:
        self.sql = sql
        self.params = list(params)

    def __and__(self, other: "Expr") -> "Expr":
        return Expr(f"({self.sql} AND {other.sql})", [*self.params, *other.params])

    def __or__(self, other: "Expr") -> "Expr":
        return Expr(f"({self.sql} OR {other.sql})", [*self.params, *other.params])

    def __invert__(self) -> "Expr":
        return Expr(f"NOT ({self.sql})", self.params)


def and_(*expressions: Expr) -> Expr:
    result = expressions[0]
    for expression in expressions[1:]:
        result = result & expression
    return result


def or_(*expressions: Expr) -> Expr:
    result = expressions[0]
    for expression in expressions[1:]:
        result = result | expression
    return result


class ColumnCollection:
    def __init__(self, columns: list[Column]) -> None:
        self._columns = columns

    def __iter__(self):
        return iter(self._columns)

    def keys(self) -> list[str]:
        return [column.key for column in self._columns]

    def __getitem__(self, key: str) -> Column:
        for column in self._columns:
            if column.key == key:
                return column
        raise KeyError(key)

    def __len__(self) -> int:
        return len(self._columns)


class Table:
    def __init__(self, name: str, metadata: "MetaData") -> None:
        self.name = name
        self.metadata = metadata
        self._columns: list[Column] = []
        self.constraints: list[Any] = []
        self.indexes: list[Index] = []

    @property
    def columns(self) -> ColumnCollection:
        return ColumnCollection(self._columns)

    def add_column(self, column: Column) -> None:
        column.table = self
        self._columns.append(column)

    def __getitem__(self, key: str) -> Column:
        return self.columns[key]

    @property
    def c(self) -> ColumnCollection:
        return self.columns


class MetaData:
    def __init__(self) -> None:
        self.tables: dict[str, Table] = {}

    def create_all(self, bind: Any) -> None:
        connection = bind if isinstance(bind, sqlite3.Connection) else bind.connection
        for table in self.tables.values():
            connection.execute(self._create_table_sql(table))
            for index in table.indexes:
                unique = "UNIQUE " if index.unique else ""
                columns = ", ".join(f'"{name}"' for name in index.columns)
                sql = f'CREATE {unique}INDEX IF NOT EXISTS "{index.name}" ON "{table.name}" ({columns})'
                if index.sqlite_where is not None:
                    where, params = _compile_expr(index.sqlite_where)
                    sql += f" WHERE {where}"
                # sqlite_where is not used by repository schemas.
                connection.execute(sql)

    @staticmethod
    def _create_table_sql(table: Table) -> str:
        parts: list[str] = []
        primary = [column.name for column in table._columns if column.primary_key]
        for column in table._columns:
            sql_type = getattr(column.type, "sql", "TEXT")
            bits = [f'"{column.name}"', sql_type]
            if column.primary_key and len(primary) == 1:
                bits.append("PRIMARY KEY")
            if not column.nullable:
                bits.append("NOT NULL")
            if column.unique:
                bits.append("UNIQUE")
            if column.server_default is not None:
                value = column.server_default
                text_value = getattr(value, "expression", value)
                bits.append(f"DEFAULT {text_value}")
            for fk in column.foreign_keys:
                target_table, _, target_col = fk.target.partition(".")
                bits.append(f'REFERENCES "{target_table}"("{target_col}")')
                if fk.ondelete:
                    bits.append(f"ON DELETE {fk.ondelete}")
                if fk.deferrable and fk.initially:
                    bits.append(f"DEFERRABLE INITIALLY {fk.initially}")
            parts.append(" ".join(bits))
        if len(primary) > 1:
            parts.append(
                "PRIMARY KEY (" + ", ".join(f'"{name}"' for name in primary) + ")"
            )
        for constraint in table.constraints:
            if isinstance(constraint, PrimaryKeyConstraint) and not primary:
                parts.append(
                    "PRIMARY KEY ("
                    + ", ".join(f'"{name}"' for name in constraint.columns)
                    + ")"
                )
            elif isinstance(constraint, UniqueConstraint):
                parts.append(
                    "UNIQUE ("
                    + ", ".join(f'"{name}"' for name in constraint.columns)
                    + ")"
                )
            elif isinstance(constraint, ForeignKeyConstraint):
                local = ", ".join(f'"{name}"' for name in constraint.columns)
                remote = constraint.targets[0] if len(constraint.targets) == 1 else ""
                rtable, _, rcol = remote.partition(".")
                extra = (
                    f" ON DELETE {constraint.ondelete}" if constraint.ondelete else ""
                )
                parts.append(
                    f'FOREIGN KEY ({local}) REFERENCES "{rtable}"("{rcol}"){extra}'
                )
            elif isinstance(constraint, CheckConstraint):
                parts.append(f"CHECK ({constraint.sqltext})")
        return f'CREATE TABLE IF NOT EXISTS "{table.name}" (' + ", ".join(parts) + ")"


class DoesNotExist:
    pass


class DeclarativeBase:
    metadata: MetaData

    def __init_subclass__(cls, **kwargs: Any) -> None:
        super().__init_subclass__(**kwargs)
        if not any(hasattr(base, "metadata") for base in cls.__bases__):
            cls.metadata = MetaData()
        else:
            for base in cls.__bases__:
                if hasattr(base, "metadata"):
                    cls.metadata = base.metadata
                    break
        tablename = cls.__dict__.get("__tablename__")
        if tablename:
            table = Table(str(tablename), cls.metadata)
            cls.__table__ = table
            cls.metadata.tables[str(tablename)] = table
            annotations = cls.__dict__.get("__annotations__", {})
            for name, value in list(cls.__dict__.items()):
                if isinstance(value, Column):
                    value.__set_name__(cls, name)
                    if value.nullable is None:
                        annotation = str(annotations.get(name, ""))
                        value.nullable = (
                            "None" in annotation or "Optional" in annotation
                        )
                    table.add_column(value)
            args = cls.__dict__.get("__table_args__", ())
            if not isinstance(args, tuple):
                args = (args,)
            for item in args:
                if isinstance(item, dict):
                    continue
                if isinstance(item, Index):
                    item.table = table
                    table.indexes.append(item)
                elif isinstance(
                    item,
                    (
                        PrimaryKeyConstraint,
                        UniqueConstraint,
                        ForeignKeyConstraint,
                        CheckConstraint,
                    ),
                ):
                    table.constraints.append(item)

    def __init__(self, **kwargs: Any) -> None:
        for column in self.__table__.columns:
            setattr(self, column.key, kwargs.get(column.key))

    def __repr__(self) -> str:
        fields = ", ".join(
            f"{column.key}={getattr(self, column.key)!r}"
            for column in self.__table__.columns
        )
        return f"{type(self).__name__}({fields})"


Mapped = Any


def mapped_column(
    type_: Any,
    *constraints: Any,
    primary_key: bool = False,
    nullable: bool | None = None,
    unique: bool = False,
    server_default: Any = None,
    default: Any = None,
    **kwargs: Any,
) -> Column:
    return Column(
        type_,
        *constraints,
        primary_key=primary_key,
        nullable=nullable,
        unique=unique,
        server_default=server_default,
        default=default,
        **kwargs,
    )


class Select:
    def __init__(self, entities: tuple[Any, ...]) -> None:
        self.entities = entities
        self.criteria: list[Expr] = []
        self.order: list[Order | Column] = []
        self.limit_value: int | None = None
        self.distinct_flag = False
        self.joins: list[tuple[Table, Expr]] = []

    def join(self, model: type, on_clause: Expr) -> "Select":
        clone = self._clone()
        table = (
            model.__table__
            if isinstance(model, type) and hasattr(model, "__table__")
            else model
        )
        clone.joins.append((table, on_clause))
        return clone

    def where(self, *criteria: Expr) -> "Select":
        clone = self._clone()
        clone.criteria.extend(criteria)
        return clone

    def order_by(self, *columns: Any) -> "Select":
        clone = self._clone()
        clone.order.extend(columns)
        return clone

    def limit(self, value: int) -> "Select":
        clone = self._clone()
        clone.limit_value = value
        return clone

    def distinct(self) -> "Select":
        clone = self._clone()
        clone.distinct_flag = True
        return clone

    def _clone(self) -> "Select":
        clone = Select(self.entities)
        clone.criteria = list(self.criteria)
        clone.order = list(self.order)
        clone.limit_value = self.limit_value
        clone.distinct_flag = self.distinct_flag
        clone.joins = list(self.joins)
        return clone


class Excluded:
    def __getattr__(self, name: str) -> Expr:
        return Expr(f'excluded."{name}"')


class Insert:
    def __init__(self, table: Table) -> None:
        self.table = table
        self.values_map: dict[str, Any] | None = None
        self.conflict: str | None = None
        self.conflict_columns: list[str] = []
        self.conflict_updates: dict[str, Any] = {}

    @property
    def excluded(self) -> Excluded:
        return Excluded()

    def values(self, **kwargs: Any) -> "Insert":
        clone = Insert(self.table)
        clone.values_map = dict(kwargs)
        return clone

    def on_conflict_do_nothing(self) -> "Insert":
        clone = Insert(self.table)
        clone.values_map = self.values_map
        clone.conflict = "nothing"
        return clone

    def on_conflict_do_update(
        self,
        *,
        index_elements: Iterable[Any] | None = None,
        set_: dict[str, Any] | None = None,
    ) -> "Insert":
        clone = Insert(self.table)
        clone.values_map = self.values_map
        clone.conflict = "update"
        clone.conflict_columns = [
            item.name if isinstance(item, Column) else str(item)
            for item in (index_elements or [])
        ]
        clone.conflict_updates = dict(set_ or {})
        return clone


class Update:
    def __init__(self, table: Table) -> None:
        self.table = table
        self.criteria: list[Expr] = []
        self.values_map: dict[str, Any] = {}

    def where(self, *criteria: Expr) -> "Update":
        clone = Update(self.table)
        clone.criteria = list(self.criteria) + list(criteria)
        clone.values_map = dict(self.values_map)
        return clone

    def values(self, **kwargs: Any) -> "Update":
        clone = Update(self.table)
        clone.criteria = list(self.criteria)
        clone.values_map = {**self.values_map, **kwargs}
        return clone


class Delete:
    def __init__(self, table: Table) -> None:
        self.table = table
        self.criteria: list[Expr] = []

    def where(self, *criteria: Expr) -> "Delete":
        clone = Delete(self.table)
        clone.criteria = list(self.criteria) + list(criteria)
        return clone


def select(*entities: Any) -> Select:
    return Select(entities)


def insert(model: type) -> Insert:
    return Insert(model.__table__)


sqlite_insert = insert


def update(model: type) -> Update:
    return Update(model.__table__)


def delete(model: type) -> Delete:
    return Delete(model.__table__)


def _compile_expr(expression: Expr) -> tuple[str, list[Any]]:
    return expression.sql, list(expression.params)


def _table_for_entities(entities: tuple[Any, ...]) -> Table:
    for entity in entities:
        if isinstance(entity, Column):
            assert entity.table is not None
            return entity.table
        if isinstance(entity, type) and hasattr(entity, "__table__"):
            return entity.__table__
    raise ValueError("select requires repository columns or model")


def compile_select(statement: Select) -> tuple[str, list[Any]]:
    table = _table_for_entities(statement.entities)
    fields: list[str] = []
    for entity in statement.entities:
        if isinstance(entity, type) and hasattr(entity, "__table__"):
            fields.extend(
                f'"{table.name}"."{column.name}" AS "{column.key}"'
                for column in table.columns
            )
        elif isinstance(entity, Column):
            fields.append(f'"{table.name}"."{entity.name}" AS "{entity.key}"')
        else:
            raise ValueError(f"unsupported select entity: {entity!r}")
    sql = (
        f"SELECT {'DISTINCT ' if statement.distinct_flag else ''}"
        + ", ".join(fields)
        + f' FROM "{table.name}"'
    )
    params: list[Any] = []
    for join_table, on_clause in statement.joins:
        on_sql, on_params = _compile_expr(on_clause)
        sql += f' JOIN "{join_table.name}" ON {on_sql}'
        params.extend(on_params)
    if statement.criteria:
        parts = []
        for expr in statement.criteria:
            part, expr_params = _compile_expr(expr)
            parts.append(part)
            params.extend(expr_params)
        sql += " WHERE " + " AND ".join(parts)
    if statement.order:
        orders = []
        for item in statement.order:
            if isinstance(item, Column):
                orders.append(item.sql_name())
            else:
                orders.append(item.compile())
        sql += " ORDER BY " + ", ".join(orders)
    if statement.limit_value is not None:
        sql += " LIMIT ?"
        params.append(statement.limit_value)
    return sql, params


def compile_insert(
    statement: Insert, values: Any = None
) -> tuple[str, list[Any] | list[tuple]]:
    table = statement.table
    if isinstance(values, dict):
        rows: Any = [values]
    elif values is None:
        rows = [statement.values_map or {}]
    else:
        rows = list(values)
    if not rows:
        raise ValueError("insert requires at least one row")
    columns = (
        list(statement.values_map.keys())
        if statement.values_map
        else list(rows[0].keys())
    )
    placeholders = ", ".join("?" for _ in columns)
    sql = (
        f'INSERT INTO "{table.name}" ('
        + ", ".join(f'"{name}"' for name in columns)
        + f") VALUES ({placeholders})"
    )
    update_params: list[Any] = []
    if statement.conflict == "nothing":
        sql += " ON CONFLICT DO NOTHING"
    elif statement.conflict == "update":
        if statement.conflict_columns:
            conflict = (
                "("
                + ", ".join(f'"{name}"' for name in statement.conflict_columns)
                + ")"
            )
        else:
            conflict = ""
        updates = []
        for key, value in statement.conflict_updates.items():
            if isinstance(value, Expr):
                updates.append(f'"{key}" = {value.sql}')
                update_params.extend(value.params)
            elif isinstance(value, Column):
                updates.append(f'"{key}" = "{value.name}"')
            else:
                updates.append(f'"{key}" = ?')
                update_params.append(value)
        sql += f" ON CONFLICT {conflict} DO UPDATE SET " + ", ".join(updates)
    params = [
        [row.get(column) for column in columns] + list(update_params) for row in rows
    ]
    return sql, params


def compile_update(statement: Update) -> tuple[str, list[Any]]:
    parts = []
    params: list[Any] = []
    for key, value in statement.values_map.items():
        if isinstance(value, Expr):
            parts.append(f'"{key}" = {value.sql}')
        elif isinstance(value, Column):
            parts.append(f'"{key}" = "{value.name}"')
        else:
            parts.append(f'"{key}" = ?')
            params.append(value)
    for key, value in statement.values_map.items():
        if isinstance(value, Expr):
            params.extend(value.params)
    sql = f'UPDATE "{statement.table.name}" SET ' + ", ".join(parts)
    if statement.criteria:
        clauses = []
        for expr in statement.criteria:
            clauses.append(expr.sql)
            params.extend(expr.params)
        sql += " WHERE " + " AND ".join(clauses)
    return sql, params


def compile_delete(statement: Delete) -> tuple[str, list[Any]]:
    sql = f'DELETE FROM "{statement.table.name}"'
    params: list[Any] = []
    if statement.criteria:
        clauses = []
        for expr in statement.criteria:
            clauses.append(expr.sql)
            params.extend(expr.params)
        sql += " WHERE " + " AND ".join(clauses)
    return sql, params
