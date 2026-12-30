from __future__ import annotations

import sqlite3
import threading
from pathlib import Path

import time

import pytest
import yaml
from pydantic import ValidationError

from harness.context import cli as agent_context
from harness.repository.memory import InMemoryCache
from harness.context.base import PROFILES, ContextRequest, render_context
from harness.repository.core import SqliteRepository
from harness.repository.schemas import schema_for
from harness.repository.status_cache import StatusCacheRepository


def test_cache_validates_configuration_and_failure_path() -> None:
    with pytest.raises(ValueError):
        InMemoryCache("")
    with pytest.raises(ValueError):
        InMemoryCache("x", maxsize=True)
    with pytest.raises(ValueError):
        InMemoryCache("x", ttl_seconds=True)
    with pytest.raises(ValueError):
        InMemoryCache("x", ttl_seconds=float("nan"))
    with pytest.raises(TypeError):
        InMemoryCache("x", clock=object())  # type: ignore[arg-type]
    cache = InMemoryCache("errors")
    calls = []

    def broken():
        calls.append("broken")
        raise RuntimeError("load failed")

    with pytest.raises(RuntimeError):
        cache.get_or_load("k", broken)
    assert cache.get_or_load("k", lambda: 7) == 7
    assert calls == ["broken"]
    assert cache.stats().loads == 1


def test_cache_single_flight_loading_for_same_key() -> None:
    cache = InMemoryCache("singleflight")
    started = threading.Event()
    release = threading.Event()
    results = []

    def load():
        started.set()
        assert release.wait(2)
        return 11

    first = threading.Thread(
        target=lambda: results.append(cache.get_or_load("key", load))
    )
    first.start()
    assert started.wait(2)
    second = threading.Thread(
        target=lambda: results.append(cache.get_or_load("key", lambda: 99))
    )
    second.start()
    release.set()
    first.join(2)
    second.join(2)
    assert results == [11, 11]
    assert cache.stats().loads == 1


def test_repository_transaction_rollback_and_execute_many() -> None:
    connection = sqlite3.connect(":memory:")
    connection.execute("CREATE TABLE t (k TEXT PRIMARY KEY, v INTEGER NOT NULL)")
    repository = SqliteRepository(connection)
    repository.execute_many("INSERT INTO t VALUES (?, ?)", [("a", 1), ("b", 2)])
    repository.commit()
    assert repository.rows("SELECT k, v FROM t ORDER BY k") == [
        {"k": "a", "v": 1},
        {"k": "b", "v": 2},
    ]
    with pytest.raises(ValueError):
        with repository.transaction():
            repository.execute("INSERT INTO t VALUES (?, ?)", ("c", 3))
            raise ValueError("rollback")
    assert repository.rows("SELECT k FROM t WHERE k = ?", ("c",)) == []
    with repository.transaction():
        repository.execute("INSERT INTO t VALUES (?, ?)", ("d", 4))
    assert repository.row("SELECT v FROM t WHERE k = ?", ("d",)) == {"v": 4}
    repository.close()


def test_pydantic_repository_schema_rejects_non_model() -> None:
    with pytest.raises(TypeError):
        schema_for(object)


def test_context_request_rejects_untyped_cleanup_payload() -> None:
    with pytest.raises(ValidationError):
        ContextRequest(Path("."), "bof3-cleaner", cleanup=12345)


def test_status_cache_inspection_orm_batch_round_trip(tmp_path: Path) -> None:
    repository = StatusCacheRepository(tmp_path)
    try:
        started = time.perf_counter()
        for index in range(64):
            repository.put_inspection(f"k{index:02d}", {"value": index})
        elapsed = time.perf_counter() - started
        assert elapsed < 2.0
        assert repository.get_inspection("k00") == {"value": 0}
    finally:
        repository.close()
    reopened = StatusCacheRepository(tmp_path, read_only=True)
    try:
        assert reopened.get_inspection("k63") == {"value": 63}
    finally:
        reopened.close()


def test_execute_many_bulk_path_meets_budget() -> None:
    connection = sqlite3.connect(":memory:")
    connection.execute("CREATE TABLE bulk (k INTEGER PRIMARY KEY, v TEXT NOT NULL)")
    repository = SqliteRepository(connection)
    started = time.perf_counter()
    repository.execute_many(
        "INSERT INTO bulk VALUES (?, ?)",
        [(index, f"v{index}") for index in range(5000)],
    )
    repository.commit()
    elapsed = time.perf_counter() - started
    assert elapsed < 1.0
    assert repository.scalar("SELECT COUNT(*) FROM bulk") == 5000
    repository.close()


def test_agents_start_with_context_instruction_and_resolve_profiles() -> None:
    root = Path(__file__).resolve().parents[4]
    names = PROFILES.names()
    for path in sorted((root / ".pi" / "agents").glob("*.md")):
        name = path.stem
        role = "agents" if name == "bof3-writer" else name
        assert role in names
        text = path.read_text()
        frontmatter = yaml.safe_load(text.split("---", 2)[1])
        assert frontmatter["name"] == name
        assert "bof3_harness" in frontmatter["tools"].split(",")
        extension = frontmatter["subagentOnlyExtensions"]
        assert extension == "../extensions/bof3_harness"
        assert (path.parent / extension / "index.ts").is_file()
        assert f'"action":"context","args":{{"role":"{role}"}}' in text
        assert "## Task routing" in text or "## Task Registry" in text
        assert "## Restrictions" in text
        assert "\\`" not in text
        rendered = render_context(root, role)
        assert rendered.strip()
    assert agent_context.main(["bof3-cleaner"]) == 0
