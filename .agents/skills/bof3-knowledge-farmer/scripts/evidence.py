"""Read bounded BOF3 attempt histories and pinned source changes."""

from __future__ import annotations

import difflib
import hashlib
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools/python"))
sys.path.insert(
    0, str(Path(__file__).resolve().parents[2] / "bof3-performance/scripts")
)
from harness.common.files import read_file
from harness.domain.ids import parse_function_id
from ledger import RUN, checked, sweep_rows

ROOT = Path(__file__).resolve().parents[4]
SCORE = re.compile(r"(?<![\d/])(\d+)/(\d+)(?![\d/])")


def read(path, owner=Path("out")):
    path = checked(Path(path), owner)
    return read_file(ROOT, str(path), max_bytes=16 << 20)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def selector(value):
    return str(parse_function_id(value))


def lift_result(run, lane):
    if not RUN.fullmatch(run):
        raise ValueError("invalid lift run")
    folder = Path(".pi/sessions/subagent-artifacts")
    path = folder / f"{run}_bof3-lifter_output.md"
    data = read(path, folder).decode().strip()
    if data.startswith("```json\n"):
        data = data.split("```", 2)[1].removeprefix("json\n")
    report = json.loads(data)
    if report.get("lane") != lane:
        raise ValueError("foreign lift result")
    return report


def load_report(path):
    data = read(path)
    if path.suffix == ".log":
        batches = list(sweep_rows(data.decode()))
        if not batches:
            raise ValueError("missing sweep footer")
        return {"sweep_batches": batches}
    report = json.loads(data)
    if not isinstance(report, dict):
        raise ValueError("expected report object")
    return report


def attempts(report, path):
    rows = report.get("ledger") or []
    count = report.get("ledger_count", len(rows))
    link = (report.get("ledger_path") or "").removesuffix("#/ledger")
    if not rows and link and link != str(path):
        source = Path(link)
        if (
            source.parent.parent != path.parent
            or not source.parent.name.startswith(path.stem + "-attempt-")
            or source.name != "report.json"
        ):
            raise ValueError("ledger outside lane")
        data = read(source)
        if link != report.get("prior_report") or digest(data) != report.get(
            "prior_report_sha256"
        ):
            raise ValueError("unverified prior ledger")
        rows = json.loads(data)["ledger"]
    if not isinstance(rows, list) or len(rows) != count:
        raise ValueError("ledger count mismatch")
    best = {}
    baseline = report.get("baseline")
    if isinstance(baseline, dict):
        baseline = baseline.get("evidence")
    initial = SCORE.search(str(baseline))
    if initial:
        best[int(initial[2])] = int(initial[1])
    improvements = []
    retained = []
    previous = None
    seen = set()
    for row in rows:
        number = row["attempt"]
        if (
            type(number) is not int
            or number < 0
            or (previous is not None and not previous <= number <= previous + 1)
        ):
            raise ValueError("nonconsecutive attempt numbers")
        identity = number, str(row["shape"])
        if identity in seen:
            raise ValueError("duplicate attempt and shape")
        seen.add(identity)
        previous = number
        measured = str(row.get("measured", ""))
        item = [number, str(row.get("shape", ""))[:145], measured[:85]]
        if row.get("disposition") == "retained":
            retained.append(item)
        match = SCORE.search(measured)
        if not match or "->" in measured[: match.start()]:
            continue
        score, total = map(int, match.groups())
        if initial and total != int(initial[2]):
            continue
        if total and best.get(total, -1) < score <= total:
            improvements.append(item)
            best[total] = score
    return dict(count=count, highs=improvements[-3:], retained=retained[-2:])


def gate_member(path, key):
    matches = []
    for envelope in json.loads(read(path)):
        gate = envelope["result"]
        if envelope["exit_code"] != 0 or gate.get("passed") is False:
            raise ValueError("failed parent check")
        if gate.get("schema") != "harness.lift-gate/v1":
            continue
        for member in gate["members"]:
            if selector(member["selector"]) != key:
                continue
            if (
                gate["passed"] is not True
                or gate["diff_check"] != 0
                or member.get("bytes") != "MATCH"
                or member.get("exit_code") != 0
            ):
                raise ValueError("failed parent gate")
            matches.append(member)
    if len(matches) != 1:
        raise ValueError("missing or ambiguous gate member")
    return matches[0]


def verify_match(member, key, source_hash):
    evidence = member.get("evidence", "")
    match = re.match(
        r"MATCH (\S+) insn=(\d+)/(\d+)\(100\.00%\) bytes=(\d+)->(\d+)", evidence
    )
    if (
        not match
        or selector(match[1]) != key
        or match[2] != match[3]
        or not int(match[2])
        or match[4] != match[5]
        or not int(match[4])
        or member.get("bytes", "MATCH") != "MATCH"
        or member.get("exit_code", 0) != 0
        or member.get("verdict", "PASS") != "PASS"
        or selector(member.get("selector", key)) != key
        or not re.fullmatch("[a-f0-9]{64}", source_hash)
    ):
        raise ValueError("missing or inconsistent exact evidence")
    return evidence.splitlines()[0][:160]


def source_diff(before, new, old_hash):
    old = read(before)
    if digest(old) != old_hash:
        raise ValueError("source drift; diff withheld")
    if max(len(old), len(new)) > 512 << 10:
        raise ValueError("source too large for inline diff")
    lines = difflib.unified_diff(
        old.decode().splitlines(), new.decode().splitlines(), n=0
    )
    changes = [
        line[:155]
        for line in lines
        if line.startswith(("+", "-"))
        and not line.startswith(("+++", "---"))
        and not line[1:].lstrip().startswith(("* ", "/*"))
    ]
    return dict(changed_lines=len(changes), excerpt=changes[:12])


def sweep_summary(report, path):
    seen = {}
    scored = missing = verified = 0
    winners = []
    for batch in report.get("sweep_batches", []):
        identity = (batch["id"], batch["baseline_sha256"])
        if identity in seen:
            if seen[identity] != batch:
                raise ValueError("conflicting sweep identity")
            continue
        seen[identity] = batch
        counts = [batch[key] for key in ("scored", "failed", "unrun")]
        if (
            not all(type(v) is int and v >= 0 for v in counts)
            or sum(counts) != batch["submitted"]
        ):
            raise ValueError("inconsistent sweep totals")
        scored += counts[0]
        missing += sum(counts[1:])
        if not batch.get("response_sha256") or path.parent.name != "out":
            continue
        name = batch["id"] + ".response.json"
        if (
            Path(name).name != name
            or batch.get("response_path", "out/" + name) != "out/" + name
        ):
            raise ValueError("invalid response path")
        raw = read(path.parent / name)
        footers = list(sweep_rows(raw.decode()))
        if (
            digest(raw) != batch["response_sha256"]
            or len(footers) != 1
            or any(batch.get(k) != v for k, v in footers[0].items())
        ):
            raise ValueError("sweep receipt mismatch")
        verified += 1
        for envelope in json.loads(raw):
            for line in envelope["stdout"].splitlines():
                if re.fullmatch(r"\S+\s+(\d+)/\1\s+(\d+)->\2\s+-", line.strip()):
                    winners.append(line.split()[0][:90])
    return dict(
        batches=len(seen),
        verified=verified,
        scored=scored,
        failed_or_unrun=missing,
        exact_candidates=winners[:3],
    )
