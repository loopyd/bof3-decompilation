"""Opt-in aggregate measurements for serialized JSON dispatch."""

from __future__ import annotations

import json
import os
import sys
from collections import Counter
from contextlib import contextmanager
from threading import Lock
from time import perf_counter_ns


class Work:
    def __init__(self) -> None:
        self.counts: Counter[str] = Counter()
        self.lock = Lock()

    def add(self, name: str, amount: int = 1) -> None:
        with self.lock:
            self.counts[name] += amount

    def elapsed(self, name: str, start: int) -> None:
        self.add(name, perf_counter_ns() - start)


active: Work | None = None


class BatchProfile:
    def __init__(self, start: int) -> None:
        self.start = start
        self.started = perf_counter_ns()
        self.work = Work()
        self.actions: list[dict[str, object]] = []
        self.exit_code: int | None = None

    @contextmanager
    def action(self, node: str):
        global active
        work = Work()
        started = perf_counter_ns()
        previous, active = active, work
        try:
            yield work
        finally:
            active = previous
            self.actions.append(
                {
                    "index": len(self.actions),
                    "node": node,
                    "elapsed_ns": perf_counter_ns() - started,
                    "work": dict(work.counts),
                }
            )

    def emit(self) -> None:
        report = {
            "schema": "harness.profile/v1",
            "startup_ns": self.started - self.start,
            "elapsed_ns": perf_counter_ns() - self.start,
            "exit_code": self.exit_code,
            "work": dict(self.work.counts),
            "actions": self.actions,
        }
        print(json.dumps(report, separators=(",", ":")), file=sys.stderr)


@contextmanager
def batch(start: int):
    global active
    switch = os.environ.pop("BOF3_HARNESS_PROFILE", None)
    try:
        if switch != "1":
            yield None
            return
        profile = BatchProfile(start)
        previous, active = active, profile.work
        try:
            yield profile
        finally:
            active = previous
            profile.emit()
    finally:
        if switch is not None:
            os.environ["BOF3_HARNESS_PROFILE"] = switch
