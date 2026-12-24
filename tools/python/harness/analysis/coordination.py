"""Coordinate derived analysis publication across threads and processes."""

from __future__ import annotations

import fcntl
import os
import time
from collections.abc import Iterator
from contextlib import ExitStack, contextmanager
from contextvars import ContextVar
from pathlib import Path
from threading import get_ident

from harness.common.directory import root_fd
from harness.common.lease import acquire_lease, acquire_writer, wait_for_writer

_ACTIVE: ContextVar[tuple[int, int, Path] | None] = ContextVar(
    "analysis_owner", default=None
)
_WAIT_SECONDS = 900


@contextmanager
def _lock(root: Path, mode: int) -> Iterator[None]:
    root = root.resolve(strict=True)
    owner = (os.getpid(), get_ident(), root)
    if _ACTIVE.get() == owner:
        if mode == fcntl.LOCK_EX:
            raise RuntimeError("cannot upgrade or nest an analysis writer")
        yield
        return
    descriptor = root_fd(root)
    try:
        deadline = time.monotonic() + _WAIT_SECONDS
        while True:
            try:
                fcntl.flock(descriptor, mode | fcntl.LOCK_NB)
                break
            except BlockingIOError:
                if time.monotonic() >= deadline:
                    raise TimeoutError("timed out waiting for repository analysis")
                time.sleep(0.05)
        if not os.path.samestat(os.fstat(descriptor), root.lstat()):
            raise RuntimeError("repository root changed while waiting for analysis")
        token = _ACTIVE.set(owner)
        try:
            yield
        finally:
            _ACTIVE.reset(token)
    finally:
        os.close(descriptor)


@contextmanager
def analysis_reader(root: Path) -> Iterator[None]:
    with _lock(root, fcntl.LOCK_SH):
        yield


_ADMISSION = "out/reviews/evidence/sweep-admission.lock"
_SWEEPS = "out/reviews/evidence/sweeps.lock"


@contextmanager
def sweep_slot(root: Path) -> Iterator[None]:
    with wait_for_writer(timeout=_WAIT_SECONDS), ExitStack() as stack:
        with acquire_lease(root, _ADMISSION):
            stack.enter_context(acquire_lease(root, _SWEEPS, shared=True))
        yield


@contextmanager
def stable_sources(root: Path) -> Iterator[None]:
    with wait_for_writer(timeout=_WAIT_SECONDS), ExitStack() as stack:
        with acquire_lease(root, _ADMISSION):
            stack.enter_context(acquire_lease(root, _SWEEPS))
        stack.enter_context(acquire_writer(root))
        yield


@contextmanager
def analysis_writer(root: Path) -> Iterator[None]:
    with stable_sources(root), _lock(root, fcntl.LOCK_EX):
        yield
