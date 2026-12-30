"""Rank ledger evidence, compare snapshots and check supplied sweep reports."""

from __future__ import annotations

import argparse
import hashlib
import json
import statistics
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools/python"))
from harness.pi.ledger import checked, sweep_rows


def read_result(stream):
    data = json.load(stream)
    return data.get("result", data)


def read_snapshot(stream):
    result = read_result(stream)
    sessions = result.get("sessions")
    summary = result.get("summary", {})
    if (
        summary.get("schema") != "bof3.performance/v1"
        or not isinstance(sessions, list)
        or len(sessions) != summary["totals"].get("sessions", 0)
    ):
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
        if report.get("measured_report"):
            path = checked(Path(report["measured_report"]), Path("out"))
            report = json.loads(path.read_bytes())
        measured = (
            "packet" in report
            and "final_gate" in report
            and path.parent.name.startswith("lane-")
        )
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
            digest = row.get("response_sha256")
            identity = (*key, digest)
            if identity in seen:
                counts["carried_or_duplicate"] += 1
                continue
            if digest and (
                measured
                or (
                    path.parent.name == "out"
                    and path.parent.parent.name.startswith("parent-")
                )
            ):
                response = Path(row.get("response_path", ""))
                if (
                    response.parent != (path.parent if measured else Path("out"))
                    or response.name != row["id"] + ".response.json"
                ):
                    counts["invalid_path"] += 1
                    continue
                try:
                    raw = checked(path.parent / response.name, Path("out")).read_bytes()
                    footers = list(sweep_rows(raw.decode()))
                except (OSError, ValueError):
                    counts["missing_response"] += 1
                    continue
                if (
                    hashlib.sha256(raw).hexdigest() != digest
                    or len(footers) != 1
                    or any(row.get(k) != v for k, v in footers[0].items())
                ):
                    counts["conflict"] += 1
                    continue
                seen.add(identity)
                counts["verified_responses"] += 1
                counts.update(
                    {k: row[k] for k in ("submitted", "scored", "failed", "unrun")}
                )
                if row["failed"] or row["unrun"]:
                    counts["incomplete"] += 1
                if row.get("retry_of"):
                    counts["retries"] += 1
            else:
                seen.add(identity)
            matches = [
                b
                for b in batches[key]
                if not digest or b.get("response_sha256", digest) == digest
            ]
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
                turns=r["usage"].get("turns", 0),
                tokens=r["usage"].get("totalTokens", 0),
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
        "policy_blocks": rank(
            [c for c in calls if "policy_block" in c["signals"]], "ms"
        ),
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
            result_previous = read_result(old)
            previous = result_previous.get("summary", result_previous)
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
