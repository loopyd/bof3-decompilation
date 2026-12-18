from __future__ import annotations

import sqlite3
import threading
from pathlib import Path

import pytest
import yaml

from harness.commands import agent_context
from harness.common.cache import InMemoryCache
from harness.context.base import profile_names, render_context
from harness.repository.core import SqliteRepository
from harness.repository.schemas import schema_for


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


def test_agents_start_with_context_instruction_and_resolve_profiles() -> None:
    root = Path(__file__).resolve().parents[4]
    names = profile_names()
    for path in sorted((root / ".pi" / "agents").glob("*.md")):
        name = path.stem
        assert name in names
        text = path.read_text()
        frontmatter = yaml.safe_load(text.split("---", 2)[1])
        assert frontmatter["name"] == name
        body = text.split("---", 2)[2].strip().splitlines()
        assert body[0] == f"$bof3-harness `context {name}`"
        assert f"[$bof3-harness `context {name}`]" in body[2]
        assert "## Routing" in text or "| Task |" in text
        assert "bof3-harness/references" in text
        rendered = render_context(root, name)
        assert rendered.strip()
    assert agent_context.main(["bof3-cleaner"]) == 0
