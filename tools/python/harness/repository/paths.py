"""Canonical repository-managed SQLite storage locations."""

from __future__ import annotations

from pathlib import Path


def _root(root: Path) -> Path:
    if not isinstance(root, Path):
        raise TypeError("repository root must be a pathlib.Path")
    return root


REVERSE_INDEX_RELATIVE = "out/index/reverse.sqlite"
STATUS_CACHE_RELATIVE = "out/matching/status-cache.sqlite"
RENAME_RECEIPTS_RELATIVE = "out/naming/rename-receipts.sqlite"


def reverse_index_path(root: Path) -> Path:
    return _root(root) / REVERSE_INDEX_RELATIVE


def status_cache_path(root: Path) -> Path:
    return _root(root) / STATUS_CACHE_RELATIVE


def rename_receipts_path(root: Path) -> Path:
    return _root(root) / RENAME_RECEIPTS_RELATIVE
