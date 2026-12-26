"""Atomic derived reverse index; never authority for binary layout or names."""

from __future__ import annotations

from pathlib import Path
from typing import TYPE_CHECKING, Mapping, Sequence

from ..domain.manifests import load_target_manifests
from ..domain.manifests import TargetManifest
from ..repository.paths import reverse_index_path
from ..repository.validation import validate_index
from .coordination import analysis_reader

if TYPE_CHECKING:
    from ..repository.reverse_index import ReverseIndexRepository

SCHEMA_VERSION = "bof3.reverse-index/v21"


def index_path(root: Path) -> Path:
    return reverse_index_path(root)


def rebuild(root: Path) -> Path:
    from .index_build import rebuild as build

    return build(root)


def connect(
    root: Path,
    *,
    manifests: Mapping[str, TargetManifest] | None = None,
    shared: bool = False,
    allow_stale: bool = False,
    retain_macro_layout: bool = False,
    targets: Sequence[str] | None = None,
) -> ReverseIndexRepository:
    # Read-only ranking queries only need the cached index. Skipping the
    # every-target snapshot revalidation keeps candidate ranking usable
    # while sibling lanes' writes have invalidated snapshots; callers must
    # still verify candidates live before acceptance.
    from ..repository.reverse_index import open_index_repository

    with analysis_reader(root):
        return open_index_repository(
            index_path(root),
            root,
            shared=shared,
            allow_stale=allow_stale,
            retain_macro_layout=retain_macro_layout,
            manifests=manifests,
            targets=targets,
            manifest_loader=load_target_manifests,
        )


def connect_status(
    root: Path, *, targets: Sequence[str] | None = None
) -> ReverseIndexRepository:
    """Open an index with lightweight validation equivalent for status facts."""
    from ..repository.reverse_index import open_index_repository

    with analysis_reader(root):
        return open_index_repository(
            index_path(root),
            root,
            targets=targets,
            validate_status=True,
        )


__all__ = [
    "connect",
    "connect_status",
    "index_path",
    "rebuild",
    "validate_index",
]
