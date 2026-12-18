#!/usr/bin/env python3
"""Emit compact function briefs for every selector in one lift lane."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import subprocess
import sys
from typing import Any


ROOT = Path(__file__).resolve().parents[4]
FUNCTION_BRIEF = ROOT / ".agents" / "skills" / "bof3-re" / "scripts" / "function-brief.py"

sys.path.insert(0, str(ROOT / "tools" / "python"))

from harness.domain.ids import FUNCTION_ID_FORMAT, FUNCTION_ID_HELP, parse_function_id


def selector(value: str) -> tuple[str, int]:
    try:
        function = parse_function_id(value)
    except ValueError as error:
        raise argparse.ArgumentTypeError(f"expected {FUNCTION_ID_HELP}") from error
    return function.target.value, function.address


def compact_mission(raw: dict[str, Any]) -> dict[str, Any]:
    payload = raw.get("json")
    result: dict[str, Any] = {"exit_code": raw.get("exit_code")}
    if isinstance(payload, dict):
        result.update(
            {
                key: payload.get(key)
                for key in (
                    "function",
                    "target",
                    "address",
                    "lifted",
                    "source",
                    "source_exists",
                    "splat_asm",
                    "splat_asm_exists",
                    "metrics",
                    "risk",
                    "required_work",
                )
            }
        )
        for key in ("callers", "callees", "sdk_callees", "unresolved_calls"):
            value = payload.get(key)
            result[f"{key}_count"] = len(value) if isinstance(value, list) else 0
    elif raw.get("stdout"):
        result["stdout"] = raw["stdout"][-1000:]
    if raw.get("stderr"):
        result["stderr"] = raw["stderr"][-1000:]
    return result


def compact_brief(raw: dict[str, Any], prepared: bool) -> dict[str, Any]:
    asm = raw.get("asm_diff")
    asm_payload = asm.get("json") if isinstance(asm, dict) else None
    asm_summary: dict[str, Any] = {}
    if isinstance(asm, dict):
        asm_summary["exit_code"] = asm.get("exit_code")
    if isinstance(asm_payload, dict):
        for key in (
            "function",
            "address",
            "exact_match",
            "byte_match",
            "original_size",
            "current_size",
            "size_delta",
            "instruction_count",
            "first_mismatch",
        ):
            if key in asm_payload:
                asm_summary[key] = asm_payload[key]
        outputs = asm_payload.get("outputs")
        if isinstance(outputs, dict):
            asm_summary["outputs"] = {
                key: value for key, value in outputs.items() if key in ("diff", "original", "current")
            }
    if isinstance(asm, dict) and asm.get("stderr"):
        asm_summary["stderr"] = asm["stderr"][-1000:]

    report: dict[str, Any] = {
        "function": raw.get("function"),
        "target": raw.get("target"),
        "address": raw.get("address"),
        "manifest": raw.get("manifest"),
        "load_address": raw.get("load_address"),
        "payload_offset": raw.get("payload_offset"),
        "source": raw.get("source"),
        "local_declarations": raw.get("local_declarations"),
        "data_table_probe": raw.get("data_table_probe"),
        "binary": {
            key: value
            for key, value in (raw.get("binary") or {}).items()
            if key in ("path", "exists", "size")
        },
        "rizin": {
            "exit_code": (raw.get("rizin") or {}).get("exit_code"),
            "json": (raw.get("rizin") or {}).get("json"),
        },
        "mission": compact_mission(raw.get("mission") or {}),
    }
    lift_status = raw.get("lift_status")
    if isinstance(lift_status, dict):
        report["lift_status"] = lift_status
    if asm_summary:
        report["asm_diff"] = asm_summary
    if prepared and raw.get("prepare"):
        report["prepare"] = raw["prepare"]
        report["prepare_output"] = raw.get("prepare_output")
    return report


def brief(root: Path, target: str, address: int, prepare: bool) -> dict[str, Any]:
    function = f"{target}@0x{address:08X}"
    arguments = [sys.executable, str(FUNCTION_BRIEF), function, "--root", str(root)]
    if prepare:
        arguments.append("--prepare")
    completed = subprocess.run(
        arguments, cwd=root, text=True, capture_output=True
    )
    if completed.returncode != 0:
        return {
            "function": function,
            "exit_code": completed.returncode,
            "error": (completed.stderr or completed.stdout).strip()[-2000:],
        }
    try:
        raw = json.loads(completed.stdout)
    except json.JSONDecodeError as error:
        return {
            "function": function,
            "exit_code": completed.returncode,
            "error": f"invalid function brief JSON: {error}",
        }
    return compact_brief(raw, prepare)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "selectors",
        nargs="+",
        type=selector,
        metavar=FUNCTION_ID_FORMAT,
        help=FUNCTION_ID_HELP,
    )
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument(
        "--prepare",
        action="store_true",
        help="also generate disposable splat/m2ctx/m2c evidence for each selector",
    )
    args = parser.parse_args()
    root = args.root.resolve()
    targets = {target for target, _ in args.selectors}
    if len(targets) != 1:
        parser.error("all lane selectors must share one target")
    target = next(iter(targets))
    records = [brief(root, target, address, args.prepare) for _, address in args.selectors]
    errors = [record for record in records if "error" in record]
    statuses: dict[str, int] = {}
    for record in records:
        status = (record.get("lift_status") or {}).get("status", "missing")
        statuses[status] = statuses.get(status, 0) + 1
    report = {
        "schema": "bof3.skill-lane-brief/v1",
        "target": target,
        "selectors": records,
        "summary": {
            "total": len(records),
            "statuses": statuses,
            "errors": len(errors),
        },
    }
    print(json.dumps(report, indent=2, sort_keys=True))
    return 0 if not errors else 1


if __name__ == "__main__":
    raise SystemExit(main())
