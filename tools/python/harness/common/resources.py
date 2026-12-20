"""Select native build concurrency from available Linux CPU capacity."""

from __future__ import annotations

import math
import os
from pathlib import Path
import time


def _read_cpu_times(allowed: set[int]) -> dict[int, tuple[int, int]]:
    counters = {}
    for line in Path("/proc/stat").read_text().splitlines():
        name, *fields = line.split()
        if not name.startswith("cpu") or not name[3:].isdigit():
            continue
        cpu = int(name[3:])
        if cpu in allowed:
            ticks = [int(value) for value in fields[:8]]
            counters[cpu] = (sum(ticks), ticks[3] + ticks[4])
    return counters


def _read_cpu_capacity(allowed: set[int]) -> float:
    capacity = float(len(allowed))
    root = Path("/sys/fs/cgroup")
    try:
        group = next(
            line[3:]
            for line in Path("/proc/self/cgroup").read_text().splitlines()
            if line.startswith("0::")
        )
    except (OSError, StopIteration):
        return capacity
    directory = root / group.lstrip("/")
    for parent in (directory, *directory.parents):
        if not parent.is_relative_to(root):
            break
        try:
            quota, period = (parent / "cpu.max").read_text().split()
            if quota != "max":
                capacity = min(capacity, int(quota) / int(period))
        except (OSError, ValueError, ZeroDivisionError):
            continue
    return capacity


def cpu_capacity() -> int:
    """Bound short jobs by affinity and quota without an idle-time sample."""
    try:
        return max(1, math.floor(_read_cpu_capacity(os.sched_getaffinity(0))))
    except (AttributeError, OSError):
        return os.cpu_count() or 1


def compile_jobs(sources: int, limit: int | None = None) -> int:
    """Share the native compiler limit across simultaneous target builds."""
    if sources <= 1:
        return 1
    # Nested compiler invocations each allocate several inotify instances;
    # the ceiling stays inside the common 128-instance user limit even with
    # a busy baseline. select_build_jobs() keeps it idle-CPU adaptive.
    available = select_build_jobs() if limit is None else limit
    return max(1, min(sources, 24, available))


def target_compile_limits(sizes: dict[str, int]) -> tuple[int, dict[str, int]]:
    """Budget for the largest possible set of concurrent compiler jobs."""
    if not sizes:
        return 1, {}
    # Each simultaneous PRE/POST view adds its own watchers to the nested
    # compiler watches. Keep their combined fan-out below the tested ceiling.
    budget = min(9, compile_jobs(sum(max(1, n) for n in sizes.values())))
    # A wider worker pool shrinks each view's compiler share below the
    # largest owner's selector count and leaves that straggler behind; four
    # concurrent views measured faster on the 75-owner fan-out. Each sandbox
    # holds its own file watches beyond those of the compiler.
    workers = min(4, len(sizes), budget)
    # Reserve a share for later targets even after the largest one finishes.
    share, extra = divmod(budget, workers)
    limits = {key: max(1, min(size, share)) for key, size in sizes.items()}
    for key in sorted(sizes, key=sizes.get, reverse=True)[:extra]:
        if sizes[key] > share:
            limits[key] += 1
    return workers, limits


def select_build_jobs() -> int:
    """Use 75% of a 200 ms idle-CPU sample, capped by affinity and CPU quota."""
    try:
        allowed = os.sched_getaffinity(0)
        capacity = _read_cpu_capacity(allowed)
        before = _read_cpu_times(allowed)
        time.sleep(0.2)
        after = _read_cpu_times(allowed)
    except (OSError, ValueError, IndexError):
        return 1
    idle = 0.0
    for cpu in before.keys() & after.keys():
        total = after[cpu][0] - before[cpu][0]
        if total > 0:
            idle += min(1.0, max(0.0, (after[cpu][1] - before[cpu][1]) / total))
    return max(1, math.floor(min(capacity, idle) * 0.75))
