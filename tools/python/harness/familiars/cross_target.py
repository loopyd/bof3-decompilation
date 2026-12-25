"""Cross-target resolution and disposition projections over indexed call facts."""

from __future__ import annotations

from bisect import bisect_right
from collections.abc import Callable, Iterable, Mapping, Sequence

from harness.common.models import HarnessRecord, dataclass

AMBIGUOUS_OVERLAY = "ambiguous-overlay"
MID_FUNCTION_BRANCH = "mid-function-branch"
DESTINATION_UNINDEXED = "destination-unindexed"
DESTINATION_NON_FUNCTION = "destination-non-function"
OUTSIDE_KNOWN_RANGES = "outside-known-ranges"


@dataclass(frozen=True, slots=True)
class ResolvedCrossTarget(HarnessRecord):
    """An unresolved call resolved to a function start in another target."""

    caller: str
    target_address: int
    callsite: int
    kind: str
    callee: str
    basis: str


@dataclass(frozen=True, slots=True)
class DisposedUnresolvedCall(HarnessRecord):
    """An unresolved call that stays unresolved, with its definitive category."""

    caller: str
    target_address: int
    callsite: int
    kind: str
    disposition: str
    reason: str


class CallFacts:
    """Indexed call-site facts used for cross-target attribution."""

    def __init__(
        self,
        *,
        ranges: Mapping[str, tuple[int, int]],
        starts: Mapping[str, frozenset[int]],
        spans: Mapping[str, Sequence[tuple[int, int]]],
        function_ids: Mapping[str, Mapping[int, str]],
        symbol_evidence: Mapping[str, frozenset[int]] | None = None,
        layout_provider: Callable[[str], Sequence[tuple[int, int]]] | None = None,
    ) -> None:
        self.ranges = ranges
        self.starts = starts
        self.spans = {target: sorted(value) for target, value in spans.items()}
        self.function_ids = function_ids
        self.symbol_evidence = symbol_evidence or {}
        self._layout_provider = layout_provider
        self._layout_cache: dict[str, Sequence[tuple[int, int]]] = {}

    def contains(self, target: str, address: int) -> bool:
        lo, hi = self.ranges[target]
        return lo <= address <= hi

    def layout_ranges(self, target: str) -> Sequence[tuple[int, int]]:
        cached = self._layout_cache.get(target)
        if cached is None:
            cached = (
                sorted(self._layout_provider(target))
                if self._layout_provider is not None
                else ()
            )
            self._layout_cache[target] = cached
        return cached

    def _in_intervals(
        self, intervals: Sequence[tuple[int, int]], address: int
    ) -> bool:
        index = bisect_right(intervals, (address, float("inf"))) - 1
        return index >= 0 and intervals[index][0] <= address < intervals[index][1]

    def in_span(self, target: str, address: int) -> bool:
        return self._in_intervals(self.spans.get(target, ()), address)

    def in_layout(self, target: str, address: int) -> bool:
        return self._in_intervals(self.layout_ranges(target), address)

    def function_evidence(self, target: str, address: int) -> str | None:
        if address in self.symbol_evidence.get(target, frozenset()):
            return "a named function-kind symbol"
        if self.in_layout(target, address):
            return "a reviewed-layout function range"
        return None


def resolve_and_dispose(
    facts: CallFacts, records: Iterable[tuple[str, int, int, str]]
) -> tuple[tuple[ResolvedCrossTarget, ...], tuple[DisposedUnresolvedCall, ...]]:
    """Resolve cross-target calls and disposition the remainder.

    A record resolves only when its destination lies inside exactly one target
    other than the caller's own, equals an indexed function start there, and is
    not contradicted by an indexed function of the caller's own target. Every
    remaining record receives one named disposition category.
    """
    resolved: list[ResolvedCrossTarget] = []
    disposed: list[DisposedUnresolvedCall] = []
    for caller, address, callsite, kind in records:
        caller_target = caller[: caller.index("@")]
        external = [
            target
            for target in facts.ranges
            if target != caller_target and facts.contains(target, address)
        ]
        own_contains = (
            caller_target in facts.ranges and facts.contains(caller_target, address)
        )
        if len(external) > 1:
            disposed.append(
                DisposedUnresolvedCall(
                    caller,
                    address,
                    callsite,
                    kind,
                    AMBIGUOUS_OVERLAY,
                    "destination lies inside the function ranges of "
                    + ", ".join(sorted(external)),
                )
            )
            continue
        if not external and not own_contains:
            disposed.append(
                DisposedUnresolvedCall(
                    caller,
                    address,
                    callsite,
                    kind,
                    OUTSIDE_KNOWN_RANGES,
                    "destination lies inside no target's indexed function range",
                )
            )
            continue
        target = external[0] if external else caller_target
        is_target_start = address in facts.starts.get(target, frozenset())
        own_span_hit = facts.in_span(caller_target, address)
        if is_target_start and not (external and own_span_hit):
            resolved.append(
                ResolvedCrossTarget(
                    caller,
                    address,
                    callsite,
                    kind,
                    facts.function_ids[target][address],
                    "destination is the indexed function start "
                    + facts.function_ids[target][address]
                    + (
                        f", uniquely attributed to {target}"
                        if external
                        else ", a function start in the caller's own target"
                    ),
                )
            )
            continue
        if is_target_start and external and own_span_hit:
            disposed.append(
                DisposedUnresolvedCall(
                    caller,
                    address,
                    callsite,
                    kind,
                    MID_FUNCTION_BRANCH,
                    f"destination is a function start of {target} but lies inside "
                    "an indexed function of the caller's own target",
                )
            )
            continue
        if own_span_hit:
            disposed.append(
                DisposedUnresolvedCall(
                    caller,
                    address,
                    callsite,
                    kind,
                    MID_FUNCTION_BRANCH,
                    "destination lies inside an indexed function of the caller's "
                    "own target without matching its start",
                )
            )
            continue
        if facts.in_span(target, address):
            disposed.append(
                DisposedUnresolvedCall(
                    caller,
                    address,
                    callsite,
                    kind,
                    MID_FUNCTION_BRANCH,
                    f"destination lies inside an indexed function of {target} "
                    "without matching its start",
                )
            )
            continue
        evidence = facts.function_evidence(target, address)
        if evidence is not None:
            disposed.append(
                DisposedUnresolvedCall(
                    caller,
                    address,
                    callsite,
                    kind,
                    DESTINATION_UNINDEXED,
                    f"destination lies inside {target}'s function range with "
                    f"{evidence} but no indexed function",
                )
            )
        else:
            disposed.append(
                DisposedUnresolvedCall(
                    caller,
                    address,
                    callsite,
                    kind,
                    DESTINATION_NON_FUNCTION,
                    f"destination lies inside {target}'s function range with no "
                    "indexed function and no symbol or layout evidence",
                )
            )
    return tuple(resolved), tuple(disposed)