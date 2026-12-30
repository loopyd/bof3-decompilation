"""Canonical repository-managed SQLite storage locations."""

from __future__ import annotations

from pathlib import Path


def _root(root: Path) -> Path:
    if not isinstance(root, Path):
        raise TypeError("repository root must be a pathlib.Path")
    return root


REVERSE_INDEX_RELATIVE = "out/index/reverse.sqlite"


def reverse_index_path(root: Path) -> Path:
    return _root(root) / REVERSE_INDEX_RELATIVE
