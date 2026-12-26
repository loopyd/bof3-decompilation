"""Rank ledger evidence, compare snapshots and check supplied sweep reports."""

from __future__ import annotations

import argparse
import json
import statistics
import sys
from collections import Counter, defaultdict
from pathlib import Path

from ledger import checked


def read_snapshot(stream):
    sessions = []
    summary = None
    for line in stream:
        row = json.loads(line)
        if summary is not None:
            raise ValueError("expected one snapshot")
        if row.get("schema") == "bof3.performance/v1":
            summary = row
        else:
            sessions.append(row)
    if not summary or len(sessions) != summary["totals"]["sessions"]:
        raise ValueError("missing --details or incomplete snapshot")
    return summary, sessions


def reconcile(sessions, paths):
    batches = defaultdict(list)
    for session in sessions:
        for batch in session["batches"]:
            batches[batch["id"], batch["baseline_sha256"]].append(batch)
    seen = set()
    counts = Counter()
    examples = []
    for path in paths:
        report = json.loads(checked(path, Path("out")).read_bytes())
        if not report.get("sweep_batches"):
            counts["missing_batches"] += 1
        for row in report.get("sweep_batches", []):
            if (
                not isinstance(row, dict)
                or not row.get("id")
                or not row.get("baseline_sha256")
            ):
                counts["missing_identity"] += 1
                continue
            key = row["id"], row["baseline_sha256"]
            if key in seen:
                counts["carried_or_duplicate"] += 1
                continue
            seen.add(key)
            matches = batches[key]
            if len(matches) != 1:
                counts["unmatched" if not matches else "ambiguous"] += 1
                continue
            match = matches[0]
            status = (
                "matched"
                if all(
                    row.get(k) == match[k]
                    for k in ("submitted", "scored", "failed", "unrun")
                )
                else "conflict"
            )
            counts[status] += 1
            if len(examples) < 10:
                examples.append(
                    {"call": match["call"], "id": match["id"], "status": status}
                )
    return {"counts": counts, "examples": examples}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--previous", type=Path)
    parser.add_argument("--report", action="append", type=Path, default=[])
    parser.add_argument("--role")
    parser.add_argument("--lane")
    parser.add_argument("--top", type=int, default=5)
    args = parser.parse_args()
    if not 1 <= args.top <= 50:
        parser.error("top must be 1..50")
    summary, sessions = read_snapshot(sys.stdin)
    selected = [
        r
        for r in sessions
        if (not args.role or args.role == r["role"])
        and (not args.lane or args.lane == r["lane"])
    ]
    calls = []
    lanes = []
    markers = []
    for r in selected:
        label = {k: r[k] for k in ("run", "role", "lane", "attempt", "terminal")}
        label["session"] = r["session"]
        c = Counter()
        for tool in r["tools"].values():
            c.update(tool)
        if r["before_native"] is not None:
            markers.append(r["before_native"])
        lanes.append(
            dict(
                **label,
                calls=c["calls"],
                ms=c["ms"],
                errors=c["errors"],
                repeats=c["repeats"],
                repeat_discovery=c["repeat_discovery"],
                before_native=r["before_native"],
                turns=r["usage"]["turns"],
                tokens=r["usage"]["totalTokens"],
                span_ms=r["usage"]["span_ms"],
            )
        )
        calls.extend(dict(**label, **call) for call in r["samples"])

    def rank(items, key):
        return sorted(items, key=lambda item: item[key] or 0, reverse=True)[: args.top]

    result = {
        "gaps": summary["gaps"],
        "totals": summary["totals"],
        "terminal": summary["terminal"],
        "reported_outcomes": summary["reported_outcomes"],
        "tools": summary["tools"],
        "roles": summary["roles"],
        "attempts": summary["attempts"],
        "action_literals": summary["action_literals"],
        "signals": summary["signals"],
        "sweeps": summary["sweeps"],
        "selected_sessions": len(lanes),
        "median_calls_before_native": statistics.median(markers) if markers else None,
        "with_native_marker": len(markers),
        "slow": rank([c for c in calls if (c["ms"] or 0) >= 10000], "ms"),
        "errors": rank([c for c in calls if c["error"]], "ms"),
        "warnings": rank([c for c in calls if "warning" in c["signals"]], "ms"),
        "repeated_calls": rank([c for c in calls if c["repeat"]], "ms"),
        "discovery_repeats": rank(
            [r for r in lanes if r["repeat_discovery"]], "repeat_discovery"
        ),
        "turns": rank(lanes, "turns"),
        "tokens": rank(lanes, "tokens"),
    }
    if args.previous:
        with checked(args.previous, Path("out")).open() as old:
            previous = None
            for line in old:
                previous = json.loads(line)
        if (
            not previous
            or previous.get("schema") != summary["schema"]
            or previous["gaps"]
        ):
            parser.error("incomplete previous summary")
        result["delta"] = {
            k: summary["totals"].get(k, 0) - previous["totals"].get(k, 0)
            for k in summary["totals"].keys() | previous["totals"].keys()
        }
    if args.report:
        result["reconciliation"] = reconcile(selected, args.report)
    print(json.dumps(result, sort_keys=True))
    return int(bool(summary["gaps"] or not selected))


if __name__ == "__main__":
    raise SystemExit(main())
