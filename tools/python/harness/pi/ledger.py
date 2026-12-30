"""Read authorized Pi sessions and sweep records without exposing message text."""

from __future__ import annotations

from collections import Counter, defaultdict
from collections.abc import Iterator
from datetime import datetime
import hashlib
import json
import math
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
    "policy_block": r"^\[lift-policy\] ",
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


def select_paths(
    parents: list[Path], runs: set[str], gaps: Counter
) -> Iterator[tuple[int, Path, Path]]:
    if not parents or not all(RUN.fullmatch(run) for run in runs):
        raise ValueError("expected parent sessions and valid run IDs")
    if any(
        parent.parent != ROOT or parent.suffix != ".jsonl" or parent.stem in (".", "..")
        for parent in parents
    ):
        raise ValueError("use .pi/sessions/NAME.jsonl")
    for index, parent in enumerate(parents):
        try:
            checked(parent)
        except (OSError, ValueError) as error:
            gaps[type(error).__name__] += 1
            continue
        yield index, parent, parent
        directory = parent.with_suffix("")
        if directory.is_symlink() or not directory.is_dir():
            gaps["missing_children"] += 1
            continue
        candidates = (
            (directory / run for run in sorted(runs))
            if runs
            else sorted(directory.iterdir())
        )
        for run in candidates:
            if runs and not run.exists() and not run.is_symlink():
                continue
            if not RUN.fullmatch(run.name) or (runs and run.name not in runs):
                continue
            if run.is_symlink() or not run.is_dir():
                gaps["unsafe_run"] += 1
                continue
            for attempt in run.glob("run-*"):
                if attempt.is_symlink():
                    gaps["unsafe_attempt"] += 1
                    continue
                try:
                    path = checked(attempt / "session.jsonl")
                except (OSError, ValueError) as error:
                    gaps[type(error).__name__] += 1
                    continue
                yield index, parent, path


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
    if "Parent recovery evidence only:" in task:
        role = "recovery"
    recovery = re.search(r"out/lift-batches/parent-([\w-]+)-[a-f0-9]{8}", task)
    if role == "recovery" and recovery:
        return role, recovery[1], "unmarked"
    key = re.search(r"Report key: ([\w-]+)-lift-(\d+)", task)
    if not key:
        key = re.search(r"Lift ([\w-]+) attempt (\d+)", name)
    lane = re.search(r'\b["\']?lane["\']?\s*:\s*["\']([\w-]{1,64})["\']', task)
    lane = lane or re.search(
        r"(?:lane [\'\"]?|Macro handoff |Name (?:debt )?|Review )([\w-]+)", name
    )
    return (
        role,
        key[1] if key else lane[1] if lane else "unknown",
        key[2] if key else "unmarked",
    )


PROBE_SIGNALS = {
    "manual_probe": re.compile(r"\bbin/cc\b|\bfrom score import score\b"),
    "harness_inspection": re.compile(
        r"tools/python/harness/|\b(?:from|import) harness\."
    ),
    "instruction_lookup": re.compile(
        r"(?:\.pi|\.agents)/skills/[^\s]+\.md\b|\bSKILL\.md\b"
    ),
    "script_inspection": re.compile(
        r"(?:\b(?:grep|rg|sed|cat|head|tail|less)\b[^\n;]*skills/[^\s]+\.py\b|skills/[^\s]+\.py\s+--help)"
    ),
}


def operation_label(tool, actions, args):
    from harness.registry import DOMAINS

    if len(actions) > 1:
        return "harness batch"
    if not actions:
        return tool
    action = actions[0]
    domain, _, verb = action.partition(" ")
    if domain not in DOMAINS or (verb and verb not in DOMAINS[domain].actions):
        return tool
    if tool == "bof3_harness" and action in {"macros", "naming", "types", "combiner"}:
        batch = args.get("batch")
        params = (
            batch[0].get(action)
            if batch and isinstance(batch[0], dict)
            else args.get("args")
        )
        command = params.get("command") if isinstance(params, dict) else None
        if command in ("list", "check", "review", "packet", "rename", "batch"):
            return f"{action} {command}"
    return action


def operation(block):
    from harness.pi.search import CREDENTIAL

    tool = block.get("name", "unknown")
    if not re.fullmatch(r"[\w.-]{1,90}", tool) or CREDENTIAL.search(tool):
        tool = "unknown"
    args = block.get("arguments") or {}
    cmd = args.get("command") or args.get("code") or ""
    if not isinstance(cmd, str):
        cmd = ""
    family = "sweep-family.py" in cmd and "--check-only" not in cmd
    packet = bool(
        re.search(
            r"(?:^|\s)python3?\s+(?:-B\s+)?(?:\S*/)?lane-packet\.py\s+(?!-h\b|--help\b)\S",
            cmd,
        )
    )
    harness = "bin/harness" in cmd or family or packet
    actions = ["lift sweep"] if family else ACTION.findall(cmd) if harness else []
    startup = bool(re.search(r"bin/harness context\s+\S+", cmd))
    measured_request = False
    if tool == "bof3_harness":
        harness = True
        requests = args.get("batch") or [{args.get("action"): args.get("args", {})}]
        actions = [
            node
            for request in requests
            if isinstance(request, dict)
            for node in request
            if isinstance(node, str)
            and re.fullmatch(r"[a-z][a-z0-9-]*(?: [a-z][a-z0-9-]*)?", node)
        ]
        for request in requests:
            if not isinstance(request, dict):
                continue
            for node, params in request.items():
                if not isinstance(params, dict):
                    continue
                if (
                    node in ("lift first-pass", "lift packet")
                    and "source_line" not in params
                ):
                    measured_request = True
                if node not in ("macros", "combiner", "naming"):
                    continue
                if node == "macros" and params.get("command") == "review":
                    startup = measured_request = True
                if params.get("command") == "packet":
                    startup |= (
                        not params.get("offset")
                        and "proposals" not in params
                        and (node != "combiner" or params.get("verify") is True)
                    )
                    measured_request |= (
                        node == "macros" and params.get("compare") is True
                    ) or (node == "combiner" and params.get("verify") is True)
                if (
                    node in ("combiner", "naming")
                    and params.get("command") == "check"
                    and params.get("selectors")
                ):
                    measured_request = True
        startup = (
            startup
            or (
                actions == ["lift packet"]
                and isinstance(requests[0].get("lift packet"), dict)
                and requests[0]["lift packet"].get("prefill") is True
            )
            or (
                actions == ["context"]
                and isinstance(requests[0].get("context"), dict)
                and set(requests[0]["context"]) == {"role"}
            )
        )
    native = (
        measured_request
        or "lift family" in actions
        or family
        or packet
        or (harness and bool(NATIVE.search(cmd)))
        or any(NATIVE.fullmatch(node) for node in actions)
        or ("combiner-validate.py" in cmd and "--selectors" in cmd)
        or ("naming-lane.py" in cmd and "--no-check" not in cmd)
    )
    discovery = (
        tool in DISCOVERY
        or bool(
            re.search(r"(?:^|[;|&\n])\s*(?:rg|grep|ls|head|cat|sed|find|wc)\s", cmd)
        )
        or "context" in actions
        or "catalog" in actions
    )
    fingerprint = hashlib.sha256(
        json.dumps([tool, args], sort_keys=True).encode()
    ).digest()
    target = cmd or str(args.get("path", ""))
    probes = [name for name, pattern in PROBE_SIGNALS.items() if pattern.search(target)]
    if tool == "read" and "/skills/" in target and target.endswith(".py"):
        probes.append("script_inspection")
    return (
        tool,
        fingerprint,
        actions,
        startup,
        native,
        discovery,
        harness,
        probes,
        operation_label(tool, actions, args),
    )


def sweep_rows(output):
    try:
        data = json.loads(output)
    except (ValueError, TypeError):
        return
    yield from batch_rows(data)


def batch_rows(data):
    for entry in data if isinstance(data, list) else [data]:
        if not isinstance(entry, dict):
            continue
        payload = entry.get("result", entry)
        if not isinstance(payload, dict):
            continue
        row = payload.get("sweep_batch", payload.get("batch"))
        if not isinstance(row, dict):
            continue
        try:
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


def measured_actions(message, actions):
    details = message.get("details")
    if (
        message.get("toolName") != "bof3_harness"
        or message.get("isError")
        or not isinstance(details, dict)
    ):
        return
    output = details.get("output")
    if (
        details.get("exit_code") != 0
        or not isinstance(output, list)
        or len(output) != len(actions)
    ):
        return
    for action, row in zip(actions, output, strict=True):
        if (
            not isinstance(row, dict)
            or row.get("status") != "ok"
            or row.get("exit_code") != 0
        ):
            continue
        payload = row.get("result")
        if isinstance(payload, dict):
            yield action, payload


def sweep_evidence(action, payload):
    batch = next(batch_rows(payload), None)
    variants = payload.get("variants")
    if (
        not batch
        or not isinstance(variants, list)
        or not len(variants) == batch["scored"] == batch["submitted"]
    ):
        return None
    if action == "lift family":
        distinct = payload.get("distinct_diffs")
    else:
        if not all(
            isinstance(v, dict) and isinstance(v.get("patch"), str) for v in variants
        ):
            return None
        distinct = len({v["patch"] for v in variants})
    if type(distinct) is not int or not 0 < distinct <= len(variants):
        return None
    return dict(
        baseline=batch["baseline_sha256"],
        distinct=distinct,
        repeated=action == "lift family"
        and payload.get("repeated_plateau") is True
        and payload.get("new_diffs") == 0,
    )


def gate_evidence(payload, baselines, call):
    from harness.pi.search import SELECTOR, CREDENTIAL

    selector = payload.get("selector")
    if payload.get("gate") == "DIFFER":
        if (
            not isinstance(selector, str)
            or "@" not in selector
            or not SELECTOR.fullmatch(selector)
            or CREDENTIAL.search(selector)
        ):
            return None
        score = payload["instructions"]["match_percent"]
        digest = payload["source_sha256"]
        if (
            type(score) in (int, float)
            and 0 <= score <= 100
            and re.fullmatch("[a-f0-9]{64}", digest)
        ):
            baselines[selector] = (score, digest, call)
        return None
    if "results" in payload:
        (result,) = payload["results"]
        gate = result["gate"]
        selector = result["selector"]
        score = result["score"]
        digest = result["source_sha256"]
        if gate["verdict"] not in ("PASS", "FAIL"):
            return None
        passed = gate["verdict"] == "PASS"
    else:
        gate = payload["gate"]
        selector = gate["selector"]
        score = gate["score"]
        digest = gate["input_generation"]["source"]
        passed = payload["passed"]
    if (
        selector not in baselines
        or type(score) not in (int, float)
        or not 0 <= score <= 100
    ):
        return None
    before, original, initial = baselines[selector]
    if "input_generation" in gate and gate["input_generation"]["source"] != digest:
        return None
    if (
        gate.get("selector", selector) != selector
        or gate.get("score", score) != score
        or gate.get("diff_check", payload.get("diff_check")) != 0
        or not re.fullmatch("[a-f0-9]{64}", digest)
    ):
        return None
    if (
        passed is True
        and gate["exit_code"] == 0
        and gate["bytes"] == "MATCH"
        and digest != original
    ):
        outcome = "exact"
    elif passed is False and gate["exit_code"] == 1 and gate["bytes"] == "DIFFER":
        if digest != original and score > before:
            if gate["evidence"]["metadata"]["status"] != "agrees":
                return None
            outcome = "improved"
        elif digest == original and score == before:
            outcome = "unchanged"
        else:
            return None
    else:
        return None
    return dict(
        selector=selector,
        baseline_call=initial,
        final_call=call,
        before=before,
        after=score,
        outcome=outcome,
    )


def reported_outcome(message):
    for candidate in re.findall(r"```(?:json)?\s*(.*?)```", message, re.S) or [message]:
        try:
            report = json.loads(candidate)
        except ValueError:
            continue
        if not isinstance(report, dict):
            continue
        if (
            report.get("passed") is True
            and "native_exact" in report
            and "family_size" in report
        ):
            return "preview"
        for key in ("outcome", "naming", "macro", "verdict", "status", "workflow"):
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
                "preview",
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


def file_generation(path: Path) -> str:
    info = checked(path).lstat()
    return f"v2:{info.st_dev}:{info.st_ino}:{info.st_size}:{info.st_mtime_ns}:{info.st_ctime_ns}"


def bucket(values: set[str], empty: str = "unknown") -> str:
    if not values:
        return empty
    return next(iter(values)) if len(values) == 1 else "mixed"


def scan(path, parent, until, since, seen, gaps):
    from harness.pi.search import CREDENTIAL, SELECTOR, call_terms

    models = set()
    selectors = set()
    errors = set()
    calls = {}
    results = {}
    name = task = ""
    blind = False
    terminal = "missing"
    outcome = "unknown"
    usage = Counter()
    literals = Counter()
    signals = Counter()
    seen_args = set()
    samples = []
    batches = []
    baselines = {}
    gates = []
    sweeps = []
    ambiguous = set()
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
            if role == "user":
                request = text(m)
                blind |= "BOF3_BLIND_EXERCISE" in request
                if not task:
                    task = request[:5000]
            if time < since:
                continue
            end = max(end, time)
            if role == "assistant":
                model = m.get("model")
                models.add(
                    model
                    if isinstance(model, str)
                    and re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9._:/-]{0,127}", model)
                    and not CREDENTIAL.search(model)
                    else "unknown"
                )
                terminal = m.get("stopReason", "unknown")
                if terminal in ("error", "aborted"):
                    errors.add(terminal)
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
                if tokens.get("totalTokens") is None:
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
                        ambiguous.add(cid)
                        continue
                    selectors.update(
                        term for term in call_terms(b) if SELECTOR.fullmatch(term)
                    )
                    calls[cid] = operation(b)
            elif role == "toolResult":
                cid = m.get("toolCallId")
                if cid in results:
                    usage["duplicate_results"] += 1
                    ambiguous.add(cid)
                    continue
                evidence = []
                if cid in calls and calls[cid][0] == "bof3_harness":
                    for action, payload in measured_actions(m, calls[cid][2]):
                        if action == "lift first-pass":
                            native = payload.get("evidence") or {}
                            pins = payload.get("pins") or {}
                            if not isinstance(native, dict) or not isinstance(
                                pins, dict
                            ):
                                continue
                            distinct, scored = (
                                native.get("distinct_diffs"),
                                native.get("scored"),
                            )
                            if (
                                type(scored) is int
                                and type(distinct) is int
                                and 0 < distinct <= scored
                                and re.fullmatch(
                                    "[0-9a-f]{64}", str(pins.get("source"))
                                )
                            ):
                                evidence.append(
                                    (
                                        action,
                                        dict(
                                            baseline=pins["source"],
                                            distinct=distinct,
                                            repeated=False,
                                        ),
                                    )
                                )
                        elif action in ("lift family", "lift sweep"):
                            sweep = sweep_evidence(action, payload)
                            if sweep:
                                evidence.append((action, sweep))
                        elif action == "lift packet" and (
                            "gate" in payload or "results" in payload
                        ):
                            evidence.append((action, payload))
                output = text(m)
                results[cid] = (
                    evidence,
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
    timings = defaultdict(list)
    first = None
    before = 0
    for index, (
        cid,
        (tool, identity, actions, startup, native, discovery, harness, probes, label),
    ) in enumerate(calls.items()):
        t = tools[tool]
        t["calls"] += 1
        evidence, duration, error, flags, rows = results.get(
            cid, ([], None, False, [], [])
        )
        flags.extend(probes)
        if error and "policy_block" in flags:
            errors.add("policy_block")
            t["policy_blocks"] += 1
            error = False
        repeat = identity in seen_args
        seen_args.add(identity)
        if (
            type(duration) not in (int, float)
            or duration < 0
            or not math.isfinite(duration)
        ):
            t["missing_ms"] += 1
            duration = None
        else:
            t["ms"] += duration
        timings[label].append(duration)
        if cid not in results:
            t["missing_results"] += 1
        if error:
            errors.add(bucket(set(flags) & SIGNALS.keys(), "tool_error"))
            t["errors"] += 1
        if duration is not None and duration >= 10000:
            t["slow"] += 1
        if repeat:
            t["repeats"] += 1
        if startup:
            t["startup"] += 1
        if native and first is None and "policy_block" not in flags:
            first = index
        if discovery and not startup:
            t["discovery"] += 1
            if first is None:
                before += 1
            if repeat:
                t["repeat_discovery"] += 1
        if harness:
            t["harness_calls"] += 1
        if "context" in actions and not startup:
            t["refills"] += 1
        if harness and not actions and not startup:
            t["opaque_wrappers"] += 1
        literals.update(actions)
        signals.update(flags)
        safe_id = cid if CALL.fullmatch(cid) else "redacted"
        if cid not in ambiguous and not blind:
            for action, payload in evidence:
                if action == "lift packet":
                    try:
                        gate = gate_evidence(payload, baselines, safe_id)
                    except (KeyError, TypeError, ValueError, AttributeError):
                        continue
                    if gate:
                        gates.append(gate)
                else:
                    sweeps.append(dict(call=safe_id, **payload))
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
        if (
            harness
            and rows
            and len(rows)
            == (actions.count("lift sweep") + actions.count("lift family") or 1)
        ):
            for batch in rows:
                batches.append(dict(call=safe_id, **batch))
        elif "lift family" in actions or "lift sweep" in actions or (harness and rows):
            t["ambiguous_sweeps"] += 1
    role, lane, attempt = (
        classify(name, task) if path != parent else ("parent", "parent", "-")
    )
    if CREDENTIAL.search(lane) or len(lane) > 64:
        lane = "unknown"
    usage["span_ms"] = end - max(start, since)
    if first is not None:
        usage["calls_before_native"] = first
    else:
        usage["no_native_marker"] = 1
    usage["discovery_before_native"] = before
    usage["orphan_results"] = len(results.keys() - calls.keys())
    if terminal not in ("stop", "error", "aborted", "toolUse", "length", "missing"):
        terminal = "other"
    agent = re.search(
        r"\bbof3-(?:lifter|namer|macro|reviewer|cleaner|performance|combiner)\b",
        name,
    )
    targets = {selector for selector in selectors if "@" in selector}
    targets.update(selectors - {target.partition("@")[0] for target in targets})
    return dict(
        agent="parent" if path == parent else agent[0] if agent else "unknown",
        model=bucket(models),
        selector=bucket(targets),
        error_classification=bucket(errors, "none"),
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
        timings=timings,
        signals=signals,
        action_literals=literals,
        before_native=first,
        samples=samples,
        batches=batches,
        blind_control=blind,
        verified_gates=gates,
        measured_sweeps=sweeps,
        potential_avoidable_dispatch=(
            path != parent
            and len(baselines) == len(gates) == 1
            and gates[0]["outcome"] == "unchanged"
            and len(sweeps) > 0
            and len(sweeps) == literals["lift family"] + literals["lift sweep"]
            and all(
                s["repeated"] and s["baseline"] == baselines[gates[0]["selector"]][1]
                for s in sweeps
            )
        ),
    )
