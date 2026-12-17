"""Cumulative per-phase durations recorded for profiling receipts."""

from __future__ import annotations

import time

_timings: dict[str, float] = {}


def stage_timings() -> dict[str, float]:
    """Return the phase durations recorded so far in this process."""
    return dict(_timings)


def stage(name: str, started: float) -> None:
    _timings[name] = _timings.get(name, 0.0) + time.monotonic() - started
