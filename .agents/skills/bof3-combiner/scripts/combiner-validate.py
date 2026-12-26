#!/usr/bin/env python3
"""Fast combiner validation bundle: check a family/grouped unit in one call.

Compacts the bof3-combiner step-5 / Macro-families protocol (combiner list ->
combiner check over the full selector set -> lift gate) into one
conclusion-ready bundle, so per-member verification stops eating tool calls.
Run it once per grouped unit; requery the harness only for a distinct gap.

usage:
  combiner-validate.py TARGET --selectors SEL1 SEL2 ... [--limit N]
"""

from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
HARNESS = ROOT / "bin" / "harness"


def _run(actions):
    proc = subprocess.run(
        [str(HARNESS)], input=json.dumps(actions), capture_output=True, text=True
    )
    return proc.stdout, proc.stderr, proc.returncode


def _decode(stdout, stderr, _rc=None):
    try:
        envelope = json.loads(stdout)
    except Exception:
        return False, None, (stderr or stdout)[-300:]
    if isinstance(envelope, list):
        envelope = envelope[0] if envelope else {}
    if not isinstance(envelope, dict):
        return False, None, (stderr or stdout)[-300:]
    status = envelope.get("status")
    detail = envelope.get("detail")
    # The harness moves valid stdout into `result` even on failure; a failed
    # validation (status="error", passed=False) still carries a usable result.
    result = envelope.get("result")
    if result is None:
        result = envelope.get("stdout")
    return status == "ok", result, detail


def _request(command, target, **fields):
    request = {"command": command, "target": target, "json": True, "decode_json": True}
    request.update(fields)
    return {"combiner": request}


def validate(target, selectors, limit):
    bundle = {"target": target, "selectors": selectors, "errors": []}

    ok, payload, detail = _decode(*_run([_request("list", target, limit=limit)]))
    if isinstance(payload, dict):
        bundle["families"] = {
            "invocation_families": payload.get("invocation_families"),
            "family_total": payload.get("family_total"),
            "families_truncated": payload.get("families_truncated"),
            "passed": payload.get("passed"),
        }
    else:
        bundle["errors"].append(f"combiner list: {detail}")

    ok, payload, detail = _decode(
        *_run([_request("check", target, selectors=selectors)])
    )
    if isinstance(payload, dict):
        bundle["check"] = {
            "passed": payload.get("passed"),
            "total": payload.get("total"),
            "profiles": payload.get("profiles"),
            "records": len(payload.get("records") or []),
            "findings": payload.get("findings"),
        }
    else:
        bundle["errors"].append(f"combiner check: {detail}")

    ok, payload, detail = _decode(
        *_run(
            [
                {
                    "lift gate": {
                        "target_id": target,
                        "selectors": selectors,
                        "json": True,
                        "generation": True,
                        "decode_json": True,
                    }
                }
            ]
        )
    )
    if isinstance(payload, dict):
        bundle["gate"] = {
            "passed": payload.get("passed"),
            "diff_check": payload.get("diff_check"),
            "members": payload.get("members"),
        }
    else:
        bundle["errors"].append(f"lift gate: {detail}")

    return bundle


def main():
    args = sys.argv[1:]
    selectors = []
    limit = 10
    positional = []
    index = 0
    while index < len(args):
        arg = args[index]
        if arg == "--selectors":
            index += 1
            while index < len(args) and not args[index].startswith("--"):
                selectors.append(args[index])
                index += 1
            index -= 1
        elif arg == "--limit":
            index += 1
            try:
                limit = int(args[index]) if index < len(args) else 10
            except ValueError:
                limit = 10
        else:
            positional.append(arg)
        index += 1
    if not positional:
        print(
            "usage: combiner-validate.py TARGET --selectors SEL1 SEL2 ... [--limit N]",
            file=sys.stderr,
        )
        return 2
    if not selectors:
        print("error: --selectors requires at least one selector", file=sys.stderr)
        return 2
    print(json.dumps(validate(positional[0], selectors, limit), indent=1))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
