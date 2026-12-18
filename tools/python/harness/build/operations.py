"""CMake build frontend shared by bulk and focused lift workflows."""

from __future__ import annotations

from harness.common.paths import BUILD_ROOT, SOURCE_ROOT

import errno
import fcntl
import hashlib
import os
import re
import shutil
import subprocess
import time
from pathlib import Path

from harness.build.inventory import has_current_inventory
from harness.common.process import ProcessCleanupError
from harness.common.resources import cpu_capacity
from harness.domain.cache import collect_manifest_paths


def cmake_target_for_source(root: Path, source: Path) -> str:
    relative = source.resolve().relative_to(root.resolve()).as_posix()
    digest = hashlib.sha1(relative.encode()).hexdigest()[:16]
    return f"lift_{digest}"


def cmake_target_for_directory(source_directory: str) -> str:
    digest = hashlib.sha1(source_directory.encode()).hexdigest()[:16]
    return f"target_{digest}"


def _has_missing_source(root: Path, generated: Path) -> bool:
    """Detect removed repository sources without treating build outputs as inputs."""
    pattern = re.compile(
        rf"(?:[A-Za-z]:)?[^\s:|]+/{re.escape(SOURCE_ROOT)}/[^\s:|]+\.(?:c|s|S)"
    )
    with generated.open(encoding="utf-8", errors="ignore") as graph:
        candidates = {
            token
            for line in graph
            if f"/{SOURCE_ROOT}/" in line
            for token in line.split()
            if f"/{SOURCE_ROOT}/" in token
            and (".c" in token or ".s" in token or ".S" in token)
        }
    sources = {Path(name) for token in candidates for name in pattern.findall(token)}
    source_root = root.resolve() / SOURCE_ROOT
    return any(
        source.is_relative_to(source_root) and not source.is_file()
        for source in sources
    )


def configure(root: Path) -> Path:
    """Serialize configuration and retry newly observed shared-tree races.

    Recurring races, unrelated errors and unconfirmed cleanup propagate unchanged.
    """
    lock_path = root / BUILD_ROOT / ".configure.lock"
    lock_path.parent.mkdir(parents=True, exist_ok=True)
    failures = set()
    with open(lock_path, "w", encoding="utf-8") as lock_stream:
        fcntl.flock(lock_stream.fileno(), fcntl.LOCK_EX)
        try:
            while True:
                try:
                    return _configure_locked(root)
                except ProcessCleanupError:
                    raise
                except (OSError, RuntimeError) as error:
                    if isinstance(error, OSError) and error.errno not in {
                        errno.ENOENT,
                        errno.EEXIST,
                        errno.ENOTEMPTY,
                    }:
                        raise
                    signature = _shared_tree_race_signature(str(error))
                    if signature is None or signature in failures:
                        raise
                    failures.add(signature)
                    time.sleep(2)
        finally:
            fcntl.flock(lock_stream.fileno(), fcntl.LOCK_UN)


def _shared_tree_race_signature(message: str) -> str | None:
    """Identify transient shared-tree failures without matching filenames alone."""
    if "No such file or directory" in message:
        for filename in ("build.ninja", "CMakeFiles"):
            if filename in message:
                return f"missing {filename}"
    markers = (
        "Directory not empty",
        "stale configured build inventory",
        "Build inventory changed during configure",
        "GLOB mismatch",
        "reconfigure the build tree",
    )
    return next((marker for marker in markers if marker in message), None)


def _configure_locked(root: Path) -> Path:
    build_tree = root / BUILD_ROOT / "cmake"
    cache = build_tree / "CMakeCache.txt"
    if cache.is_file():
        generated = next(
            (
                path
                for path in (build_tree / "build.ninja", build_tree / "Makefile")
                if path.is_file()
            ),
            None,
        )
        for line in cache.read_text().splitlines():
            if line.startswith("CMAKE_HOME_DIRECTORY:"):
                cached_home = line.split("=", 1)[1].strip()
                inputs = [root / "CMakeLists.txt"] + [
                    root / name for name in collect_manifest_paths(root)
                ]
                stale = generated is not None and (
                    _has_missing_source(root, generated)
                    or not has_current_inventory(
                        root, build_tree / "bof3-inventory.json"
                    )
                    or any(
                        path.is_file()
                        and path.stat().st_mtime_ns > generated.stat().st_mtime_ns
                        for path in inputs
                    )
                )
                if generated is not None and cached_home == str(root.resolve()):
                    if not stale:
                        return build_tree
                    # Reconfigure in place. Deleting the tree here would force a
                    # full recompile of every object whenever a lane adds or
                    # removes a source (adding a lift legitimately changes the
                    # inventory), which was the dominant batch wall-clock cost.
                    try:
                        return _reconfigure_in_place(root, build_tree)
                    except ProcessCleanupError:
                        raise
                    except RuntimeError:
                        break
                break
        # CMake cannot overwrite either a foreign cache or an incomplete cache
        # from another generator, so start this disposable tree afresh.
        shutil.rmtree(build_tree)
    command = ["cmake", "-S", str(root), "-B", str(build_tree)]
    if shutil.which("ninja"):
        command.extend(["-G", "Ninja"])
    result = subprocess.run(command, cwd=root, text=True, capture_output=True)
    if result.returncode:
        raise RuntimeError(result.stdout + result.stderr)
    return build_tree


def _reconfigure_in_place(root: Path, build_tree: Path) -> Path:
    """Regenerate an existing same-home CMake tree without deleting objects."""

    command = ["cmake", "-S", str(root), "-B", str(build_tree)]
    if shutil.which("ninja"):
        command.extend(["-G", "Ninja"])
    result = subprocess.run(command, cwd=root, text=True, capture_output=True)
    if result.returncode:
        raise RuntimeError(result.stdout + result.stderr)
    return build_tree


def build(root: Path, target: str = "lifts") -> subprocess.CompletedProcess[str]:
    return _build_targets(root, [target], keep_going=False)


def batch_build(root: Path, targets: list[str]) -> subprocess.CompletedProcess[str]:
    """Build multiple CMake targets in one CMake build invocation.

    Ninja is asked to keep going (``-k 0``) so a single failing translation
    unit cannot hide the state of every later target; callers that need
    per-target attribution read the ``FAILED`` objects the build reports.
    """
    if not targets:
        raise ValueError("batch_build requires at least one target")
    return _build_targets(root, targets, keep_going=True)


def _build_targets(
    root: Path, targets: list[str], *, keep_going: bool
) -> subprocess.CompletedProcess[str]:
    build_tree = configure(root)
    command = ["cmake", "--build", str(build_tree)]
    ninja = (build_tree / "build.ninja").is_file()
    if not ninja:
        command.extend(["--parallel", "1"])
    elif not os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL"):
        # Each compiler job opens multiple inotify instances for its nested
        # dispatches. Ninja's CPU-based default can exhaust the user's quota.
        command.extend(["--parallel", str(min(6, cpu_capacity()))])
    command.extend(["--target", *targets])
    if ninja and keep_going:
        command.extend(["--", "-k", "0"])
    return subprocess.run(command, cwd=root, text=True, capture_output=True)
