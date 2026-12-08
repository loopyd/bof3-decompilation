"""Finite pre-edit byte capture for the paths in a naming dry run."""

from __future__ import annotations

import hashlib
from pathlib import Path
import stat


def preview_identity(report: dict) -> dict:
    """Describe the identities and finite write plan bound by a naming apply."""
    fields = (
        "operation",
        "action",
        "scope",
        "address",
        "source",
        "owned_aliases",
        "alias_consumers",
        "new",
        "edits",
        "renames",
        "foreign",
        "refused_foreign",
        "inserts",
        "refusals",
        "shared_with",
    )
    identity = {key: report[key] for key in fields if key in report}
    for key in ("members", "records"):
        if key in report:
            identity[key] = [preview_identity(row) for row in report[key]]
    return identity


def planned_paths(report: dict) -> set[str]:
    """Return the finite edit and rename path set, including grouped members."""
    paths = set()
    pending = [report]
    while pending:
        row = pending.pop()
        pending.extend(row.get("members", ()))
        pending.extend(row.get("records", ()))
        paths.update(item["file"] for item in row.get("edits", ()))
        for move in row.get("renames", ()):
            paths.update((move["from"], move["to"]))
    return paths


def capture_pre(root: Path, directory: Path, report: dict) -> dict:
    """Save planned bytes once without copying or recording permission bits."""
    root = root.resolve()
    destination = directory if directory.is_absolute() else root / directory
    destination = destination.resolve()
    if not destination.is_relative_to(root / "out"):
        raise ValueError("naming PRE capture must be under repository out/")
    if not report.get("passed") or report.get("applied"):
        raise ValueError("naming PRE capture requires a successful unapplied plan")
    captured = []
    # Validate the entire finite set before creating evidence files.
    for relative in sorted(planned_paths(report)):
        path = root / relative
        if Path(relative).is_absolute() or not path.resolve().is_relative_to(root):
            raise ValueError(f"naming PRE path leaves repository: {relative}")
        if path.is_symlink():
            raise ValueError(f"naming PRE path is a symlink: {relative}")
        if not path.exists():
            captured.append((relative, None, None))
            continue
        identity = path.stat()
        if not stat.S_ISREG(identity.st_mode) or identity.st_nlink != 1:
            raise ValueError(
                f"naming PRE path is not a single regular file: {relative}"
            )
        data = path.read_bytes()
        after = path.stat()
        if (
            identity.st_ino,
            identity.st_dev,
            identity.st_size,
            identity.st_mtime_ns,
        ) != (after.st_ino, after.st_dev, after.st_size, after.st_mtime_ns):
            raise ValueError(f"naming PRE path changed during capture: {relative}")
        captured.append((relative, data, identity))
    destination.mkdir(parents=True, exist_ok=False)
    records = []
    for index, (relative, data, identity) in enumerate(captured):
        row = {"path": relative, "exists": data is not None}
        if data is not None:
            copy = destination / f"{index:04d}.bin"
            with copy.open("xb") as stream:
                stream.write(data)
            digest = hashlib.sha256(data).hexdigest()
            if hashlib.sha256(copy.read_bytes()).hexdigest() != digest:
                raise ValueError(f"naming PRE copy does not match: {relative}")
            row.update(
                bytes=len(data),
                sha256=digest,
                copy=copy.relative_to(root).as_posix(),
                inode=identity.st_ino,
                device=identity.st_dev,
                nlink=identity.st_nlink,
                is_symlink=False,
            )
        records.append(row)
    return {"directory": destination.relative_to(root).as_posix(), "files": records}


def verify_pre(root: Path, capture: dict, report: dict) -> None:
    """Refuse incomplete, changed or damaged captured inputs before an apply."""
    paths = [row["path"] for row in capture["files"]]
    if len(paths) != len(set(paths)) or set(paths) != planned_paths(report):
        raise ValueError("naming PRE paths do not match the preview plan")
    root = root.resolve()
    for row in capture["files"]:
        path = root / row["path"]
        if not path.resolve().is_relative_to(root) or path.is_symlink():
            raise ValueError(f"naming PRE path is unsafe: {row['path']}")
        if not row["exists"]:
            if path.exists():
                raise ValueError(f"naming PRE destination now exists: {row['path']}")
            continue
        copy = root / row["copy"]
        if not copy.resolve().is_relative_to(root / "out") or copy.is_symlink():
            raise ValueError("naming PRE copy is outside evidence storage")
        identity = path.stat()
        if not stat.S_ISREG(identity.st_mode) or identity.st_nlink != 1:
            raise ValueError(
                f"naming PRE path is not a single regular file: {row['path']}"
            )
        if (identity.st_ino, identity.st_dev) != (row["inode"], row["device"]):
            raise ValueError(f"naming PRE identity changed: {row['path']}")
        if any(
            hashlib.sha256(item.read_bytes()).hexdigest() != row["sha256"]
            for item in (path, copy)
        ):
            raise ValueError(f"naming PRE content changed: {row['path']}")
