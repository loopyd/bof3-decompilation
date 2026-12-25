from __future__ import annotations

from harness.familiars.cross_target import (
    AMBIGUOUS_OVERLAY,
    DESTINATION_NON_FUNCTION,
    DESTINATION_UNINDEXED,
    MID_FUNCTION_BRANCH,
    OUTSIDE_KNOWN_RANGES,
    CallFacts,
    resolve_and_dispose,
)

A = "a/00"
B = "b/00"
C = "c/00"
BASE_RANGES = {A: (0x80100000, 0x8010FFF0), B: (0x80110000, 0x8011FFF0), C: (0x80200000, 0x8020FFF0)}
BASE_STARTS = {A: frozenset({0x80100000}), B: frozenset({0x80110000, 0x80118000}), C: frozenset({0x80200000})}
BASE_SPANS = {
    A: [(0x80100000, 0x80100040)],
    B: [(0x80110000, 0x80110040), (0x80118000, 0x80118040)],
    C: [(0x80200000, 0x80200040)],
}
BASE_IDS = {
    A: {0x80100000: "a/00@80100000"},
    B: {0x80110000: "b/00@80110000", 0x80118000: "b/00@80118000"},
    C: {0x80200000: "c/00@80200000"},
}


def _facts(**overrides):
    return CallFacts(
        ranges=overrides.get("ranges", BASE_RANGES),
        starts=overrides.get("starts", BASE_STARTS),
        spans=overrides.get("spans", BASE_SPANS),
        function_ids=overrides.get("function_ids", BASE_IDS),
        symbol_evidence=overrides.get("symbol_evidence"),
        layout_provider=overrides.get("layout_provider"),
    )


def _run(facts, records):
    return resolve_and_dispose(facts, records)


CALLER = "a/00@80100000"


def test_resolves_unique_cross_target_start():
    resolved, disposed = _run(_facts(), [(CALLER, 0x80110000, 7, "static_jal")])
    assert disposed == ()
    assert len(resolved) == 1
    r = resolved[0]
    assert (r.caller, r.callsite, r.kind) == (CALLER, 7, "static_jal")
    assert r.callee == "b/00@80110000"
    assert "uniquely attributed to b/00" in r.basis


def test_ambiguous_overlay_beats_start_match():
    facts = _facts(
        ranges={**BASE_RANGES, "d/00": (0x80118000, 0x8020FFF0)},
    )
    resolved, disposed = _run(facts, [(CALLER, 0x80118000, 3, "static_jal")])
    assert resolved == ()
    assert len(disposed) == 1
    d = disposed[0]
    assert d.disposition == AMBIGUOUS_OVERLAY
    assert "b/00" in d.reason and "d/00" in d.reason


def test_outside_known_ranges():
    _, disposed = _run(_facts(), [(CALLER, 0x80300000, 1, "static_jal")])
    assert len(disposed) == 1
    assert disposed[0].disposition == OUTSIDE_KNOWN_RANGES


def test_destination_unindexed_from_symbol_evidence():
    facts = _facts(symbol_evidence={A: frozenset({0x80100800})})
    _, disposed = _run(facts, [(CALLER, 0x80100800, 1, "static_jal")])
    assert len(disposed) == 1
    assert disposed[0].disposition == DESTINATION_UNINDEXED
    assert "named function-kind symbol" in disposed[0].reason


def test_destination_non_function_without_evidence():
    _, disposed = _run(_facts(), [(CALLER, 0x80100800, 1, "static_jal")])
    assert len(disposed) == 1
    assert disposed[0].disposition == DESTINATION_NON_FUNCTION


def test_own_mid_function_branch():
    _, disposed = _run(_facts(), [(CALLER, 0x80100020, 1, "static_jal")])
    assert len(disposed) == 1
    assert disposed[0].disposition == MID_FUNCTION_BRANCH
    assert "own target" in disposed[0].reason


def test_external_mid_function_branch():
    _, disposed = _run(_facts(), [(CALLER, 0x80110020, 1, "static_jal")])
    assert len(disposed) == 1
    assert disposed[0].disposition == MID_FUNCTION_BRANCH
    assert "b/00" in disposed[0].reason


def test_external_gap_layout_evidence_is_unindexed():
    facts = _facts(layout_provider=lambda t: [(0x8011C000, 0x8011C040)] if t == B else [])
    _, disposed = _run(facts, [(CALLER, 0x8011C000, 1, "static_jal")])
    assert len(disposed) == 1
    assert disposed[0].disposition == DESTINATION_UNINDEXED
    assert "reviewed-layout function range" in disposed[0].reason


def test_external_gap_without_evidence_is_non_function():
    _, disposed = _run(_facts(), [(CALLER, 0x80114000, 1, "static_jal")])
    assert len(disposed) == 1
    assert disposed[0].disposition == DESTINATION_NON_FUNCTION


def test_external_gap_with_symbol_evidence_is_unindexed():
    facts = _facts(symbol_evidence={B: frozenset({0x80110800})})
    _, disposed = _run(facts, [(CALLER, 0x80110800, 1, "static_jal")])
    assert len(disposed) == 1
    assert disposed[0].disposition == DESTINATION_UNINDEXED
    assert "named function-kind symbol" in disposed[0].reason


def test_external_start_conflicting_with_own_span_is_not_resolved():
    facts = _facts(
        ranges={A: (0x80100000, 0x8010FFF0), B: (0x80110000, 0x8011FFF0), "e/00": (0x80100000, 0x801000FF)},
        starts={A: frozenset({0x80100000}), B: frozenset({0x80110000}), "e/00": frozenset({0x80100020})},
        spans={A: [(0x80100000, 0x80100040)], B: [(0x80110000, 0x80110040)], "e/00": [(0x80100020, 0x80100060)]},
        function_ids={A: {0x80100000: "a/00@80100000"}, B: {0x80110000: "b/00@80110000"}, "e/00": {0x80100020: "e/00@80100020"}},
    )
    resolved, disposed = _run(facts, [(CALLER, 0x80100020, 1, "static_jal")])
    assert resolved == ()
    assert len(disposed) == 1
    assert disposed[0].disposition == MID_FUNCTION_BRANCH
    assert "function start of e/00" in disposed[0].reason


def test_own_start_recorded_unresolved_resolves_defensively():
    resolved, disposed = _run(_facts(), [(CALLER, 0x80100000, 1, "static_jal")])
    assert disposed == ()
    assert len(resolved) == 1
    assert resolved[0].callee == "a/00@80100000"
    assert "caller's own target" in resolved[0].basis


def test_generation_change_reclassifies_the_same_record():
    # Generation 1: 0x80110000 is an indexed function start in b/00, so the
    # record resolves cross-target.
    record = [(CALLER, 0x80110000, 5, "static_jal")]
    resolved, disposed = _run(_facts(), record)
    assert disposed == ()
    assert len(resolved) == 1
    assert resolved[0].callee == "b/00@80110000"
    # Generation change: b/00 no longer carries the 0x80110000 start while the
    # address stays inside its indexed span. Nothing stale may survive: the same
    # record must be reclassified from the current facts alone.
    shifted = _facts(starts={**BASE_STARTS, B: frozenset({0x80118000})})
    resolved2, disposed2 = _run(shifted, record)
    assert resolved2 == ()
    assert len(disposed2) == 1
    assert disposed2[0].disposition == MID_FUNCTION_BRANCH
    assert "b/00" in disposed2[0].reason


def test_layout_provider_is_lazy_and_memoized():
    calls = []

    def provider(target):
        calls.append(target)
        return [(0x8011C000, 0x8011C040)]

    facts = _facts(layout_provider=provider)
    _, disposed = _run(
        facts,
        [(CALLER, 0x8011C000, 1, "static_jal"), (CALLER, 0x8011C020, 2, "static_jal")],
    )
    assert calls == [B]
    assert {d.disposition for d in disposed} == {DESTINATION_UNINDEXED}