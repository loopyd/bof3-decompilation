"""Run one recovery command against private source, build and output mounts."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools/python"))
from harness.common.directory import validate_repo_path
from harness.common.files import read_file
from harness.domain.ids import parse_function_id


def checked_file(root, name):
    validate_repo_path(name)
    path = root / name
    info = path.lstat()
    if path.resolve() != path or not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
        raise ValueError(f"unsafe lane input: {name}")
    return read_file(root, name, max_bytes=16 << 20)


def directory(path):
    if path.resolve() != path or not path.is_dir():
        raise ValueError(f"unsafe lane directory: {path}")
    return str(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("admission")
    parser.add_argument("selector")
    parser.add_argument("--retry", type=int, default=0)
    parser.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    root = Path.cwd()
    selector = str(parse_function_id(args.selector))
    if not args.admission.startswith("out/") or not args.command:
        parser.error("expected admission and command")
    row = json.loads(checked_file(root, args.admission))[selector]
    review = row["review"]
    if not review.startswith("out/"):
        parser.error("expected parent review under out/")
    facts = json.loads(checked_file(root, review))[selector]
    key = f"parent-{row['lane']}-{selector.split('@')[1]}"
    if not re.fullmatch(r"[\w-]+", key) or args.retry < 0:
        parser.error("lane identity mismatch")
    source = facts["source"]
    pins = row["gate"]["input_generation"]
    if (
        row["saved"] is not False
        or row["status"] != "reconciled-partial"
        or facts["classification"] != "reconciled"
        or facts["lane"] != row["lane"]
        or facts["input_generation"] != pins
        or row["gate"]["selector"] != selector
        or not source.startswith("src/bof3/")
        or not source.endswith(".c")
    ):
        parser.error("unverified admission")
    baseline = checked_file(root, source)
    if hashlib.sha256(baseline).hexdigest() != pins["source"]:
        parser.error("source drift")
    parent = root / "out/lift-batches"
    directory(parent)
    lane = parent / (f"{key}-retry{args.retry}" if args.retry else key)
    if args.command == ["init"]:
        lane.mkdir()
        for name in ("build", "out"):
            (lane / name).mkdir()
        (lane / "source.c").write_bytes(baseline)
        (lane / "pins.json").write_text(json.dumps(pins))
        return
    directory(lane)
    if (
        checked_file(root, str((lane / "source.c").relative_to(root))) != baseline
        or json.loads(checked_file(root, str((lane / "pins.json").relative_to(root))))
        != pins
    ):
        parser.error("private source or pin drift; preserve for parent recovery")
    cmd = [
        "bwrap",
        "--unshare-all",
        "--die-with-parent",
        "--new-session",
        "--cap-drop",
        "ALL",
        "--ro-bind",
        "/",
        "/",
        "--proc",
        "/proc",
        "--dev",
        "/dev",
        "--tmpfs",
        "/tmp",
        "--tmpfs",
        "/run",
        "--chdir",
        str(root),
        "--bind",
        directory(lane / "build"),
        str(root / "build"),
        "--bind",
        directory(lane / "out"),
        str(root / "out"),
        "--bind",
        str(lane / "source.c"),
        str(root / source),
    ]
    for name in ("out/binaries", "out/bindings"):
        path = directory(root / name)
        cmd.extend(["--ro-bind", path, path])
    history = [facts["previous"]]
    for attempt in range(args.retry):
        prior = parent / (f"{key}-retry{attempt}" if attempt else key) / "out"
        if not prior.is_dir():
            continue
        directory(prior)
        for file in [
            prior / "live.json",
            prior / "report.json",
            *sorted(prior.glob("parent-*-report.json")),
            *sorted(prior.glob("*.response.json")),
        ]:
            if file.is_file():
                history.append(str(file.relative_to(root)))
    for name in dict.fromkeys([args.admission, review, *history]):
        if not name.startswith("out/"):
            parser.error("expected owned report path")
        checked_file(root, name)
        cmd.extend(["--ro-bind", str(root / name), str(root / name)])
    if args.command == ["prepare"]:
        request = {
            "lift gate": {
                "target_id": selector.split("@")[0],
                "selectors": [selector],
                "generation": True,
                "json": True,
                "decode_json": True,
            }
        }
        result = subprocess.run(
            [*cmd, "--", "bin/harness"],
            input=json.dumps([request]),
            text=True,
            capture_output=True,
        )
        with (lane / "private-gate.json").open("x") as receipt:
            receipt.write(result.stdout)
        if result.returncode != 1:
            parser.error(result.stderr or "expected measured partial")
        try:
            rows = json.loads(result.stdout)
        except ValueError:
            parser.error("invalid private gate response")
        if (
            not isinstance(rows, list)
            or len(rows) != 1
            or not isinstance(rows[0], dict)
        ):
            parser.error("expected one private gate envelope")
        envelope = rows[0]
        payload = envelope.get("result")
        if (
            not isinstance(payload, dict)
            or envelope.get("status") != "error"
            or envelope.get("exit_code") != 1
            or payload.get("diff_check") != 0
            or payload.get("passed") is not False
        ):
            parser.error("private gate did not measure a partial")
        members = payload.get("members")
        if (
            not isinstance(members, list)
            or len(members) != 1
            or not isinstance(members[0], dict)
        ):
            parser.error("expected one private gate member")
        member = members[0]
        private = member.get("input_generation")
        if (
            not isinstance(private, dict)
            or member.get("selector") != selector
            or member.get("bytes") != "DIFFER"
            or member.get("exit_code") != 1
            or member.get("evidence") != row["gate"]["evidence"]
            or any(private.get(k) != pins[k] for k in ("source", "target_inputs"))
            or not re.fullmatch("v1:[a-f0-9]{64}", str(private.get("compiler")))
        ):
            parser.error("private gate differs from parent measurement")
        index = []
        for name in history:
            data = checked_file(root, name)
            try:
                record = json.loads(data)
            except ValueError:
                record = None
            entry = {
                "path": name,
                "sha256": hashlib.sha256(data).hexdigest(),
                "format": "text",
            }
            if isinstance(record, dict):
                ledger = record.get("ledger")
                entry.update(
                    format="report",
                    fields=sorted(record),
                    ledger_count=record.get(
                        "ledger_count",
                        len(ledger) if isinstance(ledger, list) else None,
                    ),
                )
            elif isinstance(record, list):
                entry.update(format="envelopes", count=len(record))
            index.append(entry)
        with (lane / "out/private-review.json").open("x") as stream:
            json.dump(
                {
                    selector: {
                        **facts,
                        "input_generation": private,
                        "parent_generation": pins,
                        "history_index": index,
                    }
                },
                stream,
            )
        with (lane / "out/private-admission.json").open("x") as stream:
            json.dump(
                {
                    selector: {
                        **row,
                        "gate": member,
                        "review": "out/private-review.json",
                    }
                },
                stream,
            )
        return
    os.execvp(cmd[0], [*cmd, "--", *args.command])


if __name__ == "__main__":
    main()
