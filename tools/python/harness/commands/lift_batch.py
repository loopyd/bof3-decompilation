"""Select a batch of lift lanes across targets with the measured screens.

``lift next`` answers one target. Campaign runs need ten disjoint targets per
wave, and two failure classes are cheap to reject before a lane starts: an
in-payload code-pointer run at the candidate address (a data head, not a
function) and an address that the SDK map already owns.

Lanes come out as ``{key, target, refs}``, ready for
``.pi/workflows/bof3-lift-lanes.js``.
"""

from __future__ import annotations

import argparse

from harness.analysis.candidates import select_lanes
from harness.common.cli import run_main
from harness.domain.ids import parse_function_id
from harness.common.config import ActionInput
from harness.common.paths import repository_root
from harness.common.logging import emit_json


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness lift batch", description=__doc__)
    parser.add_argument(
        "--limit", type=int, default=10, help="lanes to return (default: 10)"
    )
    parser.add_argument(
        "--pool",
        type=int,
        default=400,
        help="unlifted rows to consider before giving up (default: 400)",
    )
    parser.add_argument(
        "--exclude",
        action="append",
        default=[],
        help="selector to skip; repeat for several",
    )
    parser.add_argument(
        "--partial",
        action="append",
        default=[],
        help="screen an explicit partial selector before model dispatch; repeat for a campaign",
    )
    parser.add_argument(
        "--probe-deadline",
        type=int,
        help="shared Unix deadline for native partial screening",
    )
    parser.add_argument(
        "--jobs",
        type=int,
        choices=range(1, 5),
        default=1,
        help="parallel partial screens on disjoint targets and source units",
    )
    from harness.match.probe_selection import add_options

    add_options(parser)
    audit = parser.add_mutually_exclusive_group()
    audit.add_argument(
        "--audit",
        action="store_true",
        help="authorize one extra budget-deferred probe per selector",
    )
    audit.add_argument(
        "--audit-every",
        type=int,
        metavar="N",
        help="authorize one extra deferred probe on every Nth partial in input order",
    )
    parser.add_argument(
        "--audit-offset",
        type=int,
        help="number of prior partials for resuming --audit-every (default: 0)",
    )
    parser.set_defaults(handler=run)
    return parser


def _screen(root, refs, deadline, jobs, policies):
    from harness.commands.first_pass import first_pass

    if jobs == 1:
        return [
            first_pass(root, str(ref), deadline, p)
            for ref, p in zip(refs, policies, strict=True)
        ]
    from concurrent.futures import ProcessPoolExecutor
    from multiprocessing import get_context
    from itertools import repeat
    from harness.domain.registry import resolve_function

    if len(refs) > 64 or len({str(r.target) for r in refs}) != len(refs):
        raise ValueError("parallel screening requires at most 64 distinct targets")
    units = [resolve_function(root, ref).source for ref in refs]
    if None in units or len(set(units)) != len(units):
        raise ValueError("parallel screening requires distinct authored source units")
    with ProcessPoolExecutor(
        max_workers=min(jobs, len(refs)), mp_context=get_context("spawn")
    ) as pool:
        return list(
            pool.map(
                first_pass, repeat(root), map(str, refs), repeat(deadline), policies
            )
        )


def screen_partials(root, args):
    from harness.match.probe_selection import batch_policies

    refs = [parse_function_id(value) for value in args.partial]
    if (
        len(set(map(str, refs))) != len(refs)
        or not 0 < len(refs) <= args.limit
        or args.exclude
        or not args.probe_deadline
    ):
        raise ValueError(
            "supply unique partials within limit and a probe_deadline, without exclusions"
        )
    lanes, blocked, pending = [], [], []
    policies = batch_policies(args, refs)
    results = _screen(root, refs, args.probe_deadline, args.jobs, policies)
    evidence_rows = [result["evidence"] for result in results]
    audits = [row["audit"] for row in evidence_rows if "audit" in row]
    for ref, result in zip(refs, results, strict=True):
        if result["reason"] == "budget-deferred":
            pending.append(result)
            continue
        if result["reason"] not in {
            "previously-measured",
            "measured-no-new-residual",
            "exact-baseline",
            "exact",
            "improved",
            "no-supported-variants",
            "novel-residual",
            "rejected-variants",
        }:
            blocked.append(result)
            continue
        evidence = result["evidence"]
        gate = evidence["gate"]
        evidence["gate"] = {"instruction_count": gate["instruction_count"]}
        if result["disposition"] == "exhausted":
            for field in ("residual_analysis", "probes", "response", "response_sha256"):
                evidence.pop(field, None)
        lanes.append(
            dict(
                key=f"partial-{ref.target.value.replace('/', '-')}-{ref.address:08x}-{result['packet'].split('/')[1] if result['packet'] else 'exact'}",
                target=ref.target.value,
                refs=[str(ref)],
                kind="partial",
                firstPass=result,
            )
        )
    emit_json(
        dict(
            lanes=lanes,
            blocked=blocked,
            pending=pending,
            audit_scheduled=sum(policy.audit for policy in policies),
            audit_selected=sum(
                "audit" in row.get("selection", {}) for row in evidence_rows
            ),
            audit_scored=sum("score" in audit for audit in audits),
            audit_missed_wins=sum(audit.get("missed_win", False) for audit in audits),
            audit_next_offset=(args.audit_offset or 0) + len(refs),
            review_dispatches=sum(
                row["firstPass"]["reason"] == "exact" for row in lanes
            ),
            model_dispatches=sum(
                row["firstPass"]["disposition"] == "needs-model"
                or row["firstPass"]["reason"] == "exact"
                for row in lanes
            ),
        )
    )
    return int(bool(blocked))


def run(action_input: ActionInput) -> int:
    if action_input.partial:
        return screen_partials(repository_root(), action_input)
    if (
        action_input.seed is not None
        or action_input.budget is not None
        or action_input.audit
        or action_input.audit_every is not None
        or action_input.audit_offset is not None
        or action_input.explore_rate != 0.0
    ):
        raise ValueError("exploration requires explicit partials")
    if action_input.jobs != 1:
        raise ValueError("jobs requires explicit partials")
    if action_input.probe_deadline is not None:
        raise ValueError("probe_deadline requires explicit partials")
    lanes, skipped = select_lanes(
        repository_root(),
        limit=action_input.limit,
        pool=action_input.pool,
        exclude=set(action_input.exclude),
    )
    from harness.macros.packet import packet_report

    root = repository_root()
    for lane in lanes:
        ref = parse_function_id(lane["refs"][0])
        intake = packet_report(root, lane["target"], str(ref), brief=True)
        if intake["route"] == "bof3-macro":
            lane["intake"] = intake
    emit_json({"lanes": lanes, "skipped": skipped})
    return 0 if lanes else 1


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
