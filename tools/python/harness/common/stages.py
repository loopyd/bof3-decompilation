"""Collect phase timings within one action, including copied worker contexts."""

from __future__ import annotations

from contextlib import contextmanager
from contextvars import ContextVar
from threading import Lock
import time


class StageTimings:
    def __init__(self) -> None:
        self._lock = Lock()
        self._seconds: dict[str, float] = {}

    def add(self, name: str, elapsed: float) -> None:
        with self._lock:
            self._seconds[name] = self._seconds.get(name, 0.0) + elapsed

    def snapshot(self) -> dict[str, float]:
        with self._lock:
            return dict(self._seconds)


_active: ContextVar[StageTimings | None] = ContextVar("action_stages", default=None)


@contextmanager
def measure_stages():
    token = _active.set(StageTimings())
    try:
        yield
    finally:
        _active.reset(token)


def stage_timings() -> dict[str, float]:
    timings = _active.get()
    return timings.snapshot() if timings is not None else {}


def record_duration(name: str, seconds: float) -> None:
    timings = _active.get()
    if timings is not None:
        timings.add(name, seconds)


def stage(name: str, started: float) -> None:
    record_duration(name, time.monotonic() - started)
