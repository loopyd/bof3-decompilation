"""Summarize assigned BOF3 harvest inputs without replaying a lane."""

from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import re
import sys

from evidence import (
    ROOT,
    attempts,
    digest,
    gate_member,
    lift_result,
    load_report,
    read,
    selector,
    source_diff,
    sweep_summary,
    verify_match,
)
from ledger import RUN, checked, scan


def sessions(parent, runs):
    if parent.parent != Path(".pi/sessions") or parent.suffix != ".jsonl":
        raise ValueError("expected .pi/sessions/PARENT.jsonl")
    checked(parent)
    gaps = Counter()
    seen = set()
    for run in dict.fromkeys(runs):
        if not RUN.fullmatch(run):
            raise ValueError("invalid run ID")
        folder = parent.with_suffix("") / run
        if folder.parent.is_symlink() or folder.is_symlink():
            raise ValueError("linked session directory")
        found = False
        for path in sorted(folder.glob("run-*/session.jsonl")):
            found = True
            row = scan(path, parent, 2**63 - 1, 0, seen, gaps)
            if not row:
                continue
            yield dict(
                run=run,
                attempt=row["attempt"],
                lane=row["lane"],
                terminal=row["terminal"],
                outcome=row["reported_outcome"],
                turns=row["usage"]["turns"],
                tools={name: counts["calls"] for name, counts in row["tools"].items()},
                sweeps=len(row["batches"]),
                last_sweeps=[
                    {
                        key: batch[key]
                        for key in ("id", "call", "scored", "failed", "unrun")
                    }
                    for batch in row["batches"][-3:]
                ],
            )
        if not found:
            gaps["missing_run"] += 1
    if gaps:
        yield dict(gaps=dict(gaps))


def references(terms):
    words = set(re.findall(r"[a-z]{4,}", terms.lower())).difference(
        "with first before after then from into same that this exact match source gate live only when uses original instead current".split()
    )
    lines = (
        (ROOT / ".agents/skills/bof3-re/references/matching-knowledge.md")
        .read_text()
        .splitlines()
    )
    hits = []
    heading = ""
    for i, line in enumerate(lines, 1):
        if line.startswith("#"):
            heading = line.lstrip("# ")
        shared = words.intersection(re.findall(r"[a-z]{4,}", line.lower()))
        if shared and (len(shared) >= 2 or len(words) == 1):
            start = max(0, min(line.lower().index(term) for term in shared) - 55)
            hits.append((len(shared), i, heading, line[start : start + 180]))
    return [
        dict(line=i, section=heading, excerpt=excerpt)
        for _, i, heading, excerpt in sorted(hits, reverse=True)[:3]
    ]


def summarize(item):
    path = Path(item.get("report") or item["prior"])
    prior = Path(item.get("prior", path))
    lane = item["lane"]
    report = load_report(path)
    if "results" not in report and "brief" in report and item.get("runs"):
        report = lift_result(item["runs"][-1], lane)
    history = report if prior == path else load_report(prior)
    if history.get("lane") != lane:
        raise ValueError("lane mismatch")
    rows = history["results"]
    expected = {selector(ref) for ref in item.get("refs", [])}
    if expected and expected != {selector(row["selector"]) for row in rows}:
        raise ValueError("selector set mismatch")
    if "selector" in item:
        rows = [
            row
            for row in rows
            if selector(row["selector"]) == selector(item["selector"])
        ]
    if not rows or len({selector(row["selector"]) for row in rows}) != len(rows):
        raise ValueError("missing or duplicate selector")
    out = dict(lane=lane, report=str(path), members=[], gaps=[])
    if prior != path:
        out["prior"] = str(prior)
    for row in rows:
        key = selector(row["selector"])
        if report.get("selector") and selector(report["selector"]) != key:
            raise ValueError("foreign report")
        if item.get("gate"):
            gate = gate_member(item["gate"], key)
            if (
                report.get("gate")
                and isinstance(report["gate"], dict)
                and report["gate"] != gate
            ):
                raise ValueError("conflicting gate")
        else:
            gate = row["gate"]
            if (
                row["outcome"] not in ("exact", "no-op")
                or gate.get("verdict") != "PASS"
            ):
                raise ValueError("not exact")
        pin = gate.get("input_generation") or row.get("input_generation") or {}
        final = pin.get("source", "")
        if not item.get("gate") and row.get("source_sha256") != final:
            raise ValueError("inconsistent source pin")
        source = Path(item.get("source") or row["source_path"])
        member = dict(
            selector=key, source=str(source), match=verify_match(gate, key, final)
        )
        current = read(source, Path("src/bof3"))
        if digest(current) != final:
            raise ValueError("source drift")
        before = item.get("before")
        old = (
            item.get("before_sha256")
            or (report.get("pins") or {}).get("source")
            or row.get("source_sha256")
        )
        if item.get("snapshot"):
            snapshot = Path(item["snapshot"])
            try:
                if (
                    snapshot.parent.parent != path.parent
                    or not snapshot.parent.name.startswith(path.stem + "-attempt-")
                    or snapshot.name != "report.json"
                ):
                    raise ValueError("foreign snapshot")
                (prior_row,) = [
                    x
                    for x in load_report(snapshot)["results"]
                    if selector(x["selector"]) == key
                ]
                before = snapshot.parent / prior_row["source_path"]
                old = prior_row["source_sha256"]
                member["previous"] = str(prior_row.get("residual"))[:180]
            except (OSError, ValueError, KeyError) as error:
                out["gaps"].append(f"snapshot: {error}")
        if (
            not before
            and path.parent.name == "out"
            and path.parent.parent.name.startswith("parent-")
        ):
            before = path.parent.parent / "source.c"
        if before:
            member["diff"] = source_diff(before, current, old)
        if row.get("outcome") == "no-op" or report.get("verdict") == "already_exact":
            member["unchanged"] = True
        out["members"].append(member)
    for label, reader, record, owner in [
        ("attempts", attempts, history, prior),
        ("sweeps", sweep_summary, report, path),
    ]:
        try:
            out[label] = reader(record, owner)
        except (ValueError, TypeError, KeyError, OSError) as error:
            out["gaps"].append(f"{label}: {error}")
    out["baseline"] = str(history.get("baseline") or rows[0].get("baseline", ""))[:145]
    out["findings"] = " ".join(
        str(report[k])
        for k in ("findings", "shapes", "shape_key", "evidence", "levers")
        if report.get(k)
    )[:460]
    if not out.get("attempts", {}).get("count") and not out.get("sweeps", {}).get(
        "verified"
    ):
        out["gaps"].append("no measured attempt history")
    if item.get("runs") and item.get("parent"):
        try:
            out["sessions"] = list(sessions(Path(item["parent"]), item["runs"]))
        except (OSError, ValueError, KeyError) as error:
            out["gaps"].append(f"session: {error}")
    return out


def brief(result):
    if "blocked" in result:
        return result
    history = result.get("attempts", {})
    sweeps = result.get("sweeps", {})
    retained = history.get("retained", [])
    summary = {
        "lane": result["lane"],
        "exact": [
            m["match"].split(" insn=")[1].split("(")[0] for m in result["members"]
        ],
        "attempts": history.get("count"),
        "gaps": result["gaps"],
    }
    if all(m.get("unchanged") for m in result["members"]):
        summary["unchanged"] = True
        return summary
    if sweeps.get("failed_or_unrun"):
        summary["failed_or_unrun"] = sweeps["failed_or_unrun"]
    if retained:
        summary["prior_retained" if "prior" in result else "retained"] = [
            row for row in retained if row[0] == retained[-1][0]
        ]
    if history.get("highs"):
        summary["highs"] = [row[2][:32] for row in history["highs"]]
    if sweeps.get("verified"):
        summary["verified_sweeps"] = sweeps["verified"]
    changes = [m["diff"] for m in result["members"] if "diff" in m]
    if changes:
        summary["changed_lines"] = sum(change["changed_lines"] for change in changes)
    summary["finding"] = (
        result["findings"][:190]
        or " ".join(line for change in changes for line in change["excerpt"])[:190]
    )
    return summary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--details", action="store_true")
    parser.add_argument("manifest", nargs="?", type=Path)
    parser.add_argument("--lane")
    parser.add_argument("--terms")
    parser.add_argument("--parent", type=Path)
    parser.add_argument("--run", action="append", default=[])
    args = parser.parse_args()
    if Path.cwd() != ROOT:
        parser.error("run at repository root")
    if args.run:
        if not args.parent:
            parser.error("--run requires --parent")
        try:
            for row in sessions(args.parent, args.run):
                print(json.dumps(row))
        except (OSError, ValueError, KeyError, StopIteration) as error:
            parser.error(str(error))
        return
    if args.terms:
        print(json.dumps(references(args.terms)))
        return
    try:
        data = read(args.manifest) if args.manifest else sys.stdin.buffer.read(1048577)
        if len(data) > 1048576:
            parser.error("manifest exceeds 1 MiB")
        items = json.loads(data)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    if not isinstance(items, list) or any(
        not isinstance(x, dict) or not isinstance(x.get("lane"), str) for x in items
    ):
        parser.error("expected lane array")
    if not items and not args.lane:
        print('{"eligible":0}')
        return
    terms = []
    failed = False
    for item in items:
        if args.lane and item["lane"] != args.lane:
            continue
        try:
            if args.parent:
                item["parent"] = str(args.parent)
                if item.get("worker"):
                    item["runs"] = [item["worker"]]
            result = summarize(item)
            if item.get("runs"):
                result["runs"] = item["runs"]
            terms.append(result["findings"])
        except (ValueError, TypeError, KeyError, OSError, AttributeError) as error:
            result = dict(lane=item["lane"], blocked=str(error)[:180])
            failed = True
        if not (args.details or args.lane or args.parent):
            result = brief(result)
        print(json.dumps(result, separators=(",", ":")))
    if not terms and not failed:
        parser.error("lane absent")
    if terms:
        related = references(" ".join(terms))
        print(json.dumps(dict(related=[hit["line"] for hit in related])))
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
