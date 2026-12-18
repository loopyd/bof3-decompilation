"""Validated Rizin snapshot loading for the derived reverse index."""

from pathlib import Path

from ..common.io import file_sha256
from .project import prepare_target
from .snapshot import read_snapshot, snapshot_path, validate_snapshot_identity


def snapshot_for(
    root: Path,
    target: str,
    binary: Path,
    *,
    manifest=None,
    manifests=None,
    binary_sha256: str | None = None,
    layout=None,
    read_file=None,
    files=None,
):
    path = snapshot_path(root, target)
    if files is not None:
        if read_file is not None:
            raise ValueError("snapshot accepts only one captured reader")
        files.canonical(path)
        read_file = files.read
    else:
        try:
            resolved = path.resolve(strict=True)
        except OSError as error:
            raise ValueError(
                f"missing Rizin snapshot: {path.relative_to(root)}"
            ) from error
        if not resolved.is_relative_to(root.resolve()) or not resolved.is_file():
            raise ValueError(f"unowned Rizin snapshot: {path.relative_to(root)}")
    snapshot = (
        read_snapshot(path)
        if read_file is None
        else read_snapshot(path, read_file=read_file)
    )
    errors = validate_snapshot_identity(snapshot)
    if errors:
        raise ValueError(
            f"invalid Rizin snapshot {path.relative_to(root)}: {'; '.join(errors)}"
        )
    if snapshot.target != target:
        raise ValueError(f"stale Rizin snapshot target: {path.relative_to(root)}")
    if snapshot.engine.get("name") != "rizin":
        raise ValueError(
            f"snapshot was not produced by Rizin: {path.relative_to(root)}"
        )
    if snapshot.inputs.get("binary_sha256") != (
        binary_sha256
        if binary_sha256 is not None
        else (file_sha256(binary) if files is None else files.digest(binary))
    ):
        raise ValueError(f"stale Rizin snapshot bytes: {path.relative_to(root)}")
    if (
        snapshot.inputs.get("replay_sha256")
        != prepare_target(
            root,
            target,
            manifest=manifest,
            manifests=manifests,
            layout=layout,
            files=files,
        ).replay_sha256
    ):
        raise ValueError(f"stale Rizin snapshot recipe: {path.relative_to(root)}")
    return path, snapshot
