"""Compose a foreign transaction from common PRE offsets before native verification."""

from __future__ import annotations

from collections.abc import Callable
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path

from harness.common.inputs import relative
from harness.common.files import (
    publish_verified_bytes,
    preflight_existing_replacements,
    read_file,
    restore_quarantined,
    safe_unlink,
)
from harness.common.lease import require_writer
from harness.common.paths import leaf_stat
from harness.common.quarantine import reserve_quarantine


@dataclass(frozen=True, slots=True)
class Replacement(HarnessRecord):
    path: str
    start: int
    end: int
    original: bytes
    replacement: bytes


@dataclass(frozen=True, slots=True)
class CombinedEdit(HarnessRecord):
    before: dict[str, bytes | None]
    after: dict[str, bytes | None]
    moves: dict[str, str]
    replacements: tuple[Replacement, ...]


def load_planned_manifests(root, planned, read):
    """Validate POST manifest claims against the same bytes used for binding reads."""
    from harness.domain.manifests import load_target_manifests

    def post(name):
        return planned.after[name] if name in planned.after else read(name)

    return load_target_manifests(root, read_manifest=post, read_claim=post), post


def compose_edits(
    before: dict[str, bytes | None],
    replacements: list[Replacement],
    moves: list[tuple[str, str]],
) -> CombinedEdit:
    """Apply non-overlapping replacements to the same pinned byte generation."""
    names = {row.path for row in replacements} | {
        name for pair in moves for name in pair
    }
    for name in names:
        relative(name)
        if name not in before:
            raise ValueError(f"combined edit has no captured PRE input: {name}")
    sources, destinations = {name for name, _ in moves}, {name for _, name in moves}
    if (
        len(sources) != len(moves)
        or len(destinations) != len(moves)
        or sources & destinations
        or any(before[name] is None for name in sources)
        or any(before[name] is not None for name in destinations)
    ):
        raise ValueError("combined rename has conflicting or occupied move paths")
    if any(Path(src).parent != Path(dst).parent for src, dst in moves):
        raise ValueError("combined rename moves must keep the owning directory")

    by_path: dict[str, list[Replacement]] = {}
    for row in replacements:
        by_path.setdefault(row.path, []).append(row)
    after = {name: before[name] for name in sorted(names)}
    for name, rows in by_path.items():
        data = before[name]
        if data is None:
            raise ValueError(f"cannot replace bytes in an absent source: {name}")
        last = 0
        appended = False
        parts = []
        for row in sorted(rows, key=lambda row: (row.start, row.end)):
            if (
                not last <= row.start <= row.end <= len(data)
                or (row.start == row.end and (row.start != len(data) or appended))
                or data[row.start : row.end] != row.original
            ):
                raise ValueError(
                    f"combined rename has overlapping or stale spans: {name}"
                )
            parts.extend((data[last : row.start], row.replacement))
            appended |= row.start == row.end
            last = row.end
        parts.append(data[last:])
        after[name] = b"".join(parts)
    for src, dst in moves:
        after[dst], after[src] = after[src], None
    return CombinedEdit(
        {name: before[name] for name in after}, after, dict(moves), tuple(replacements)
    )


def publish_combined(
    root: Path,
    plan: CombinedEdit,
    *,
    verify_current: Callable[[], None],
    verify_final: Callable[[], None],
) -> None:
    """Publish exact bytes or restore the captured inodes on a failed write/check.

    The caller holds the writer lease and supplies the proof's freshness check.
    An uncertain path is retained for recovery rather than replaced blindly.
    """
    require_writer(root)
    if plan.before.keys() != plan.after.keys():
        raise ValueError("combined publication requires paired PRE and POST paths")
    changed = {name for name, data in plan.after.items() if data != plan.before[name]}
    preflight_existing_replacements(root, changed)
    identities = {}
    for name in sorted(changed):
        current = read_file(root, name, missing_ok=True, max_bytes=64 << 20)
        status = leaf_stat(root, name)
        if (
            current != plan.before[name]
            or (status is None) != (current is None)
            or (status is not None and status.st_nlink != 1)
        ):
            raise ValueError(f"combined publication PRE changed: {name}")
        identities[name] = (
            (status.st_dev, status.st_ino) if status is not None else None
        )
    verify_current()
    displaced, published, uncertain = {}, {}, []
    try:
        for name in sorted(changed):
            previous, data = plan.before[name], plan.after[name]
            if previous is not None:
                quarantine = reserve_quarantine(name)
                try:
                    safe_unlink(
                        root,
                        name,
                        expected=previous,
                        expected_identity=identities[name],
                        quarantine=quarantine,
                    )
                except (OSError, RuntimeError, ValueError):
                    retained = leaf_stat(root, quarantine)
                    if (
                        retained is not None
                        and (retained.st_dev, retained.st_ino) == identities[name]
                    ):
                        displaced[name] = quarantine
                    raise
                displaced[name] = quarantine
            if data is not None:
                try:
                    _, published[name] = publish_verified_bytes(
                        root, name, data, expected=None, exclusive=True
                    )
                except (OSError, RuntimeError, ValueError) as publication_error:
                    # Without a confirmed inode, don't remove a possible unrelated name.
                    if leaf_stat(root, name) is not None:
                        uncertain.append(f"{name}: {publication_error}")
                    raise
                status = leaf_stat(root, name)
                if status is None or (status.st_dev, status.st_ino) != published[name]:
                    uncertain.append(f"{name}: published inode changed")
                    raise ValueError(f"published inode changed: {name}")
        verify_final()
        for name in sorted(changed):
            if (
                read_file(root, name, missing_ok=True, max_bytes=64 << 20)
                != plan.after[name]
            ):
                raise ValueError(f"combined publication POST changed: {name}")
            if name in published:
                status = leaf_stat(root, name)
                if (
                    status is None
                    or (status.st_dev, status.st_ino) != published[name]
                    or status.st_nlink != 1
                ):
                    raise ValueError(f"combined publication POST inode changed: {name}")
        require_writer(root)
    except BaseException as error:
        unresolved = uncertain.copy()
        for name in reversed(sorted(displaced.keys() | published.keys())):
            try:
                if name in published:
                    safe_unlink(
                        root,
                        name,
                        expected=plan.after[name],
                        expected_identity=published[name],
                    )
                if name in displaced:
                    restore_quarantined(
                        root,
                        name,
                        displaced[name],
                        expected=plan.before[name],
                        expected_identity=identities[name],
                    )
            except (OSError, RuntimeError, ValueError) as recovery_error:
                unresolved.append(
                    f"{name}: {recovery_error} (PRE quarantine: {displaced.get(name)})"
                )
        if unresolved:
            raise RuntimeError(
                "combined rename requires recovery: " + "; ".join(unresolved)
            ) from error
        raise
