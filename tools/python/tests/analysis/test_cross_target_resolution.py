from __future__ import annotations

import hashlib
import sqlite3
from pathlib import Path

from harness.analysis.index import connect_status, rebuild
from harness.analysis.index_build import _resolve_cross_target_calls
from harness.analysis.project import prepare_target
from harness.analysis.snapshot import (
    SNAPSHOT_SCHEMA,
    AnalysisSnapshot,
    SnapshotFunction,
    SnapshotUnresolvedCall,
    snapshot_path,
    write_snapshot,
)
from harness.repository.models import Function, Target, UnresolvedCall
from harness.repository.reverse_index import ReverseIndexRepository
from harness.repository.schema import create_schema

A = "emi/test/cross/alpha/00"
B = "emi/test/cross/beta/00"
C = "emi/test/cross/gamma/00"
CALLER = f"{A}@80100000"

# (callsite, destination, expected disposition or None when cross-target resolved)
UNRESOLVED = [
    (1, 0x80110000, None),  # function start in uniquely attributed B -> resolved
    (2, 0x80100040, "destination-non-function"),  # own-target gap, no evidence
    (3, 0x80110040, "ambiguous-overlay"),  # inside B and C ranges
    (4, 0x80300000, "outside-known-ranges"),
]


def _repository() -> ReverseIndexRepository:
    connection = sqlite3.connect(":memory:")
    create_schema(connection)
    return ReverseIndexRepository(connection, root=Path("/tmp"), owned=True)


def _seed(repository: ReverseIndexRepository) -> None:
    session = repository.session
    for tid in ("t", "u", "v"):
        session.add(
            Target(
                id=tid,
                binary="b",
                binary_sha256="x",
                load_address=0,
                engine="rizin",
                engine_version="1",
                snapshot="s",
                snapshot_sha256="h",
            )
        )
    session.commit()
    for fid, tid, address in (
        ("t@80100000", "t", 0x80100000),
        ("t@80100080", "t", 0x80100080),
        ("u@80110000", "u", 0x80110000),
        ("u@80110080", "u", 0x80110080),
        ("v@80110040", "v", 0x80110040),
    ):
        session.add(
            Function(
                id=fid,
                target_id=tid,
                address=address,
                size=16,
                name=fid,
                analyzer_sha256="a",
                reviewed=0,
                lifted=0,
                lift_status="unlifted",
                instruction_count=1,
                contains_data=0,
            )
        )
    session.commit()
    session.add_all(
        UnresolvedCall(
            caller="t@80100000", target_address=address, callsite=callsite, kind="static_jal"
        )
        for callsite, address, _ in UNRESOLVED
    )
    session.commit()


def test_merge_resolves_cross_target_and_disposes_the_rest() -> None:
    repository = _repository()
    _seed(repository)
    _resolve_cross_target_calls(repository, Path("/tmp"), {})
    repository.session.commit()

    cross = repository.export_cross_target_calls()
    assert cross == [
        {"caller": "t@80100000", "callee": "u@80110000", "callsite": 1}
    ]

    dispositions = {
        row.callsite: row.disposition
        for row in repository.entities(UnresolvedCall)
    }
    assert 1 not in dispositions  # resolved record removed from unresolved
    assert dispositions[2] == "destination-non-function"
    assert dispositions[3] == "ambiguous-overlay"
    assert dispositions[4] == "outside-known-ranges"
    assert repository.undispositioned_unresolved_count() == 0
    counts = {row["disposition"]: row["n"] for row in repository.disposition_counts()}
    assert counts == {
        "destination-non-function": 1,
        "ambiguous-overlay": 1,
        "outside-known-ranges": 1,
    }


def _base_types(root: Path) -> None:
    path = root / "include/base/types.h"
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists():
        path.write_text(
            "typedef unsigned char bool;\ntypedef signed char s8;\n"
            "typedef signed short s16;\ntypedef signed int s32;\n"
            "typedef signed long long s64;\ntypedef unsigned char u8;\n"
            "typedef unsigned short u16;\ntypedef unsigned int u32;\n"
            "typedef unsigned long long u64;\ntypedef float f32;\n"
            "typedef double f64;\n",
            encoding="utf-8",
        )


def _write_target(
    root: Path,
    tid: str,
    load_address: int,
    functions: tuple[tuple[int, str], ...],
    unresolved: tuple[tuple[str, int, int], ...],
) -> Path:
    binary = root / "out/binaries" / f"{tid}.bin"
    binary.parent.mkdir(parents=True, exist_ok=True)
    binary.write_bytes(b"\0" * 512)
    config = root / "config/targets" / tid
    config.mkdir(parents=True, exist_ok=True)
    (config / "target.toml").write_text(
        "schema = 'harness.target/v2'\n"
        f"id = '{tid}'\nkind = 'emi'\nload_address = 0x{load_address:x}\n"
        f"source_dir = 'src/{tid}'\n"
        f"binary = 'out/binaries/{tid}.bin'\n"
        f"splat = 'config/targets/{tid}/splat.yaml'\n",
        encoding="utf-8",
    )
    (config / "splat.yaml").write_text("segments: []\n", encoding="utf-8")
    (config / "symbols.txt").write_text(
        "".join(f"{name} = 0x{address:x};\n" for address, name in functions),
        encoding="utf-8",
    )
    project = prepare_target(root, tid)
    snapshot = AnalysisSnapshot(
        schema=SNAPSHOT_SCHEMA,
        target=tid,
        engine={"name": "rizin", "version": "test"},
        inputs={
            "binary_sha256": hashlib.sha256(binary.read_bytes()).hexdigest(),
            "replay_sha256": project.replay_sha256,
        },
        functions=tuple(
            SnapshotFunction(
                id=f"{tid}@{address:x}",
                address=address,
                analyzer_size=16,
                analyzer_name=name,
                exact_sha256="a" * 64,
            )
            for address, name in functions
        ),
        calls=(),
        unresolved_calls=tuple(
            SnapshotUnresolvedCall(
                caller=caller, target_address=target, callsite=callsite, kind="static_jal"
            )
            for caller, target, callsite in unresolved
        ),
    )
    write_snapshot(snapshot, snapshot_path(root, tid))
    return binary


def _seed_index(root: Path) -> None:
    _base_types(root)
    sdk = root / "config/sdk"
    sdk.mkdir(parents=True, exist_ok=True)
    (sdk / "psyq.txt").write_text("", encoding="utf-8")
    _write_target(
        root,
        A,
        0x80100000,
        ((0x80100000, "func_80100000"), (0x80100080, "func_80100080")),
        tuple((CALLER, target, callsite) for callsite, target, _ in UNRESOLVED),
    )
    _write_target(
        root,
        B,
        0x80110000,
        ((0x80110000, "func_80110000"), (0x80110080, "func_80110080")),
        (),
    )
    _write_target(
        root,
        C,
        0x80110040,
        ((0x80110040, "func_80110040"),),
        (),
    )


def _dispositions(root: Path) -> dict[int, str | None]:
    with connect_status(root) as repository:
        return {
            row.callsite: row.disposition
            for row in repository.entities(UnresolvedCall)
            if row.caller == CALLER
        }


def _cross_calls(root: Path) -> list[dict]:
    with connect_status(root) as repository:
        return repository.export_cross_target_calls()


def test_rebuild_resolves_cross_target_and_persists_dispositions(tmp_path: Path) -> None:
    root = tmp_path
    _seed_index(root)
    rebuild(root)

    assert _cross_calls(root) == [
        {"caller": CALLER, "callee": f"{B}@80110000", "callsite": 1}
    ]
    dispositions = _dispositions(root)
    assert 1 not in dispositions
    assert dispositions[2] == "destination-non-function"
    assert dispositions[3] == "ambiguous-overlay"
    assert dispositions[4] == "outside-known-ranges"


def test_resolution_recomputes_when_generation_changes(tmp_path: Path) -> None:
    root = tmp_path
    _seed_index(root)
    rebuild(root)
    assert _dispositions(root)[3] == "ambiguous-overlay"

    # Generation change: narrowing B so its range no longer covers 0x80110040
    # leaves C as the unique attribution, and 0x80110040 is C's function start.
    _write_target(root, B, 0x80110000, ((0x80110000, "func_80110000"),), ())
    rebuild(root)

    cross = _cross_calls(root)
    assert {"caller": CALLER, "callee": f"{C}@80110040", "callsite": 3} in cross
    dispositions = _dispositions(root)
    assert 3 not in dispositions
    assert dispositions[2] == "destination-non-function"
    assert dispositions[4] == "outside-known-ranges"