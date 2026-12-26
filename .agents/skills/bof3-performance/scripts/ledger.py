"""Stream authorized Pi ledgers and emit aggregate metrics without message text."""

from __future__ import annotations

import argparse
import ast
from collections import Counter, defaultdict
from datetime import datetime
import hashlib
import json
from pathlib import Path
import re
import stat

ROOT = Path(".pi/sessions")
RUN = re.compile(r"[a-f0-9]{8}(?:-[a-f0-9]{4}){3}-[a-f0-9]{12}")
CALL = re.compile(r"[\w.:|-]{1,160}")
DISCOVERY = {
    "read",
    "grep",
    "ctx_search",
    "hindsight_search_pages",
    "hindsight_list_pages",
    "hindsight_read_page",
}
ACTION = re.compile(
    r"""["']((?:lift|analysis|source|build|decomp) [\w-]+|context|macros|combiner|naming|types)["']\s*:\s*\{"""
)
NATIVE = re.compile(
    r"lift (?:asm-diff|asm-compare|gate|sweep|byte-match)|(?:naming|combiner)-lane\.py|combiner-validate\.py"
)
SIGNALS = {
    "timeout": r"timed out|timeout expired|TimeoutError",
    "traceback": r"Traceback \(most recent call last\)",
    "assertion": r"AssertionError",
    "request": r"unknown (?:field|registry node)|unrecognized arguments|invalid action",
    "link": r"undefined reference|link failed",
    "drift": r"input drift|generation mismatch|stale reverse index",
    "overlap": r"overlapping edits|overlap with|edits overlap",
    "warning": r"\bwarning(?:s)?:",
    "nonmatch": r"\bDIFFER\b|\bDIFF [\w/]+@",
    "refused": r"permission denied|operation not permitted",
}
PATTERNS = {key: re.compile(pattern, re.I) for key, pattern in SIGNALS.items()}


def timestamp(value):
    if isinstance(value, (int, float)):
        return int(value)
    dt = datetime.fromisoformat(value)
    if dt.tzinfo is None:
        raise ValueError("timestamps require a timezone")
    return int(dt.timestamp() * 1000)


def checked(path, root=ROOT):
    relative = path.relative_to(root)
    if (
        not relative.parts
        or ".." in relative.parts
        or root.is_symlink()
        or root.parent.is_symlink()
    ):
        raise ValueError("invalid ledger path")
    for ancestor in relative.parents:
        if (root / ancestor).is_symlink():
            raise ValueError("linked ledger directory")
    info = path.lstat()
    if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
        raise ValueError("expected an unlinked regular file")
    return path


def text(message):
    content = message.get("content", [])
    if isinstance(content, str):
        return content
    return "\n".join(
        b.get("text", "")
        for b in content
        if isinstance(b, dict) and b.get("type") == "text"
    )


def classify(name, task):
    role = re.search(r"bof3-(lifter|namer|macro|reviewer|cleaner|performance)", name)
    role = role[1] if role else "other"
    if "harvest" in name.lower() or "bof3-knowledge-farmer" in name:
        role = "harvest"
    if "Parent recovery evidence only:" in task:
        role = "recovery"
    recovery = re.search(r"out/lift-batches/parent-([\w-]+)-[a-f0-9]{8}", task)
    if role == "recovery" and recovery:
        return role, recovery[1], "unmarked"
    key = re.search(r"Report key: ([\w-]+)-lift-(\d+)", task)
    if not key:
        key = re.search(r"Lift ([\w-]+) attempt (\d+)", name)
    lane = re.search(r"(?:lane [\'\"]?|Macro handoff |Name |Review )([\w-]+)", name)
    return (
        role,
        key[1] if key else lane[1] if lane else "unknown",
        key[2] if key else "unmarked",
    )


def operation(block):
    tool = block.get("name", "unknown")
    if not re.fullmatch(r"[\w.-]{1,90}", tool):
        tool = "unknown"
    args = block.get("arguments") or {}
    cmd = args.get("command") or args.get("code") or ""
    if not isinstance(cmd, str):
        cmd = ""
    family = "sweep-family.py" in cmd and "--check-only" not in cmd
    harness = "bin/harness" in cmd or family
    actions = ["lift sweep"] if family else ACTION.findall(cmd) if harness else []
    startup = bool(re.search(r"bin/harness context\s+\S+", cmd))
    native = (
        family
        or (harness and bool(NATIVE.search(cmd)))
        or ("combiner-validate.py" in cmd and "--selectors" in cmd)
        or ("naming-lane.py" in cmd and "--no-check" not in cmd)
    )
    discovery = (
        tool in DISCOVERY
        or bool(
            re.search(r"(?:^|[;|&\n])\s*(?:rg|grep|ls|head|cat|sed|find|wc)\s", cmd)
        )
        or "context" in actions
    )
    fingerprint = hashlib.sha256(
        json.dumps([tool, args], sort_keys=True).encode()
    ).digest()
    return tool, fingerprint, actions, startup, native, discovery, harness


def sweep_rows(output):
    if output.lstrip().startswith("["):
        try:
            envelopes = json.loads(output)
        except ValueError:
            return
        for entry in envelopes:
            if isinstance(entry, dict) and isinstance(entry.get("stdout"), str):
                yield from sweep_rows(entry["stdout"])
        return
    for line in output.splitlines():
        line = line.strip()
        if len(line) > 2048:
            continue
        try:
            if line.startswith("sweep_batch "):
                row = json.loads(line[12:])
            elif (
                line.startswith(("{'baseline_sha256':", '{"baseline_sha256":'))
                and "submitted" in line
            ):
                row = ast.literal_eval(line)
            else:
                continue
            keys = ("submitted", "scored", "failed", "unrun")
            if not all(type(row[k]) is int and row[k] >= 0 for k in keys):
                continue
            if row["submitted"] != sum(row[k] for k in keys[1:]):
                continue
            if not re.fullmatch(r"[\w.-]{1,128}", row["id"]) or not re.fullmatch(
                "[a-f0-9]{64}", row["baseline_sha256"]
            ):
                continue
            batch = {k: row[k] for k in ("id", "baseline_sha256", *keys)}
            if re.fullmatch("[0-9a-f]{64}", str(row.get("response_sha256"))):
                batch["response_sha256"] = row["response_sha256"]
            yield batch
        except (ValueError, KeyError, TypeError, SyntaxError):
            continue


def reported_outcome(message):
    for candidate in re.findall(r"```(?:json)?\s*(.*?)```", message, re.S) or [message]:
        try:
            report = json.loads(candidate)
        except ValueError:
            continue
        if not isinstance(report, dict):
            continue
        for key in ("outcome", "naming", "macro", "verdict", "status"):
            value = report.get(key)
            if isinstance(value, str) and value.lower() in {
                "exact",
                "partial",
                "blocked",
                "failed",
                "passed",
                "success",
                "failure",
                "applied",
                "no-change",
                "no-match",
                "candidate",
                "deferred",
                "accepted",
                "rejected",
                "clear",
                "fixes-required",
                "pass",
                "fail",
                "improved_partial",
                "already_exact",
                "stopped_input_drift",
            }:
                return value.lower()
        results = report.get("results")
        if isinstance(results, list) and results:
            states = [row.get("outcome") for row in results if isinstance(row, dict)]
            if len(states) == len(results) and all(v == "exact" for v in states):
                return "exact"
            if "blocked" in states:
                return "blocked"
            if "partial" in states:
                return "partial"
    return "unknown"


def scan(path, parent, until, since, seen, gaps):
    calls = {}
    results = {}
    name = task = ""
    terminal = "missing"
    outcome = "unknown"
    usage = Counter()
    literals = Counter()
    signals = Counter()
    seen_args = set()
    samples = []
    batches = []
    with checked(path).open("rb") as stream:
        header = json.loads(next(stream))
        sid = header["id"]
        start = timestamp(header["timestamp"])
        end = start
        if header["type"] != "session" or not CALL.fullmatch(sid):
            raise ValueError("invalid session")
        if path != parent and header.get("parentSession") not in (
            str(parent),
            str(parent.absolute()),
        ):
            raise ValueError("parent mismatch")
        if start >= until:
            return None
        if sid in seen:
            gaps["duplicate_session"] += 1
            return None
        seen.add(sid)
        for raw in stream:
            if b'"message"' not in raw and b'"session_info"' not in raw:
                continue
            try:
                row = json.loads(raw)
                time = timestamp(row["timestamp"])
            except (ValueError, KeyError, TypeError):
                gaps["invalid_row"] += 1
                continue
            if time >= until:
                continue
            if row.get("type") == "session_info":
                name = row.get("name", "")
                continue
            m = row.get("message") or {}
            role = m.get("role")
            if role == "user" and not task:
                task = text(m)[:5000]
            if time < since:
                continue
            end = max(end, time)
            if role == "assistant":
                terminal = m.get("stopReason", "unknown")
                if terminal == "stop":
                    outcome = reported_outcome(text(m))
                elif terminal in ("error", "aborted"):
                    outcome = terminal
                usage["turns"] += 1
                tokens = m.get("usage") or {}
                for k in (
                    "input",
                    "output",
                    "cacheRead",
                    "cacheWrite",
                    "reasoning",
                    "totalTokens",
                ):
                    usage[k] += tokens.get(k) or 0
                if "totalTokens" not in tokens:
                    usage["missing_usage"] += 1
                if isinstance(m.get("durationMs"), (int, float)):
                    usage["model_ms"] += m["durationMs"]
                for b in m.get("content") or []:
                    if not isinstance(b, dict) or b.get("type") != "toolCall":
                        continue
                    cid = b.get("id")
                    if not cid:
                        gaps["missing_call_id"] += 1
                        continue
                    if cid in calls:
                        usage["duplicate_ids"] += 1
                        continue
                    calls[cid] = operation(b)
            elif role == "toolResult":
                cid = m.get("toolCallId")
                if cid in results:
                    usage["duplicate_results"] += 1
                    continue
                output = text(m)
                results[cid] = (
                    m.get("durationMs"),
                    bool(m.get("isError")),
                    [k for k, p in PATTERNS.items() if p.search(output)],
                    list(sweep_rows(output))
                    if "baseline_sha256" in output and "submitted" in output
                    else [],
                )
    if end < since:
        return None
    tools = defaultdict(Counter)
    first = None
    before = 0
    for index, (
        cid,
        (tool, identity, actions, startup, native, discovery, harness),
    ) in enumerate(calls.items()):
        t = tools[tool]
        t["calls"] += 1
        duration, error, flags, rows = results.get(cid, (None, False, [], []))
        repeat = identity in seen_args
        seen_args.add(identity)
        if not isinstance(duration, (int, float)) or duration < 0:
            t["missing_ms"] += 1
            duration = None
        else:
            t["ms"] += duration
        if cid not in results:
            t["missing_results"] += 1
        if error:
            t["errors"] += 1
        if duration is not None and duration >= 10000:
            t["slow"] += 1
        if repeat:
            t["repeats"] += 1
        if startup:
            t["startup"] += 1
        if native and first is None:
            first = index
        if discovery and not startup:
            t["discovery"] += 1
            if first is None:
                before += 1
            if repeat:
                t["repeat_discovery"] += 1
        if harness:
            t["harness_calls"] += 1
        if "context" in actions:
            t["refills"] += 1
        if harness and not actions and not startup:
            t["opaque_wrappers"] += 1
        literals.update(actions)
        signals.update(flags)
        safe_id = cid if CALL.fullmatch(cid) else "redacted"
        if error or repeat or flags or duration is None or duration >= 10000:
            samples.append(
                dict(
                    id=safe_id,
                    tool=tool,
                    ms=duration,
                    error=error,
                    repeat=repeat,
                    signals=flags,
                )
            )
        if harness and rows and len(rows) == (actions.count("lift sweep") or 1):
            for batch in rows:
                batches.append(dict(call=safe_id, **batch))
        elif "lift sweep" in actions or (harness and rows):
            t["ambiguous_sweeps"] += 1
    role, lane, attempt = (
        classify(name, task) if path != parent else ("parent", "parent", "-")
    )
    usage["span_ms"] = end - max(start, since)
    if first is not None:
        usage["calls_before_native"] = first
    else:
        usage["no_native_marker"] = 1
    usage["discovery_before_native"] = before
    usage["orphan_results"] = len(results.keys() - calls.keys())
    if terminal not in ("stop", "error", "aborted", "toolUse", "length", "missing"):
        terminal = "other"
    return dict(
        session=sid,
        run=path.parent.parent.name if path != parent else "parent",
        role=role,
        lane=lane,
        attempt=attempt,
        start_ms=max(start, since),
        end_ms=end,
        terminal=terminal,
        reported_outcome=outcome,
        usage=usage,
        tools=dict(tools),
        signals=signals,
        action_literals=literals,
        before_native=first,
        samples=samples,
        batches=batches,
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("parents", type=Path, nargs="+")
    parser.add_argument("--until", type=timestamp, required=True)
    parser.add_argument("--since", type=timestamp, default=0)
    parser.add_argument("--first-until", type=timestamp)
    parser.add_argument("--continuation-since", type=timestamp)
    parser.add_argument("--expect", action="append", default=[])
    parser.add_argument("--run", action="append", default=[])
    parser.add_argument("--children-since", type=timestamp, default=0)
    parser.add_argument("--details", action="store_true")
    args = parser.parse_args()
    gaps = Counter()
    seen = set()
    rows = []
    found = set()
    wanted = set(args.run)
    expected = set(args.expect) | wanted
    if args.until <= args.since or not all(RUN.fullmatch(x) for x in expected):
        parser.error("invalid window or run ID")
    for index, parent in enumerate(args.parents):
        since = max(args.since, args.continuation_since or 0) if index else args.since
        if parent.parent != ROOT or parent.suffix != ".jsonl":
            parser.error("use .pi/sessions/NAME.jsonl")
        directory = parent.with_suffix("")
        paths = [parent]
        if directory.is_symlink() or not directory.is_dir():
            gaps["missing_children"] += 1
        else:
            for run in sorted(directory.iterdir()):
                if not RUN.fullmatch(run.name) or (wanted and run.name not in wanted):
                    continue
                if run.is_symlink() or not run.is_dir():
                    gaps["unsafe_run"] += 1
                    continue
                for attempt in run.glob("run-*"):
                    if attempt.is_symlink():
                        gaps["unsafe_attempt"] += 1
                        continue
                    paths.append(attempt / "session.jsonl")
        for path in paths:
            try:
                start = (
                    max(since, args.children_since)
                    if index and path != parent
                    else since
                )
                end = (
                    min(args.until, args.first_until)
                    if index == 0 and args.first_until
                    else args.until
                )
                r = scan(path, parent, end, start, seen, gaps)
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
            if r:
                rows.append(r)
                found.add(r["run"])
                if args.details:
                    print(json.dumps(r, separators=(",", ":")))
    if expected - found:
        gaps["missing_runs"] = len(expected - found)
    if not rows:
        gaps["empty_window"] += 1
    print(
        json.dumps(
            dict(
                schema="bof3.performance/v1",
                gaps=gaps,
                missing_runs=sorted(expected - found),
                **summary(rows),
            ),
            separators=(",", ":"),
        )
    )
    return int(bool(gaps))


if __name__ == "__main__":
    raise SystemExit(main())
