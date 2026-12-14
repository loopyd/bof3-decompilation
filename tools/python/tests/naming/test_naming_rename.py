"""Rename transaction: the dry-run plan and its refusals."""

from __future__ import annotations

import textwrap
from pathlib import Path

import pytest

from harness.naming import rename


OLD = "raiseFlag4AndInvokeHelperX_80100000"


def _target(
    root: Path,
    target: str,
    sources: list[str],
    rows: tuple[str, ...] = (OLD, "otherExisting"),
    *,
    load_address: int = 0x80100000,
) -> None:
    directory = root / "config" / "targets" / target
    directory.mkdir(parents=True)
    claims = "".join(f'    "{source}",\n' for source in sources)
    (directory / "target.toml").write_text(
        textwrap.dedent(
            f"""\
            schema = "harness.target/v2"
            id = "{target}"
            disc_id = "SLUS_004.22"
            kind = "executable"
            source_dir = "src/bof3/battle"
            binary = "out/binaries/{target}.bin"
            splat = "config/targets/{target}/splat.yaml"
            load_address = 0x{load_address:08X}
            sources = [
            {claims}]
            """
        ),
        encoding="utf-8",
    )
    (directory / "symbols.txt").write_text(
        "".join(
            f"{name} = 0x{load_address + 4 * index:08X};\n"
            for index, name in enumerate(rows)
        ),
        encoding="utf-8",
    )
    binary = root / f"out/binaries/{target}.bin"
    binary.parent.mkdir(parents=True, exist_ok=True)
    binary.write_bytes(bytes(8))
    (directory / "splat.yaml").write_text(
        f"segments:\n  - type: code\n    start: 0\n    vram: 0x{load_address:08X}\n"
        f"    subsegments:\n      - [0, c, {rows[0]}]\n  - [8]\n",
        encoding="utf-8",
    )


def _repo(tmp_path: Path) -> Path:
    root = tmp_path
    _target(root, "exe/game", [f"src/bof3/battle/{OLD}.c"])
    source = root / "src" / "bof3" / "battle" / f"{OLD}.c"
    source.parent.mkdir(parents=True)
    source.write_text(f"void {OLD}(void) {{}}\n", encoding="utf-8")
    return root


def _plan(root: Path, new: str) -> dict:
    return rename.plan_report(root, "exe/game", OLD, new)


def test_dry_run_names_every_surface_and_writes_nothing(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    before = (root / "src" / "bof3" / "battle" / f"{OLD}.c").read_text()
    payload = _plan(root, "stateRaiseFlag4")
    assert payload["passed"] is True, payload["refusals"]
    assert {row["file"] for row in payload["edits"]} == {
        f"src/bof3/battle/{OLD}.c",
        "config/targets/exe/game/splat.yaml",
        "config/targets/exe/game/symbols.txt",
        "config/targets/exe/game/target.toml",
    }
    assert payload["renames"] == [
        {
            "from": f"src/bof3/battle/{OLD}.c",
            "to": "src/bof3/battle/stateRaiseFlag4.c",
        }
    ]
    assert (root / "src" / "bof3" / "battle" / f"{OLD}.c").read_text() == before


def test_schema_violation_refuses_the_name(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    assert [row["code"] for row in _plan(root, "BadName")["refusals"]] == ["schema"]
    assert [row["code"] for row in _plan(root, "aBcDeFgHi")["refusals"]] == ["schema"]


def test_existing_map_row_collides(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    assert [row["code"] for row in _plan(root, "otherExisting")["refusals"]] == [
        "collision"
    ]


def test_unknown_symbol_is_refused(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    payload = rename.plan_report(root, "exe/game", "absentRow", "stateRaiseFlag4")
    assert [row["code"] for row in payload["refusals"]] == ["symbol"]


def test_equal_spellings_are_refused(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    assert [row["code"] for row in _plan(root, OLD)["refusals"]] == ["no-op"]


def test_shared_map_claim_refuses_the_rename(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    shared = root / "config" / "targets" / "shared"
    shared.mkdir(parents=True)
    (shared / "symbols.txt").write_text(f"{OLD} = 0x80100000;\n", encoding="utf-8")
    assert [row["code"] for row in _plan(root, "stateRaiseFlag4")["refusals"]] == [
        "shared"
    ]


def test_cross_target_name_is_recorded_and_allowed(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    _target(
        root,
        "exe/other",
        ["src/bof3/battle/other.c"],
        rows=("otherRow", "stateRaiseFlag4"),
    )
    other = root / "src" / "bof3" / "battle" / "other.c"
    other.write_text("void stateRaiseFlag4(void) {}\n", encoding="utf-8")
    payload = _plan(root, "stateRaiseFlag4")
    assert payload["passed"] is True, payload["refusals"]
    # One source parent carries the same roles in each overlay, so the spelling is
    # shared and the pairing is recorded instead of refused.
    assert [row["target"] for row in payload["shared_with"]] == ["exe/other"]
    assert payload["shared_with"][0]["bytes"] in {"identical", "different"}


def test_batch_plan_names_every_row(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    _target(root, "exe/other", ["src/bof3/battle/other.c"], rows=("otherRow",))
    (root / "src" / "bof3" / "battle" / "other.c").write_text(
        "void otherRow(void) {}\n", encoding="utf-8"
    )
    payload = rename.plan_batch(
        root,
        [
            {"target": "exe/game", "old": OLD, "new": "stateRaiseFlag4"},
            {
                "new": "sharedRow",
                "members": [
                    {"target": "exe/game", "old": OLD},
                    {"target": "exe/other", "old": "otherRow"},
                ],
            },
        ],
    )
    assert payload["action"] == "batch"
    assert payload["applied"] is False
    assert {record["scope"]["new"] for record in payload["records"]} == {
        "stateRaiseFlag4",
        "sharedRow",
    }
    assert payload["passed"] is True, payload["refusals"]


def test_batch_plan_refuses_a_malformed_row(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    with pytest.raises(ValueError):
        rename.plan_batch(root, [{"target": "exe/game", "old": OLD}])


def test_group_rename_dry_run_names_every_member(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    _target(root, "exe/other", ["src/bof3/battle/other.c"], rows=("otherRow",))
    other = root / "src/bof3/battle" / "other.c"
    other.write_text("void otherRow(void) {}\n", encoding="utf-8")
    payload = rename.plan_group(
        root, "stateRaiseFlag4", [("exe/game", OLD), ("exe/other", "otherRow")]
    )
    assert payload["action"] == "rename-group"
    assert payload["passed"] is True, payload["refusals"]
    assert {m["scope"]["target"] for m in payload["members"]} == {
        "exe/game",
        "exe/other",
    }
    assert (root / "src" / "bof3" / "battle" / f"{OLD}.c").is_file()


def test_group_rename_records_an_outside_owner(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    _target(root, "exe/other", ["src/bof3/battle/other.c"], rows=("otherRow",))
    _target(
        root,
        "exe/third",
        ["src/bof3/battle/third.c"],
        rows=("outsideRow", "stateRaiseFlag4"),
    )
    for name in ("other.c", "third.c"):
        (root / "src" / "bof3" / "battle" / name).write_text(
            "void held(void) {}\n", encoding="utf-8"
        )
    payload = rename.plan_group(
        root, "stateRaiseFlag4", [("exe/game", OLD), ("exe/other", "otherRow")]
    )
    assert payload["passed"] is True, payload["refusals"]
    assert {member["scope"]["target"] for member in payload["members"]} == {
        "exe/game",
        "exe/other",
    }


def test_foreign_consumer_without_residency_refuses_the_transaction(
    tmp_path: Path,
) -> None:
    root = _repo(tmp_path)
    _target(
        root,
        "exe/other",
        ["src/bof3/battle/other.c"],
        rows=("otherTargetRow",),
        load_address=0x80200000,
    )
    other = root / "src" / "bof3" / "battle" / "other.c"
    other.write_text(
        f"extern void {OLD}(void);\nvoid otherConsumer(void) {{ {OLD}(); }}\n",
        encoding="utf-8",
    )
    plan = rename._resolve(root, "exe/game", OLD, "stateRaiseFlag4")
    assert not plan.passed
    assert plan.foreign == {}
    assert plan.refused_foreign == {
        "exe/other": {
            "files": ["src/bof3/battle/other.c"],
            "reason": "foreign game-code residency is not established for all loads",
        }
    }


def test_a_failed_write_restores_every_captured_byte(tmp_path: Path) -> None:
    root = _repo(tmp_path)
    owned = root / "src/bof3/battle" / f"{OLD}.c"
    manifest = root / "config/targets/exe/game/target.toml"
    paths = (
        owned,
        manifest,
        manifest.with_name("symbols.txt"),
        manifest.with_name("splat.yaml"),
    )
    before = {path: path.read_bytes() for path in paths}
    plan = rename._resolve(root, "exe/game", OLD, "stateRaiseFlag4")
    journal = rename._Journal(root)
    rename._write(plan, plan.old, plan.new, journal)
    renamed = owned.with_name("stateRaiseFlag4.c")
    assert renamed.is_file() and not owned.exists()
    journal.rollback()
    assert not renamed.exists()
    assert {path: path.read_bytes() for path in paths} == before


def _data_target(root: Path, target: str, address: int = 0x80100010) -> Path:
    """A target that maps one data cell and claims no source, so it needs no binary."""
    directory = root / "config" / "targets" / target
    directory.mkdir(parents=True)
    (directory / "target.toml").write_text(
        textwrap.dedent(
            f"""\
            schema = "harness.target/v2"
            id = "{target}"
            disc_id = "SLUS_004.22"
            kind = "executable"
            source_dir = "src/bof3/battle"
            binary = "out/binaries/{target}.bin"
            splat = "config/targets/{target}/splat.yaml"
            load_address = 0x80010000
            sources = [
                "src/bof3/battle/keep{target.replace("/", "_")}.c",
            ]
            """
        ),
        encoding="utf-8",
    )
    kept = root / "src" / "bof3" / "battle" / f"keep{target.replace('/', '_')}.c"
    kept.parent.mkdir(parents=True, exist_ok=True)
    kept.write_text(
        f"void keep{target.replace('/', '_')}(void) {{}}\n", encoding="utf-8"
    )
    (directory / "symbols.txt").write_text(
        f"D_{address:08X} = 0x{address:08X};\n", encoding="utf-8"
    )
    (directory / "splat.yaml").write_text(
        f"- [0x{address:08X}, data, D_{address:08X}]\n", encoding="utf-8"
    )
    return directory / "symbols.txt"


def test_a_group_write_failure_restores_every_member(
    tmp_path: Path, monkeypatch
) -> None:
    root = tmp_path
    first_map = _data_target(root, "exe/a")
    second_map = _data_target(root, "exe/b")
    before_first, before_second = first_map.read_text(), second_map.read_text()
    old = "D_80100010"

    from harness.naming import combined

    real_write = combined.publish_verified_bytes
    calls = {"count": 0}

    def failing_write(root, name, content, **kwargs):
        calls["count"] += 1
        if calls["count"] == 2:
            raise OSError("second member fails")
        return real_write(root, name, content, **kwargs)

    # This fixture tests publication rollback, not discovery against shipped media.
    monkeypatch.setattr(
        rename,
        "_guarded_route",
        lambda root, plans, **kwargs: {
            "fixture": {
                "owned_composition": rename.compose_owned_rename_plans(root, plans)
            }
        },
    )
    monkeypatch.setattr(rename, "verify_census_current", lambda root, census: None)
    monkeypatch.setattr(combined, "publish_verified_bytes", failing_write)
    payload = rename.apply_group(root, "sharedCell", [("exe/a", old), ("exe/b", old)])
    assert payload["applied"] is False
    assert calls["count"] >= 2
    # The first member was renamed before the second failed; the group restores it.
    assert first_map.read_text() == before_first
    assert second_map.read_text() == before_second
