"""Stream authorized Pi ledgers and emit aggregate metrics without message text."""

from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from pathlib import Path

from harness.common.cli import run_main
from harness.common.config import ActionInput
from harness.common.logging import emit_json
from harness.pi.ledger import RUN, scan, select_paths, timestamp, file_generation
from harness.repository.pi import PiRepository


def effectiveness(rows):
    controls = sum(row["blind_control"] for row in rows)
    rows = [row for row in rows if not row["blind_control"]]
    gates = [gate for row in rows for gate in row["verified_gates"]]
    gains = {
        gate["selector"] for gate in gates if gate["outcome"] in ("exact", "improved")
    }
    exact = {gate["selector"] for gate in gates if gate["outcome"] == "exact"}
    elapsed = max((row["end_ms"] for row in rows), default=0) - min(
        (row["start_ms"] for row in rows), default=0
    )
    tokens = sum(row["usage"].get("totalTokens", 0) for row in rows)
    complete = not any(row["usage"].get("missing_usage") for row in rows)
    sweeps = [sweep for row in rows for sweep in row["measured_sweeps"]]
    distinct = sum(sweep["distinct"] for sweep in sweeps)
    dispatches = [row for row in rows if row["potential_avoidable_dispatch"]]
    return dict(
        excluded_blind_controls=controls,
        verified_gates=len(gates),
        verified_gains=len(gains) if gates else None,
        exact_recoveries=len(exact) if gates else None,
        elapsed_ms=elapsed,
        totalTokens=tokens if complete and rows else None,
        verified_gains_per_minute=len(gains) * 60000 / elapsed
        if gates and elapsed > 0
        else None,
        exact_recoveries_per_million_tokens=len(exact) * 1000000 / tokens
        if gates and complete and tokens > 0
        else None,
        measured_sweeps=len(sweeps),
        unique_assembly_outcomes_per_sweep=distinct / len(sweeps) if sweeps else None,
        avoidable_dispatch_cost=None,
        potential_avoidable_dispatches=[
            dict(
                session=row["session"],
                run=row["run"],
                totalTokens=None
                if row["usage"].get("missing_usage")
                else row["usage"].get("totalTokens"),
                span_ms=row["usage"]["span_ms"],
                reason="repeated_plateau_unchanged_gate",
                gate=row["verified_gates"][0],
                sweep_calls=[s["call"] for s in row["measured_sweeps"]],
            )
            for row in dispatches
        ],
    )


def summary(rows):
    totals = Counter()
    tools = defaultdict(Counter)
    roles = defaultdict(Counter)
    attempts = defaultdict(Counter)
    signals = Counter()
    actions = Counter()
    states = Counter()
    sweeps = Counter()
    observed = set()
    for r in rows:
        counts = Counter(r["usage"])
        counts["sessions"] += 1
        for k, v in r["tools"].items():
            tools[k].update(v)
            counts.update(v)
        roles[r["role"]].update(counts)
        totals.update(counts)
        signals.update(r["signals"])
        actions.update(r["action_literals"])
        states[r["terminal"]] += 1
        if r["role"] == "lifter":
            attempts[r["attempt"]].update(counts)
        for b in r["batches"]:
            key = (r["session"], b["call"], b["id"], b["baseline_sha256"])
            if key in observed:
                continue
            observed.add(key)
            sweeps["singleton" if b["submitted"] == 1 else "multi"] += 1
            for k in ("submitted", "failed", "unrun", "scored"):
                sweeps[k] += b[k]
    totals["elapsed_ms"] = max((r["end_ms"] for r in rows), default=0) - min(
        (r["start_ms"] for r in rows), default=0
    )
    return dict(
        totals=totals,
        terminal=states,
        reported_outcomes=Counter(r["reported_outcome"] for r in rows),
        roles=roles,
        attempts=attempts,
        tools=tools,
        signals=signals,
        action_literals=actions,
        sweeps=sweeps,
    )


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness pi ledger", description=__doc__)
    add_scope(parser)
    parser.set_defaults(handler=run)
    return parser


def add_scope(parser: argparse.ArgumentParser, *, require_runs: bool = False) -> None:
    parser.add_argument("parents", type=Path, nargs="+")
    parser.add_argument("--until", type=timestamp, required=True)
    parser.add_argument("--since", type=timestamp, default=0)
    parser.add_argument("--first-until", type=timestamp)
    parser.add_argument("--continuation-since", type=timestamp)
    parser.add_argument("--expect", action="append", default=[])
    parser.add_argument("--run", action="append", default=[], required=require_runs)
    parser.add_argument("--children-since", type=timestamp, default=0)
    parser.add_argument("--details", action="store_true")
    parser.add_argument(
        "--children-only",
        action="store_true",
        help="exclude parent metrics; requires explicit run IDs",
    )


def run(args: ActionInput) -> int:
    if args.children_only and not args.run:
        raise ValueError("children_only requires explicit run IDs")
    with PiRepository() as repo:
        with repo.transaction():
            repo.prepare()
        rows, cache, gaps, missing, _ = collect(args, repo)
    for row in rows:
        del row["timings"]
    report = dict(
        schema="bof3.performance/v1",
        cache=cache,
        gaps=gaps,
        missing_runs=missing,
        effectiveness=effectiveness(rows) if not gaps else None,
        **summary(rows),
    )
    emit_json({"sessions": rows, "summary": report} if args.details else report)
    return int(bool(gaps))


def collect(
    args: ActionInput, repo: PiRepository
) -> tuple[list[dict], Counter, Counter, list[str], list[tuple]]:
    gaps = Counter()
    cache = Counter()
    seen = set()
    rows = []
    scope = []
    found = set()
    wanted = set(args.run)
    expected = set(args.expect) | wanted
    if args.until <= args.since or not all(RUN.fullmatch(x) for x in expected):
        raise ValueError("invalid window or run ID")
    for index, parent, path in select_paths(args.parents, wanted, gaps):
        if args.children_only and path == parent:
            continue
        since = max(args.since, args.continuation_since or 0) if index else args.since
        if index and path != parent:
            since = max(since, args.children_since)
        end = (
            min(args.until, args.first_until)
            if index == 0 and args.first_until
            else args.until
        )
        if since >= end:
            continue
        try:
            generation = "metrics6:" + file_generation(path)
            row = repo.metrics(str(path), generation, since, end)
            if row is not None:
                if generation != "metrics6:" + file_generation(path):
                    gaps["changed_file"] += 1
                    continue
                if row["session"] in seen:
                    gaps["duplicate_session"] += 1
                    continue
                seen.add(row["session"])
                cache["hits"] += 1
            else:
                before = gaps.copy()
                row = scan(path, parent, end, since, seen, gaps)
                cache["scans"] += 1
                if generation != "metrics6:" + file_generation(path):
                    gaps["changed_file"] += 1
                    continue
                if row and before == gaps:
                    with repo.transaction():
                        repo.save_metrics(str(path), generation, since, end, row)
        except (
            OSError,
            ValueError,
            KeyError,
            TypeError,
            StopIteration,
            AttributeError,
        ) as error:
            gaps[type(error).__name__] += 1
            continue
        if row:
            scope.append((str(path), generation, since, end))
            rows.append(row)
            found.add(row["run"])
    if expected - found:
        gaps["missing_runs"] = len(expected - found)
    if not rows:
        gaps["empty_window"] += 1
    return rows, cache, gaps, sorted(expected - found), scope


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
