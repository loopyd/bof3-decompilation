"""Open the shared reverse store and publish validated analysis generations."""

from contextlib import closing
import os
from pathlib import Path
import sqlite3
import stat

from harness.common.directory import open_parent_chain, verify_parent_chain
from .paths import REVERSE_INDEX_RELATIVE, reverse_index_path


def open_store(root: Path, *, read_only: bool = False) -> sqlite3.Connection:
    descriptors, leaf = open_parent_chain(
        root, REVERSE_INDEX_RELATIVE, create=not read_only
    )
    parent = descriptors[-1]
    existing = None
    try:
        for suffix in ("", "-journal", "-wal", "-shm"):
            try:
                info = os.stat(leaf + suffix, dir_fd=parent, follow_symlinks=False)
            except FileNotFoundError:
                if suffix or not read_only:
                    continue
                raise
            if not suffix:
                existing = info
            if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
                raise ValueError("unsafe reverse database or sidecar")
        path = reverse_index_path(root).absolute()
        mode = "ro" if read_only else "rwc"
        connection = sqlite3.connect(
            f"{path.as_uri()}?mode={mode}", uri=True, timeout=30
        )
        try:
            verify_parent_chain(root, REVERSE_INDEX_RELATIVE, descriptors)
            current = path.lstat()
            if (
                not stat.S_ISREG(current.st_mode)
                or current.st_nlink != 1
                or (existing and not os.path.samestat(current, existing))
            ):
                raise ValueError("unsafe reverse database")
            connection.execute("PRAGMA trusted_schema=OFF")
            connection.execute("PRAGMA foreign_keys=ON")
            if read_only:
                connection.execute("PRAGMA query_only=ON")
            return connection
        except BaseException:
            connection.close()
            raise
    finally:
        for descriptor in reversed(descriptors):
            os.close(descriptor)


def publish_analysis(root: Path, candidate: Path) -> None:
    from .schema import required_schema, BASE_SCHEMA, TYPE_SCHEMA, MACRO_SCHEMA

    tables = required_schema()
    with closing(open_store(root)) as connection:
        connection.execute(
            "ATTACH DATABASE ? AS candidate",
            (candidate.absolute().as_uri() + "?mode=ro",),
        )
        connection.execute("PRAGMA foreign_keys=OFF")
        with connection:
            connection.execute("BEGIN IMMEDIATE")
            for table in tables:
                connection.execute(f'DROP TABLE IF EXISTS main."{table}"')
            statement = ""
            for line in (BASE_SCHEMA + TYPE_SCHEMA + MACRO_SCHEMA).splitlines(
                keepends=True
            ):
                statement += line
                if sqlite3.complete_statement(statement):
                    connection.execute(statement)
                    statement = ""
            if statement.strip():
                raise ValueError("incomplete analysis schema")
            for table in tables:
                connection.execute(
                    f'INSERT INTO main."{table}" SELECT * FROM candidate."{table}"'
                )
            if connection.execute("PRAGMA main.foreign_key_check").fetchone():
                raise ValueError("reverse database foreign key mismatch")
