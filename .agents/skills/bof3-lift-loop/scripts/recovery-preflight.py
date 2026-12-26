"""Compare retained recovery evidence with one live gate per target."""

from __future__ import annotations

import argparse
from collections import defaultdict
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools/python"))
from harness.common.action_client import run_actions
from harness.domain.ids import parse_function_id


def retained(path, selector):
    report = json.loads(path.read_text())
    if isinstance(report, list):
        rows = [
            member
            for entry in report
            for member in (entry.get("result") or {}).get("members", [])
        ]
        report = {}
    else:
        rows = report.get("results", [report])
    matches = [
        r
        for r in rows
        if r.get("selector") and str(parse_function_id(r["selector"])) == selector
    ]
    if len(matches) != 1:
        raise ValueError("missing or ambiguous retained selector")
    row = matches[0]
    return (
        row.get("input_generation")
        or (row.get("gate") or {}).get("input_generation")
        or report.get("input_generation")
        or report.get("pins")
        or {}
    )


def classify(member, previous):
    pins = member.get("input_generation") or {}
    if not all(
        re.fullmatch(pattern, str(pins.get(key, "")))
        for key, pattern in [
            ("source", "[a-f0-9]{64}"),
            ("compiler", "v1:[a-f0-9]{64}"),
            ("target_inputs", "[a-f0-9]{64}"),
        ]
    ):
        return "invalid"
    if member.get("bytes") == "MATCH" and member.get("exit_code") == 0:
        return "exact-review"
    if member.get("bytes") != "DIFFER" or member.get("exit_code") != 1:
        return "invalid"
    if not all(previous.get(k) for k in ("source", "target_inputs", "compiler")):
        return "unverified"
    if any(previous[k] != pins[k] for k in ("source", "target_inputs")):
        return "input-drift"
    return (
        "unchanged" if previous["compiler"] == pins["compiler"] else "compiler-review"
    )


def verify(path, selector):
    row = json.loads(path.read_text())[selector]
    if row.get("saved") is not False or row.get("status") not in (
        "unchanged",
        "approved-compiler-rebase",
        "reconciled-partial",
    ):
        raise ValueError("selector not admitted by live preflight")
    if row["status"] == "approved-compiler-rebase" and not row.get("approval"):
        raise ValueError("missing compiler rebase evidence")
    history = []
    if row["status"] == "reconciled-partial":
        review = json.loads(Path(row["review"]).read_text())[selector]
        if (
            review.get("classification") != "reconciled"
            or review.get("lane") != row["lane"]
            or review.get("input_generation") != row["gate"]["input_generation"]
            or not review.get("previous")
        ):
            raise ValueError("missing or mismatched parent reconciliation")
        history = review.get("history_index", [])
    target = parse_function_id(selector).target.value
    gate, diff = run_actions(
        Path.cwd(),
        [
            {
                "lift gate": {
                    "target_id": target,
                    "selectors": [selector],
                    "generation_only": True,
                    "json": True,
                    "decode_json": True,
                }
            },
            {
                "lift asm-diff": {
                    "selectors": [selector],
                    "passes": True,
                    "context": 8,
                    "limit": 64,
                    "json": True,
                    "decode_json": True,
                }
            },
        ],
    )
    for output, code in ((gate, 0), (diff, 1)):
        if output["exit_code"] != code or not isinstance(output.get("json"), dict):
            raise ValueError(
                output.get("stderr") or f"unexpected exit {output['exit_code']}"
            )
        members = output["json"].get("members")
        if (
            not isinstance(members, list)
            or len(members) != 1
            or not isinstance(members[0], dict)
            or members[0].get("selector") != selector
        ):
            raise ValueError("wrong or missing selector")
    pins = gate["json"]["members"][0]["input_generation"]
    member = diff["json"]["members"][0]
    if (
        not isinstance(pins, dict)
        or pins != row["gate"]["input_generation"]
        or member.get("byte_match") is not False
        or not isinstance(member.get("compiler"), dict)
        or member["compiler"].get("source_sha256") != pins["source"]
    ):
        raise ValueError("generation drift or missing partial compiler evidence")
    print(
        json.dumps(
            {
                "gate": row["gate"],
                "diff": member,
                "history_index": history,
                "fields": {
                    "gate": sorted(row["gate"]),
                    "diff": sorted(member),
                    "compiler": sorted(member["compiler"]),
                },
                "diagnostics": [
                    "gate.evidence",
                    "diff.first_mismatch",
                    "diff.window",
                    "diff.compiler.passes.rtl",
                    "diff.compiler.passes.cse",
                ],
                "limits": "context 0..32, limit 1..256; sweep is text, no json or decode_json; check status, exit_code, detail, stderr before projection",
                "evidence_path": str(path),
                "sweep": {
                    "lift sweep": {
                        "selector": selector,
                        "source": member["source"],
                        "baseline_sha256": pins["source"],
                        "batch_id": "BATCH",
                        "variants": ["out/VARIANT.c"],
                    }
                },
            }
        )
    )
    return 0


def show_packet(path):
    packet = json.loads(path.read_text())
    diff = packet["diff"]
    print(diff["selector"], diff["source"], diff["first_mismatch"])
    for row in diff["window"]["rows"][:64]:
        if row["differs"]:
            print(
                row["index"],
                row.get("original") or "<absent>",
                "=>",
                row.get("current") or "<absent>",
            )
    for name, evidence in diff["compiler"]["passes"].items():
        lines = evidence.get("lines", [])
        print(name, "available:", evidence.get("available"), "lines:", len(lines))
        for line in lines[:8]:
            print(line["line"], line["text"][:180])
    print("history:", json.dumps(packet.get("history_index", [])))
    print("sweep:", json.dumps(packet["sweep"]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--show", type=Path)
    parser.add_argument("state", type=Path, nargs="?")
    parser.add_argument("--verify", type=Path)
    parser.add_argument(
        "--compiler-rebase",
        type=Path,
        help="parent-approved selector to old and new compiler pins plus evidence",
    )
    parser.add_argument(
        "--saved",
        action="store_true",
        help="audit prior probes only; never grants admission",
    )
    parser.add_argument("--selectors", nargs="+")
    args = parser.parse_args()
    if args.show:
        try:
            show_packet(args.show)
        except (KeyError, TypeError, ValueError, OSError, AttributeError) as error:
            parser.error(f"invalid recovery packet: {error}")
        return 0
    if args.verify:
        if (
            args.state
            or args.saved
            or args.compiler_rebase
            or len(args.selectors or []) != 1
        ):
            parser.error("verify requires one selector and a live admission file")
        try:
            return verify(args.verify, args.selectors[0])
        except (
            KeyError,
            TypeError,
            ValueError,
            OSError,
            RuntimeError,
            AttributeError,
        ) as error:
            print(
                json.dumps(
                    {
                        "verdict": "refused",
                        "selector": args.selectors[0],
                        "error": str(error),
                    }
                )
            )
            return 2
    if not args.state:
        parser.error("supply campaign state")
    approvals = (
        json.loads(args.compiler_rebase.read_text()) if args.compiler_rebase else {}
    )
    entries = json.loads(args.state.read_text())["bof3-lift-lanes-wave-v1"][
        "parentRecovery"
    ]
    groups = defaultdict(list)
    selected = set(args.selectors or ())
    for selector, item in entries.items():
        if item.get("verified") or (selected and selector not in selected):
            continue
        if not selected and bool(item.get("probe")) != args.saved:
            continue
        groups[parse_function_id(selector).target.value].append(selector)
    if not groups or selected - set().union(*groups.values()):
        parser.error("no matching open recovery set")
    if args.saved:
        results = {}
        for refs in groups.values():
            for ref in refs:
                lane = entries[ref]["lane"]
                if not re.fullmatch("[a-zA-Z0-9_-]+", lane):
                    parser.error("invalid lane")
                path = (
                    Path("out/lift-batches")
                    / f"parent-{lane}-{ref.split('@')[1]}"
                    / "live.json"
                )
                envelope = json.loads(path.read_text())[0]
                results[ref] = {
                    "exit_code": envelope["exit_code"],
                    "json": envelope.get("result"),
                    "stderr": envelope.get("stderr") or envelope.get("detail"),
                }
    else:
        requests = [
            {
                "lift gate": {
                    "target_id": target,
                    "selectors": refs,
                    "generation": True,
                    "json": True,
                    "decode_json": True,
                }
            }
            for target, refs in groups.items()
        ]
        outputs = run_actions(Path.cwd(), requests)
        results = {
            ref: output
            for refs, output in zip(groups.values(), outputs, strict=True)
            for ref in refs
        }
    assessment = {}
    for selector, output in results.items():
        item = entries[selector]
        payload = output.get("json")
        if not isinstance(payload, dict):
            payload = {}
        members = payload.get("members")
        rows = (
            [
                row
                for row in members
                if isinstance(row, dict) and row.get("selector") == selector
            ]
            if isinstance(members, list)
            else []
        )
        record = {"lane": item["lane"], "status": "invalid", "saved": args.saved}
        if (
            output["exit_code"] not in (0, 1)
            or len(rows) != 1
            or payload.get("diff_check") != 0
        ):
            record["error"] = (
                output.get("stderr") or "missing member or failed gate checks"
            )
        else:
            member = rows[0]
            record["gate"] = member
            try:
                previous = retained(
                    Path(
                        item["history"][-1] if item.get("history") else item["report"]
                    ),
                    selector,
                )
                record["status"] = classify(member, previous)
                approval = approvals.get(selector, {})
                if (
                    not args.saved
                    and record["status"] == "compiler-review"
                    and approval.get("old") == previous["compiler"]
                    and approval.get("new") == member["input_generation"]["compiler"]
                    and approval.get("evidence")
                ):
                    record.update(status="approved-compiler-rebase", approval=approval)
            except (ValueError, KeyError, TypeError, OSError, AttributeError) as error:
                record.update(status="unverified", error=str(error))
        assessment[selector] = record
    print(json.dumps(assessment, sort_keys=True))
    return int(any(row["status"] == "invalid" for row in assessment.values()))


if __name__ == "__main__":
    raise SystemExit(main())
