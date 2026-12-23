"""Serialize snapshot recovery and atomic reverse-index publication."""

from __future__ import annotations

from pathlib import Path
from time import perf_counter_ns

from harness.analysis.coordination import analysis_reader, analysis_writer
from harness.common import profiling
from harness.domain.manifests import load_target_manifests

from .index import connect, index_path, rebuild
from .project import analyze_project, status


def ensure_index(
    root: Path,
    *,
    load=load_target_manifests,
    inspect=status,
    analyze=analyze_project,
    open_index=connect,
    build=rebuild,
    location=index_path,
    failed_generation=None,
) -> Path:
    started = perf_counter_ns()
    with analysis_writer(root):
        if work := profiling.active:
            work.elapsed("analysis_writer_wait_ns", started)
        if (
            failed_generation is not None
            and _generation(location(root)) != failed_generation
        ):
            if work:
                work.add("index_refresh_coalesced")
            return location(root)
        started = perf_counter_ns()
        manifests = load(root)
        stale = [
            target
            for target, manifest in sorted(manifests.items())
            if not inspect(root, target, manifest=manifest, manifests=manifests)[
                "fresh"
            ]
        ]
        if work:
            work.elapsed("snapshot_inspection_ns", started)
        if not stale:
            try:
                connection = open_index(root, manifests=manifests)
            except (FileNotFoundError, ValueError):
                pass
            else:
                connection.close()
                return location(root)
        for target in stale:
            analyze(root, target)
        remaining = [
            target
            for target in stale
            if not inspect(
                root, target, manifest=manifests[target], manifests=manifests
            )["fresh"]
        ]
        if remaining:
            raise ValueError(
                "analysis recovery left stale targets: " + ", ".join(remaining)
            )
        if failed_generation is not None and manifests:
            _require_stable_inputs(root)
        started = perf_counter_ns()
        try:
            return build(root)
        finally:
            if work:
                work.add("index_rebuilds")
                work.elapsed("index_rebuild_ns", started)


def _require_stable_inputs(root: Path) -> None:
    from harness.domain.repository_layout import load_repository_layout

    def sample():
        layout = load_repository_layout(root)
        files = layout.files
        return (
            layout.manifests,
            files.canonical_paths,
            files.digests,
            files.absent_paths,
        )

    previous = sample()
    for _ in range(2):
        current = sample()
        if current == previous:
            return
        previous = current
    raise ValueError(
        "analysis inputs still changing; defer rebuild until writers settle"
    )


def _open_current(root, opener, options):
    started = perf_counter_ns()
    with analysis_reader(root):
        if work := profiling.active:
            work.elapsed("analysis_reader_wait_ns", started)
        opened = perf_counter_ns()
        try:
            return opener(root, **options)
        finally:
            if work:
                work.elapsed("index_open_ns", opened)


def _generation(path: Path) -> tuple[int, ...]:
    try:
        info = path.lstat()
    except FileNotFoundError:
        return ()
    return info.st_dev, info.st_ino, info.st_size, info.st_mtime_ns, info.st_ctime_ns


def connect_fresh(root: Path, *, opener=connect, defer_refresh=False, **options):
    generation = _generation(index_path(root))
    try:
        return _open_current(root, opener, options)
    except FileNotFoundError:
        if index_path(root).exists():
            raise
    except ValueError as error:
        if not str(error).startswith(
            (
                "stale reverse index ",
                "stale Rizin snapshot ",
                "missing Rizin snapshot:",
                "reverse index schema mismatch:",
                "reverse index table schema mismatch:",
                "reverse index required tables missing",
            )
        ):
            raise
    if defer_refresh:
        raise ValueError("analysis refresh deferred to the parent batch boundary")
    ensure_index(root, failed_generation=generation)
    return _open_current(root, opener, options)
