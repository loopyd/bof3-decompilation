"""Group indexed Pi session metrics for explicit runs in a ledger window."""

from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from pathlib import Path
import sqlite3

from pydantic import ConfigDict, Field

from harness.common.cli import run_main
from harness.common.config import ActionInput
from harness.common.logging import emit_json
from harness.pi.cli import add_scope, collect, effectiveness
from harness.repository.pi import DIMENSIONS, PiRepository


class Aggregate(ActionInput):
    model_config = ConfigDict(hide_input_in_errors=True)

    parents: list[Path] = Field(min_length=1)
    run: list[str] = Field(min_length=1)
    baseline_run: list[str] = Field(default_factory=list)
    expect: list[str] = Field(default_factory=list)
    since: int = 0
    until: int
    first_until: int | None = None
    continuation_since: int | None = None
    children_since: int = 0
    children_only: bool = False
    details: bool = False
    group_by: str | None = None
    campaign: str | None = Field(
        default=None, pattern=r"^[A-Za-z0-9][A-Za-z0-9_.-]{0,63}$"
    )


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="bin/harness pi aggregate", description=__doc__
    )
    add_scope(parser, require_runs=True)
    parser.add_argument(
        "--baseline-run",
        action="append",
        default=[],
        help="compare disjoint child runs in the same window; requires --children-only",
    )
    parser.add_argument(
        "--group-by", choices=DIMENSIONS, help="omit to group by every dimension"
    )
    parser.add_argument(
        "--campaign", help="label only the selected child runs for this query"
    )
    parser.set_defaults(handler=run)
    return parser


def operation_timings(rows: list[dict]) -> dict:
    samples = defaultdict(list)
    for row in rows:
        for label, times in row["timings"].items():
            samples[label].extend(times)
    operations = {}
    for label, times in sorted(samples.items()):
        measured = sorted(ms for ms in times if ms is not None)
        n = len(measured)
        operations[label] = dict(
            count=len(times),
            missing=len(times) - n,
            ms=sum(measured),
            p50_ms=measured[(50 * n - 1) // 100] if n else None,
            p95_ms=measured[(95 * n - 1) // 100] if n else None,
        )
    return operations


def metrics(rows: list[dict]) -> dict:
    usage = Counter()
    tools = Counter()
    for row in rows:
        usage.update(row["usage"])
        for counts in row["tools"].values():
            tools.update(counts)
    prompt = usage["input"] + usage["cacheRead"] + usage["cacheWrite"]
    return dict(
        sessions=len(rows),
        turns=usage["turns"],
        totalTokens=usage["totalTokens"],
        input=usage["input"],
        output=usage["output"],
        cacheRead=usage["cacheRead"],
        cacheWrite=usage["cacheWrite"],
        cache_read_rate=usage["cacheRead"] / prompt if prompt else None,
        missing_usage=usage["missing_usage"],
        span_ms=usage["span_ms"],
        model_ms=usage["model_ms"],
        calls=tools["calls"],
        tool_ms=tools["ms"],
        errors=tools["errors"],
        policy_blocks=tools["policy_blocks"],
        missing_ms=tools["missing_ms"],
    )


def run(args: ActionInput) -> int:
    query = Aggregate.model_validate(args.model_dump())
    if query.group_by is not None and query.group_by not in DIMENSIONS:
        raise ValueError("invalid Pi dimension")
    dimensions = (query.group_by,) if query.group_by else DIMENSIONS
    baseline = set(query.baseline_run)
    if baseline and (not query.children_only or baseline.intersection(query.run)):
        raise ValueError("baseline_run requires children_only and disjoint run IDs")
    try:
        with PiRepository() as repo:
            with repo.transaction():
                repo.prepare()
            selection = query.model_copy(update={"run": query.run + query.baseline_run})
            rows, cache, gaps, missing, scope = collect(selection, repo)
            previous = [row for row in rows if row["run"] in baseline]
            scope = [
                key
                for key, row in zip(scope, rows, strict=True)
                if row["run"] not in baseline
            ]
            rows = [row for row in rows if row["run"] not in baseline]
            selected = [
                (
                    *key,
                    query.campaign
                    if query.campaign and row["run"] in query.run
                    else "unassigned",
                )
                for key, row in zip(scope, rows, strict=True)
            ]
            groups = {} if gaps else repo.aggregate(selected, dimensions)
    except (OSError, sqlite3.Error) as error:
        raise ValueError(
            f"Pi ledger or cache unavailable: {type(error).__name__}"
        ) from None
    report = dict(
        schema="bof3.pi.aggregate/v1",
        cache=cache,
        gaps=gaps,
        missing_runs=missing,
        groups=groups,
    )
    if not gaps:
        cache["hit_rate"] = cache["hits"] / (cache["hits"] + cache["scans"])
        current = metrics(rows)
        report.update(
            metrics=current,
            operations=operation_timings(rows),
            effectiveness=effectiveness(rows),
        )
        if baseline:
            before = metrics(previous)
            baseline_operations = operation_timings(previous)
            report["comparison"] = dict(
                baseline=before,
                baseline_operations=baseline_operations,
                baseline_effectiveness=effectiveness(previous),
                current=current,
                delta={
                    k: v - before[k]
                    if v is not None and before[k] is not None
                    else None
                    for k, v in current.items()
                },
            )
    if query.details and not gaps:
        report["sessions"] = [
            {
                "session": row["session"],
                "run": row["run"],
                "usage": row["usage"],
                "verified_gates": row["verified_gates"],
                "measured_sweeps": row["measured_sweeps"],
                **{
                    key: binding[-1] if key == "campaign" else row[key]
                    for key in dimensions
                },
            }
            for row, binding in zip(rows, selected, strict=True)
        ]
    emit_json(report)
    return int(bool(gaps))


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
