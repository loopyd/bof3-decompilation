"""Stdlib-only read access for agent-context bootstrap paths."""

from __future__ import annotations

import sqlite3
from pathlib import Path


def read_unlabeled_references(
    path: Path, function_id: str, target: str, *, limit: int = 8
) -> tuple[list[int], list[tuple[int, int]]]:
    """Return unlabeled reference addresses and hottest gaps from a read-only index."""
    if not isinstance(path, Path):
        raise TypeError("index path must be a pathlib.Path")
    if not path.is_file():
        raise FileNotFoundError(f"reverse index is missing: {path}")
    if type(limit) is not int or limit < 1:
        raise ValueError("reference limit must be a positive integer")
    if not isinstance(function_id, str) or not function_id:
        raise ValueError("function_id must be a nonempty string")
    if not isinstance(target, str) or not target:
        raise ValueError("target must be a nonempty string")
    connection = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    try:
        own = [
            int(row[0])
            for row in connection.execute(
                "SELECT address FROM data_references "
                "WHERE function_id = ? AND symbol IS NULL ORDER BY address",
                (function_id,),
            )
        ]
        hot = [
            (int(row[0]), int(row[1]))
            for row in connection.execute(
                "SELECT address, COUNT(*) FROM data_references "
                "WHERE target_id = ? AND symbol IS NULL "
                "GROUP BY address ORDER BY 2 DESC LIMIT ?",
                (target, limit),
            )
        ]
    finally:
        connection.close()
    return own, hot
