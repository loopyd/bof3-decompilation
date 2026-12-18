"""Measured correctness and latency contracts for the registry cache adapter."""

from __future__ import annotations

import time

from harness.common.cache import InMemoryCache
from harness.registry import (
    COMMAND_CACHE,
    DOMAINS,
    lookup_action,
    lookup_domain,
    lookup_passthrough,
)

HIT_LOOKUPS = 50_000
HIT_TARGET_SECONDS = 0.25
REGISTRY_LOOKUPS = 20_000
REGISTRY_TARGET_SECONDS = 0.25


def test_cache_adapter_invalidation_eviction_and_stats() -> None:
    now = [0.0]

    def clock() -> float:
        return now[0]

    cache: InMemoryCache[tuple[str, ...], object] = InMemoryCache(
        "test", maxsize=2, ttl_seconds=1.0, clock=clock
    )
    assert cache.get_or_load(("a",), lambda: 1, fingerprint="v1") == 1
    assert cache.get_or_load(("a",), lambda: 2, fingerprint="v1") == 1
    assert cache.get_or_load(("a",), lambda: 2, fingerprint="v2") == 2
    cache.set(("b",), 3)
    cache.set(("c",), 4)
    assert len(cache) == 2
    assert cache.get(("a",)) is None
    now[0] = 2.0
    assert cache.get_or_load(("b",), lambda: 5) == 5
    assert cache.invalidate(("b",)) is True
    cache.set(("d",), 6)
    assert cache.invalidate_prefix(("d",)) == 1
    stats = cache.stats()
    assert stats.hits >= 1 and stats.misses >= 1
    assert stats.loads >= 3 and stats.evictions >= 1
    assert stats.invalidations >= 2


def test_cache_adapter_lookup_speed_budget() -> None:
    cache: InMemoryCache[str, int] = InMemoryCache("speed", maxsize=1024)
    cache.set("key", 7)
    started = time.perf_counter()
    total = 0
    for _ in range(HIT_LOOKUPS):
        total += cache.get("key", 0)
    elapsed = time.perf_counter() - started
    assert total == HIT_LOOKUPS * 7
    assert elapsed <= HIT_TARGET_SECONDS, elapsed
    assert cache.stats().hit_rate == 1.0


def test_command_registry_cached_lookups_meet_target() -> None:
    COMMAND_CACHE.clear()
    before = COMMAND_CACHE.stats()
    started = time.perf_counter()
    for _ in range(REGISTRY_LOOKUPS):
        domain = lookup_domain("analysis")
        assert domain is DOMAINS["analysis"]
        action = lookup_action("analysis", "index")
        assert action is not None
        if lookup_passthrough("cleanup") is None:
            raise AssertionError("missing cleanup passthrough")
    elapsed = time.perf_counter() - started
    assert elapsed <= REGISTRY_TARGET_SECONDS, elapsed
    stats = COMMAND_CACHE.stats()
    assert stats.hits - before.hits >= REGISTRY_LOOKUPS * 2
    assert stats.loads - before.loads == 4


def test_domain_registry_cache_invalidation_and_speed(tmp_path) -> None:
    from harness.domain.registry import (
        REGISTRY_CACHE,
        clear_registry_cache,
        registry_cache_stats,
        resolve_target,
    )

    target_dir = tmp_path / "config/targets/exe/logo"
    target_dir.mkdir(parents=True)
    manifest = target_dir / "target.toml"
    manifest.write_text(
        'schema = "harness.target/v2"\n'
        'id = "exe/logo"\nkind = "executable"\n'
        'source_dir = "src/exe/logo"\n'
        'binary = "out/binaries/exe/logo.bin"\n'
        'splat = "config/targets/exe/logo/splat.yaml"\n'
        "load_address = 0x801CE000\n"
        'sources = ["src/exe/logo/a.c"]\n',
        encoding="utf-8",
    )
    source = tmp_path / "src/exe/logo/a.c"
    source.parent.mkdir(parents=True)
    source.write_text("void placeholder(void) {}\n", encoding="utf-8")
    splat = target_dir / "splat.yaml"
    splat.write_text("segments: []\n", encoding="utf-8")
    binary = tmp_path / "out/binaries/exe/logo.bin"
    binary.parent.mkdir(parents=True)
    binary.write_bytes(b"\0" * 16)

    clear_registry_cache()
    first = resolve_target(tmp_path, "exe/logo")
    clear_registry_cache()
    started = time.perf_counter()
    for _ in range(20):
        clear_registry_cache()
        resolve_target(tmp_path, "exe/logo")
    cold_elapsed = time.perf_counter() - started
    started = time.perf_counter()
    for _ in range(200):
        assert resolve_target(tmp_path, "exe/logo") == first
    warm_elapsed = time.perf_counter() - started
    cold_average = cold_elapsed / 20
    warm_average = warm_elapsed / 200
    assert warm_average < cold_average
    assert registry_cache_stats().hits >= 200
    assert REGISTRY_CACHE.stats().entries >= 1

    manifest.write_text(
        manifest.read_text(encoding="utf-8").replace(
            "load_address = 0x801CE000", "load_address = 0x801CF000"
        ),
        encoding="utf-8",
    )
    changed = resolve_target(tmp_path, "exe/logo")
    assert changed.load_address == 0x801CF000
