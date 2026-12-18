"""Callsite shortfall decision for the linked callsite proof."""

from __future__ import annotations

from harness.match.callsites import _shortfall_explained


def test_a_full_roster_has_no_shortfall() -> None:
    assert _shortfall_explained(proven=2, authored=2, compiled=1) is True


def test_full_compiled_coverage_explains_a_tail_merge() -> None:
    # Two authored call lines tail-merged by the compiler into the single
    # compiled callsite the proof confirmed.
    assert _shortfall_explained(proven=1, authored=2, compiled=1) is True


def test_unproven_compiled_calls_do_not_explain_the_shortfall() -> None:
    assert _shortfall_explained(proven=1, authored=2, compiled=2) is False
    assert _shortfall_explained(proven=0, authored=1, compiled=1) is False
