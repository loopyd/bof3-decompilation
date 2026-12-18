#!/usr/bin/env python3
"""Summarize target naming debt and selected naming checks in one call."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import subprocess
import sys
from typing import Any


ROOT = Path(__file__).resolve().parents[4]

sys.path.insert(0, str(ROOT / "tools" / "python"))

from harness.domain.ids import FUNCTION_ID_FORMAT, FUNCTION_ID_HELP, parse_function_id


def selector(value: str) -> tuple[str, int]:
    try:
        function = parse_function_id(value)
    except ValueError as error:
        raise argparse.ArgumentTypeError(f"expected {FUNCTION_ID_HELP}") from error
    return function.target.value, function.address


def command(root: Path, *args: str) -> tuple[int, dict[str, Any] | None, str]:
    completed = subprocess.run(
        ("bin/harness", *args), cwd=root, text=True, capture_output=True
    )
    if completed.returncode not in (0, 1):
        return completed.returncode, None, (completed.stderr or completed.stdout).strip()[-2000:]
    try:
        payload = json.loads(completed.stdout)
    except json.JSONDecodeError as error:
        return completed.returncode, None, f"invalid JSON: {error}; {completed.stderr.strip()[-1000:]}"
    if not isinstance(payload, dict):
        return completed.returncode, None, "expected one JSON object from naming command"
    return completed.returncode, payload, ""


def compact_finding(finding: Any) -> Any:
    if not isinstance(finding, dict):
        return finding
    return {
        key: value
        for key, value in finding.items()
        if key in ("code", "severity", "message", "selector", "source", "path", "detail")
    }


def compact_record(record: dict[str, Any]) -> dict[str, Any]:
    claim = record.get("claim") if isinstance(record.get("claim"), dict) else {}
    measurement = (
        record.get("measurement") if isinstance(record.get("measurement"), dict) else {}
    )
    return {
        "selector": record.get("selector"),
        "kind": record.get("kind"),
        "source": record.get("source"),
        "line": record.get("line"),
        "status": claim.get("status") or measurement.get("status"),
        "match_percent": claim.get("match_percent")
        if "match_percent" in claim
        else measurement.get("match_percent"),
        "residual": claim.get("residual"),
        "behavior": claim.get("behavior"),
        "measurement": {
            key: measurement.get(key)
            for key in (
                "status",
                "state",
                "match_percent",
                "original_size",
                "current_size",
                "instruction_count",
            )
            if key in measurement
        },
        "findings": [compact_finding(item) for item in record.get("findings", [])],
    }


def address_value(value: Any) -> int | None:
    if not isinstance(value, str):
        return None
    try:
        return int(value, 16)
    except ValueError:
        return None


def summarize(
    root: Path,
    target: str,
    selectors: list[str],
    addresses: set[int],
    include_list: bool,
    include_check: bool,
) -> tuple[dict[str, Any], bool]:
    report: dict[str, Any] = {
        "schema": "bof3.skill-naming-lane/v1",
        "target": target,
        "selectors": selectors,
    }
    ok = True
    if include_list:
        exit_code, payload, error = command(
            root, "naming", "list", target, "--kind", "debt", "--json"
        )
        if payload is None:
            report["debt"] = {"exit_code": exit_code, "error": error}
            ok = False
        else:
            records = payload.get("records", [])
            selected = [
                record
                for record in records
                if isinstance(record, dict)
                and address_value(record.get("address")) in addresses
            ]
            report["debt"] = {
                "exit_code": exit_code,
                "passed": payload.get("passed"),
                "total": payload.get("total"),
                "truncated": payload.get("truncated"),
                "incomplete": payload.get("incomplete"),
                "scope": payload.get("scope"),
                "findings": [
                    compact_finding(item) for item in payload.get("findings", [])
                ],
                "selected": [
                    {
                        key: record.get(key)
                        for key in (
                            "address",
                            "name",
                            "debt_kind",
                            "alias_of",
                            "source",
                            "line",
                        )
                    }
                    for record in selected
                ],
                "other_records": len(records) - len(selected),
            }
    if include_check:
        exit_code, payload, error = command(
            root, "naming", "check", target, *selectors, "--json"
        )
        if payload is None:
            report["check"] = {"exit_code": exit_code, "error": error}
            ok = False
        else:
            findings = payload.get("findings", [])
            consumers = payload.get("consumers", [])
            report["check"] = {
                "exit_code": exit_code,
                "passed": payload.get("passed"),
                "total": payload.get("total"),
                "truncated": payload.get("truncated"),
                "incomplete": payload.get("incomplete"),
                "scope": payload.get("scope"),
                "consumers": consumers if isinstance(consumers, list) else [],
                "findings": [compact_finding(item) for item in findings],
                "records": [
                    compact_record(record)
                    for record in payload.get("records", [])
                    if isinstance(record, dict)
                ],
            }
    return report, ok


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
        "--no-list",
        action="store_true",
        help="skip the target debt listing",
    )
    parser.add_argument(
        "--no-check",
        action="store_true",
        help="skip the live selected naming check",
    )
    args = parser.parse_args()
    if args.no_list and args.no_check:
        parser.error("at least one of debt listing or naming check must run")
    root = args.root.resolve()
    targets = {target for target, _ in args.selectors}
    if len(targets) != 1:
        parser.error("all lane selectors must share one target")
    target = next(iter(targets))
    selectors = [f"{target}@0x{address:08X}" for _, address in args.selectors]
    addresses = {address for _, address in args.selectors}
    report, ok = summarize(
        root,
        target,
        selectors,
        addresses,
        not args.no_list,
        not args.no_check,
    )
    print(json.dumps(report, indent=2, sort_keys=True))
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
