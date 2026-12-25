"""Familiars relationship projections: the cross-target export union.

``indexed_calls``/``outgoing_calls`` must present resolved (snapshot), cross-target
and unresolved edges as one view while keeping their provenance distinct, and
``unresolved_call_sites`` must attribute only uniquely-contained external targets.
These tests seed an in-memory index so the union is exercised end to end.
"""

from __future__ import annotations

import sqlite3
from pathlib import Path

from harness.familiars.indexed import (
    indexed_calls,
    outgoing_calls,
    unresolved_call_sites,
)
from harness.repository.models import Function, Target
from harness.repository.reverse_index import ReverseIndexRepository
from harness.repository.schema import create_schema

T = "emi/test/t/00"
U = "emi/test/u/00"
CALLER = f"{T}@80100000"


def _repository() -> ReverseIndexRepository:
    connection = sqlite3.connect(":memory:")
    create_schema(connection)
    return ReverseIndexRepository(connection, root=Path("/tmp"), owned=True)


def _seed_targets_and_functions(repository: ReverseIndexRepository) -> None:
    session = repository.session
    for tid in (T, U):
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
        (f"{T}@80100000", T, 0x80100000),
        (f"{T}@80100080", T, 0x80100080),
        (f"{U}@80110000", U, 0x80110000),
        (f"{U}@80110080", U, 0x80110080),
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


def _seed_union(repository: ReverseIndexRepository) -> None:
    """One edge of each provenance leaving CALLER."""
    _seed_targets_and_functions(repository)
    repository.insert_call(CALLER, f"{T}@80100080", 10)
    repository.insert_cross_target_calls(
        [(CALLER, f"{U}@80110000", 11, f"destination is the indexed function start {U}@80110000, uniquely attributed to {U}")]
    )
    repository.insert_unresolved_call(CALLER, 0x80110040, 12, "static_jal")
    repository.session.commit()


def _edge(call) -> tuple:
    return (call.caller, call.callee, call.callsite, call.destination_address, call.provenance)


def test_indexed_calls_unions_and_keeps_provenance_distinct():
    repository = _repository()
    _seed_union(repository)
    found = indexed_calls(repository, CALLER)
    assert [_edge(c) for c in found] == [
        (CALLER, f"{T}@80100080", 10, 0x80100080, "snapshot"),
        (CALLER, f"{U}@80110000", 11, 0x80110000, "cross-target"),
        (CALLER, None, 12, 0x80110040, "static_jal"),
    ]


def test_outgoing_calls_unions_resolved_cross_target_and_unresolved():
    repository = _repository()
    _seed_union(repository)
    found = {_edge(c) for c in outgoing_calls(repository, [CALLER])}
    assert found == {
        (CALLER, f"{T}@80100080", 10, 0x80100080, "snapshot"),
        (CALLER, f"{U}@80110000", 11, 0x80110000, "cross-target"),
        (CALLER, None, 12, 0x80110040, "static_jal"),
    }


def test_indexed_calls_incoming_includes_cross_target_into_selector():
    repository = _repository()
    _seed_targets_and_functions(repository)
    repository.insert_cross_target_calls(
        [(f"{U}@80110000", CALLER, 20, f"destination is the indexed function start {T}@80100000, uniquely attributed to {T}")]
    )
    repository.session.commit()
    incoming_edge = (f"{U}@80110000", CALLER, 20, 0x80100000, "cross-target")
    found = [_edge(c) for c in indexed_calls(repository, CALLER, incoming=True)]
    assert incoming_edge in found
    # Outgoing-only view must not surface the incoming edge.
    outgoing_view = [_edge(c) for c in indexed_calls(repository, CALLER, incoming=False)]
    assert incoming_edge not in outgoing_view


def test_unresolved_call_sites_attributes_unique_external_target():
    repository = _repository()
    _seed_targets_and_functions(repository)
    repository.insert_unresolved_call(CALLER, 0x80110040, 1, "static_jal")
    repository.insert_unresolved_call(CALLER, 0x80100040, 2, "static_jal")
    repository.session.commit()
    sites = {(s.caller, s.address, s.external) for s in unresolved_call_sites(repository)}
    # 0x80110040 lies only in u/00's range (external to the caller's t/00).
    assert (CALLER, 0x80110040, U) in sites
    # 0x80100040 lies inside the caller's own t/00 range, so it is not external.
    assert (CALLER, 0x80100040, None) in sites


def test_unresolved_call_sites_deduplicates_repeated_caller_address_pairs():
    repository = _repository()
    _seed_targets_and_functions(repository)
    repository.insert_unresolved_call(CALLER, 0x80110040, 1, "static_jal")
    repository.insert_unresolved_call(CALLER, 0x80110040, 2, "static_jal")
    repository.session.commit()
    sites = [s for s in unresolved_call_sites(repository) if s.address == 0x80110040]
    assert len(sites) == 1
    assert sites[0].external == U