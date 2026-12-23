"""Generic object-oriented in-memory cache adapter for harness registries."""

from __future__ import annotations

import math
import threading
import time
from collections import OrderedDict
from collections.abc import Callable, Hashable, Iterable
from typing import Any, Generic, TypeVar

from harness.common import profiling
from harness.common.models import HarnessRecord, dataclass

K = TypeVar("K", bound=Hashable)
V = TypeVar("V")

_MISSING = object()
_LOAD_WAIT_SECONDS = 30.0


@dataclass(frozen=True)
class CacheStats(HarnessRecord):
    """Pydantic-validated snapshot of one cache adapter's counters."""

    name: str
    entries: int
    hits: int
    misses: int
    evictions: int
    invalidations: int
    loads: int

    @property
    def lookups(self) -> int:
        return self.hits + self.misses

    @property
    def hit_rate(self) -> float:
        return self.hits / self.lookups if self.lookups else 0.0


@dataclass(frozen=True)
class _CacheEntry(HarnessRecord):
    value: Any
    fingerprint: Any = None
    expires_at: float | None = None


class InMemoryCache(Generic[K, V]):
    """Bounded, lock-protected LRU cache with fingerprint validation and stats.

    ``get_or_load`` only reuses an entry when its optional fingerprint matches,
    so callers can pass filesystem/manifest stamps and never observe stale data.
    ``maxsize`` evicts least-recently-used entries; ``ttl_seconds`` expires
    time-sensitive values lazily.
    """

    def __init__(
        self,
        name: str,
        *,
        maxsize: int = 4096,
        ttl_seconds: float | None = None,
        clock: Callable[[], float] = time.monotonic,
    ) -> None:
        if not isinstance(name, str) or not name.strip():
            raise ValueError("cache name must be a non-empty string")
        if type(maxsize) is not int or maxsize < 1:
            raise ValueError("cache maxsize must be a positive integer")
        if ttl_seconds is not None and (
            isinstance(ttl_seconds, bool)
            or not isinstance(ttl_seconds, (int, float))
            or not math.isfinite(ttl_seconds)
            or ttl_seconds <= 0
        ):
            raise ValueError(
                "cache ttl_seconds must be a positive finite number or None"
            )
        if not callable(clock):
            raise TypeError("cache clock must be callable")
        self.name = name
        self.maxsize = maxsize
        self.ttl_seconds = ttl_seconds
        self._clock = clock
        self._lock = threading.RLock()
        self._condition = threading.Condition(self._lock)
        self._inflight: dict[K, int] = {}
        self._cancelled: set[K] = set()
        self._entries: OrderedDict[K, _CacheEntry] = OrderedDict()
        self._hits = 0
        self._misses = 0
        self._evictions = 0
        self._invalidations = 0
        self._loads = 0

    def _expired(self, entry: _CacheEntry) -> bool:
        return entry.expires_at is not None and self._clock() >= entry.expires_at

    def _drop(self, key: K) -> bool:
        return self._entries.pop(key, None) is not None

    def lookup(self, key: K, *, fingerprint: Any = _MISSING) -> tuple[bool, Any]:
        """Return ``(hit, value)`` without treating ``None`` as a miss sentinel."""
        with self._lock:
            entry = self._entries.get(key)
            if entry is None or self._expired(entry):
                if entry is not None:
                    self._drop(key)
                self._misses += 1
                if profiling.active:
                    profiling.active.add("cache_misses")
                return False, None
            if fingerprint is not _MISSING and entry.fingerprint != fingerprint:
                self._drop(key)
                self._misses += 1
                if profiling.active:
                    profiling.active.add("cache_misses")
                return False, None
            self._entries.move_to_end(key)
            self._hits += 1
            if profiling.active:
                profiling.active.add("cache_hits")
            return True, entry.value

    def get(self, key: K, default: Any = None, *, fingerprint: Any = _MISSING) -> Any:
        hit, value = self.lookup(key, fingerprint=fingerprint)
        return value if hit else default

    def set(self, key: K, value: V, *, fingerprint: Any = None) -> None:
        with self._lock:
            self._store(key, value, fingerprint)
            if key in self._inflight:
                self._cancelled.add(key)

    def _store(self, key: K, value: V, fingerprint: Any) -> None:
        expires_at = (
            None if self.ttl_seconds is None else self._clock() + self.ttl_seconds
        )
        self._entries[key] = _CacheEntry(
            value=value, fingerprint=fingerprint, expires_at=expires_at
        )
        self._entries.move_to_end(key)
        while len(self._entries) > self.maxsize:
            self._entries.popitem(last=False)
            self._evictions += 1
            if profiling.active:
                profiling.active.add("cache_evictions")

    def get_or_load(
        self,
        key: K,
        loader: Callable[[], V],
        *,
        fingerprint: Any = None,
    ) -> V:
        """Return a validated cached value or load and store it exactly once."""
        with self._condition:
            deadline = None
            while key in self._inflight:
                if self._inflight[key] == threading.get_ident():
                    raise RuntimeError(f"recursive load in {self.name}")
                work = profiling.active
                if work:
                    started = time.perf_counter_ns()
                if deadline is None:
                    deadline = time.monotonic() + _LOAD_WAIT_SECONDS
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise TimeoutError(f"timed out waiting for load in {self.name}")
                self._condition.wait(remaining)
                if work:
                    work.elapsed("cache_wait_ns", started)
            hit, value = self.lookup(key, fingerprint=fingerprint)
            if hit:
                return value
            self._inflight[key] = threading.get_ident()
        try:
            loaded = loader()
            with self._lock:
                if key not in self._cancelled:
                    self._store(key, loaded, fingerprint)
                self._loads += 1
            return loaded
        finally:
            with self._condition:
                del self._inflight[key]
                self._cancelled.discard(key)
                self._condition.notify_all()

    def invalidate(self, key: K) -> bool:
        with self._lock:
            removed = self._drop(key)
            if key in self._inflight:
                self._cancelled.add(key)
                removed = True
            if removed:
                self._invalidations += 1
            return removed

    def invalidate_where(self, predicate: Callable[[K], bool]) -> int:
        with self._lock:
            doomed = [
                key
                for key in self._entries.keys() | self._inflight.keys()
                if predicate(key)
            ]
            self._cancelled.update(key for key in doomed if key in self._inflight)
            for key in doomed:
                self._drop(key)
            self._invalidations += len(doomed)
            return len(doomed)

    def invalidate_prefix(self, prefix: tuple[Any, ...]) -> int:
        return self.invalidate_where(
            lambda key: isinstance(key, tuple) and key[: len(prefix)] == prefix
        )

    def clear(self) -> None:
        with self._lock:
            count = len(self._entries.keys() | self._inflight.keys())
            self._cancelled.update(self._inflight)
            self._entries.clear()
            self._invalidations += count

    def stats(self) -> CacheStats:
        with self._lock:
            return CacheStats(
                name=self.name,
                entries=len(self._entries),
                hits=self._hits,
                misses=self._misses,
                evictions=self._evictions,
                invalidations=self._invalidations,
                loads=self._loads,
            )

    def keys(self) -> Iterable[K]:
        with self._lock:
            return tuple(self._entries)

    def __len__(self) -> int:
        with self._lock:
            return len(self._entries)

    def __contains__(self, key: object) -> bool:
        hit, _ = self.lookup(key)  # type: ignore[arg-type]
        return hit


__all__ = ["CacheStats", "InMemoryCache"]
