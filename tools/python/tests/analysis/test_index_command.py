from argparse import Namespace
from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import sqlite3

from harness.repository.reverse_index import ReverseIndexRepository
import subprocess
from typing import Any, cast

import pytest

from harness.commands import analysis_readiness, index


def test_analysis_readiness_reports_unavailable_facts_without_index(
    tmp_path: Path, monkeypatch
) -> None:
    monkeypatch.setattr(
        analysis_readiness,
        "load_target_manifests",
        lambda _root, _connection=None, _target=None, **_kwargs: {
            "emi/test/archive/00": object()
        },
    )
    monkeypatch.setattr(
        analysis_readiness,
        "project_status",
        lambda _root, target, **_kwargs: {"target": target, "fresh": False},
    )
    monkeypatch.setattr(
        analysis_readiness,
        "_summaries",
        lambda *_args: (_ for _ in ()).throw(FileNotFoundError("missing index")),
    )

    payload = analysis_readiness.readiness(tmp_path)

    assert payload["schema"] == "bof3.analysis-readiness/v3"
    assert payload["ready"] is False
    assert payload["stale_facts"] == {
        "count": 2,
        "targets": ["emi/test/archive/00"],
        "index": True,
    }
    summaries = payload["summaries"]
    assert isinstance(summaries, dict)
    assert summaries["naming"] == {
        "available": False,
        "error": "missing index",
    }
    assert payload["recovery"] == "bin/harness analysis index"


def test_analysis_readiness_includes_naming_type_macro_facts(
    tmp_path: Path, monkeypatch
) -> None:
    monkeypatch.setattr(
        analysis_readiness,
        "load_target_manifests",
        lambda _root, _connection=None, _target=None, **_kwargs: {
            "emi/test/archive/00": object()
        },
    )
    monkeypatch.setattr(
        analysis_readiness,
        "project_status",
        lambda _root, target, **_kwargs: {"target": target, "fresh": True},
    )
    summaries = {
        concern: {"inventory_count": 0} for concern in ("naming", "types", "macros")
    }
    monkeypatch.setattr(analysis_readiness, "_summaries", lambda *_args: summaries)

    payload = analysis_readiness.readiness(tmp_path, "emi/test/archive/00")

    assert payload["ready"] is True
    assert payload["stale_facts"] == {"count": 0, "targets": [], "index": False}
    assert payload["summaries"] == summaries
    assert payload["recovery"] is None


def test_analysis_readiness_summary_filters_all_counts_to_target(
    tmp_path: Path, monkeypatch
) -> None:
    database = sqlite3.connect(":memory:")
    database.row_factory = sqlite3.Row
    for table in ("type_fields", "type_usages", "type_conflicts", "macro_uses"):
        database.execute(f"CREATE TABLE {table} (target_id TEXT)")
    database.execute("CREATE TABLE type_declarations (target_id TEXT, diagnostic TEXT)")
    database.execute("CREATE TABLE macro_definitions (owner_target TEXT)")
    database.execute("CREATE TABLE macro_templates (owner_target TEXT)")
    for target in ("a", "a", "b"):
        database.execute("INSERT INTO type_declarations VALUES (?, NULL)", (target,))
        database.execute("INSERT INTO type_fields VALUES (?)", (target,))
        database.execute("INSERT INTO type_usages VALUES (?)", (target,))
        database.execute("INSERT INTO type_conflicts VALUES (?)", (target,))
        database.execute("INSERT INTO macro_definitions VALUES (?)", (target,))
        database.execute("INSERT INTO macro_uses VALUES (?)", (target,))
        database.execute("INSERT INTO macro_templates VALUES (?)", (target,))
    database.execute("INSERT INTO macro_definitions VALUES ('__shared__')")
    database.execute("INSERT INTO macro_templates VALUES ('__shared__')")
    database.execute("UPDATE type_declarations SET diagnostic='x' WHERE rowid=1")
    database.commit()
    monkeypatch.setattr(
        analysis_readiness,
        "connect",
        lambda _root: ReverseIndexRepository.from_sqlite(database),
    )

    class Debt:
        def to_rows(self):
            return {"raw_functions": ["a:x", "b:y"], "raw_data": []}

    monkeypatch.setattr(analysis_readiness, "collect_naming_debt", lambda *_: Debt())
    summary = cast(
        dict[str, Any],
        analysis_readiness._summaries(
            tmp_path,
            cast(
                Any,
                {
                    "a": Namespace(sources=()),
                    "b": Namespace(sources=()),
                },
            ),
            ["a"],
            False,
        ),
    )

    assert summary["naming"]["inventory_count"] == 1
    assert summary["naming"]["debt"] == {"raw_functions": 1, "raw_data": 0}
    assert summary["types"] == {
        "inventory_count": 2,
        "field_count": 2,
        "usage_count": 2,
        "conflict_count": 2,
        "diagnostic_count": 1,
    }
    assert summary["macros"] == {
        "inventory_count": 3,
        "use_count": 2,
        "template_count": 3,
    }


def test_analysis_readiness_default_output_has_strict_bounds(monkeypatch) -> None:
    payload = {
        "schema": "bof3.analysis-readiness/v3",
        "ready": True,
        "summaries": {
            concern: {"inventory_count": 0} for concern in ("naming", "types", "macros")
        },
    }
    monkeypatch.setattr(analysis_readiness, "readiness", lambda *_args: payload)
    output = io.StringIO()
    with redirect_stdout(output):
        assert (
            analysis_readiness.run(
                Namespace(root=Path("."), target=None, detail="summary")
            )
            == 0
        )
    encoded = output.getvalue().encode()
    assert json.loads(encoded)["summaries"]["types"]["inventory_count"] == 0
    assert len(encoded) <= 1024
    assert encoded.count(b"\n") <= 40


def test_analysis_readiness_live_target_output_ceiling() -> None:
    root = Path(__file__).parents[4]
    result = subprocess.run(
        [
            root / "bin/harness",
            "analysis",
            "readiness",
            "emi/battle/batl_re2/01",
        ],
        cwd=root,
        capture_output=True,
        check=False,
    )
    assert result.returncode == 0, result.stderr.decode()
    assert json.loads(result.stdout)["result"]["schema"] == "bof3.analysis-readiness/v3"
    assert len(result.stdout) <= 2_500
    assert result.stdout.count(b"\n") <= 100


def test_stale_snapshots_are_reanalyzed_before_rebuild(
    tmp_path: Path, monkeypatch
) -> None:
    calls: list[tuple[str, str]] = []
    monkeypatch.setattr(
        index,
        "load_target_manifests",
        lambda _root, _connection=None, _target=None, **_kwargs: {
            "fresh": object(),
            "stale/a": object(),
            "stale/b": object(),
        },
    )
    recovered: set[str] = set()
    monkeypatch.setattr(
        index,
        "status",
        lambda _root, target, **_kwargs: {
            "fresh": target == "fresh" or target in recovered
        },
    )

    def analyze(_root: Path, target: str) -> None:
        calls.append(("analyze", target))
        recovered.add(target)

    monkeypatch.setattr(index, "analyze_project", analyze)

    def rebuild(_root: Path) -> Path:
        calls.append(("rebuild", "index"))
        output = tmp_path / "out/index/reverse.sqlite"
        output.parent.mkdir(parents=True)
        output.touch()
        return output

    monkeypatch.setattr(index, "rebuild", rebuild)

    assert index.run(Namespace(root=tmp_path)) == 0
    assert calls == [
        ("analyze", "stale/a"),
        ("analyze", "stale/b"),
        ("rebuild", "index"),
    ]


def test_fresh_targets_are_not_rechecked(tmp_path: Path, monkeypatch) -> None:
    calls = {"fresh": 0}
    rebuilt = False
    monkeypatch.setattr(
        index,
        "load_target_manifests",
        lambda _root, _connection=None, _target=None, **_kwargs: {
            "fresh": object(),
            "stale": object(),
        },
    )

    def status(_root: Path, target: str, **_kwargs) -> dict[str, bool]:
        if target == "fresh":
            calls["fresh"] += 1
            return {"fresh": calls["fresh"] == 1}
        return {"fresh": False}

    monkeypatch.setattr(index, "status", status)
    monkeypatch.setattr(index, "analyze_project", lambda *_args, **_kwargs: None)

    def rebuild(_root: Path) -> Path:
        nonlocal rebuilt
        rebuilt = True
        return tmp_path / "out/index/reverse.sqlite"

    monkeypatch.setattr(index, "rebuild", rebuild)
    with pytest.raises(ValueError, match="stale targets: stale"):
        index.run(Namespace(root=tmp_path))
    assert calls["fresh"] == 1
    assert rebuilt is False


def test_fresh_snapshots_and_index_are_not_rebuilt(tmp_path: Path, monkeypatch) -> None:
    manifests = {"fresh/a": object(), "fresh/b": object()}
    status_calls: list[str] = []
    rebuilt = False
    connection = sqlite3.connect(":memory:")
    monkeypatch.setattr(index, "load_target_manifests", lambda _root: manifests)

    def fresh(_root: Path, target: str, *, manifest, **_kwargs) -> dict[str, bool]:
        assert manifest is manifests[target]
        status_calls.append(target)
        return {"fresh": True}

    monkeypatch.setattr(index, "status", fresh)
    monkeypatch.setattr(index, "connect", lambda _root, *, manifests: connection)
    monkeypatch.setattr(
        index, "index_path", lambda root: root / "out/index/reverse.sqlite"
    )

    def forbidden_rebuild(_root: Path) -> Path:
        nonlocal rebuilt
        rebuilt = True
        raise AssertionError("a fresh index must not rebuild")

    monkeypatch.setattr(index, "rebuild", forbidden_rebuild)

    output = io.StringIO()
    with redirect_stdout(output):
        assert index.run(Namespace(root=tmp_path)) == 0
    assert status_calls == ["fresh/a", "fresh/b"]
    assert json.loads(output.getvalue())["path"] == "out/index/reverse.sqlite"
    assert rebuilt is False


def test_missing_index_is_rebuilt_despite_fresh_snapshots(
    tmp_path: Path, monkeypatch
) -> None:
    monkeypatch.setattr(
        index, "load_target_manifests", lambda _root: {"fresh": object()}
    )
    monkeypatch.setattr(index, "status", lambda *_args, **_kwargs: {"fresh": True})
    monkeypatch.setattr(
        index,
        "connect",
        lambda *_args, **_kwargs: (_ for _ in ()).throw(FileNotFoundError()),
    )
    output = tmp_path / "out/index/reverse.sqlite"
    output.parent.mkdir(parents=True)
    monkeypatch.setattr(index, "rebuild", lambda _root: output)

    assert index.run(Namespace(root=tmp_path)) == 0


def test_unrecoverable_stale_target_refuses_rebuild(
    tmp_path: Path, monkeypatch
) -> None:
    rebuilt = False
    monkeypatch.setattr(
        index, "load_target_manifests", lambda _root: {"stale": object()}
    )
    monkeypatch.setattr(index, "status", lambda *_args, **_kwargs: {"fresh": False})
    monkeypatch.setattr(index, "analyze_project", lambda *_args, **_kwargs: None)

    def rebuild(_root: Path) -> Path:
        nonlocal rebuilt
        rebuilt = True
        return tmp_path / "out/index/reverse.sqlite"

    monkeypatch.setattr(index, "rebuild", rebuild)

    with pytest.raises(ValueError, match="stale targets: stale"):
        index.run(Namespace(root=tmp_path))
    assert rebuilt is False
