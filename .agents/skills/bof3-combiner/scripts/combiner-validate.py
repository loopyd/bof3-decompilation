#!/usr/bin/env python3
"""Inspect a checkpoint family or validate a complete target-local selector set."""

from __future__ import annotations

import argparse
import json
import re
import shlex
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "bof3-macros" / "scripts"))
from macro_common import normalize_selector, run_harness, state_candidates


def request(command, target, **fields):
    return {
        "combiner": {
            "command": command,
            "target": target,
            "json": True,
            "decode_json": True,
            **fields,
        }
    }


def execute(actions):
    stdout, stderr, code = run_harness(actions)
    try:
        rows = json.loads(stdout)
    except ValueError as error:
        raise ValueError(
            (stderr or stdout or "empty harness response")[-600:]
        ) from error
    if not isinstance(rows, list) or len(rows) != len(actions):
        raise ValueError("incomplete harness response")
    if code and all(row.get("status") == "ok" for row in rows):
        raise ValueError(stderr or f"harness exited {code}")
    return rows


def unpack(bundle, label, row):
    payload = row.get("result")
    if (
        row.get("status") != "ok"
        or row.get("exit_code") != 0
        or not isinstance(payload, dict)
        or payload.get("passed") is not True
        or payload.get("incomplete")
    ):
        message = row.get("detail") or row.get("stderr") or row.get("stdout")
        if not message and isinstance(payload, dict):
            message = str(payload.get("findings") or "failed; see member evidence")
        bundle["errors"].append(f"{label}: {(message or 'invalid response')[-600:]}")
    return payload if isinstance(payload, dict) else {}


def membership(bundle, row):
    payload = unpack(bundle, "combiner list", row)
    bundle["families"] = {
        key: payload.get(key)
        for key in (
            "invocation_families",
            "family_total",
            "families_truncated",
            "passed",
            "findings",
            "truncated",
        )
    }
    records = payload.get("records") or []
    selected = {normalize_selector(s) for s in bundle["selectors"]}
    sources = {
        r["source"]
        for r in records
        if normalize_selector(r.get("selector")) in selected
    }
    bundle["source_members"] = [
        {
            key: r.get(key)
            for key in ("selector", "source", "claim", "reviewed_size", "profile")
        }
        for r in records
        if r["source"] in sources
    ]
    if payload.get("truncated") or payload.get("families_truncated"):
        bundle["errors"].append("truncated membership; request the complete listing")
        return
    missing = selected - {normalize_selector(r.get("selector")) for r in records}
    if missing:
        bundle["errors"].append(
            "missing authored members: " + ", ".join(sorted(missing))
        )


def validation_command(unit):
    if unit["errors"]:
        return None
    target = unit["target"]
    selectors = {}
    for member in unit["source_members"]:
        selector = member["selector"]
        if not isinstance(selector, str) or not re.fullmatch(
            rf"{re.escape(target)}@(?:0x)?[0-9a-fA-F]{{8}}", selector
        ):
            unit["errors"].append(f"invalid source member for {target}: {selector}")
            return None
        selectors[normalize_selector(selector)] = selector
    path = Path(__file__).resolve()
    script = path.relative_to(path.parents[4])
    return shlex.join(
        ["python3", str(script), target, "--selectors", *selectors.values()]
    )


def inspect_family(state, lane):
    matches = [lead for lead in state_candidates(state) if lead["lane"] == lane]
    if len(matches) != 1:
        raise ValueError("expected one macro candidate decision for the requested lane")
    lead = matches[0]
    groups = defaultdict(list)
    for selector in lead["members"]:
        if not isinstance(selector, str) or not re.fullmatch(
            r"[^@\s]+@(?:0x)?[0-9a-fA-F]{8}", selector
        ):
            raise ValueError(f"invalid candidate member: {selector}")
        groups[selector.split("@")[0]].append(selector)
    if set(groups) != set(lead["targets"] or ()) or not lead["shape"]:
        raise ValueError("incomplete candidate shape or target coverage")
    rows = execute([request("list", target) for target in groups])
    units = []
    for (target, selectors), row in zip(groups.items(), rows, strict=True):
        unit = {"target": target, "selectors": selectors, "errors": []}
        membership(unit, row)
        unit["validation_command"] = validation_command(unit)
        units.append(unit)
    return {
        "lane": lane,
        "shape": lead["shape"],
        "units": units,
        "blocked": any(unit["errors"] for unit in units),
    }


def validate(target, selectors, limit):
    bundle = {"target": target, "selectors": selectors, "errors": []}
    listing, check, gate = execute(
        [
            request("list", target, **({"limit": limit} if limit is not None else {})),
            request("check", target, selectors=selectors),
            {
                "lift gate": {
                    "target_id": target,
                    "selectors": selectors,
                    "json": True,
                    "generation": True,
                    "decode_json": True,
                }
            },
        ]
    )
    membership(bundle, listing)
    payload = unpack(bundle, "combiner check", check)
    bundle["check"] = {
        key: payload.get(key)
        for key in ("passed", "total", "profiles", "findings", "consumers")
    }
    bundle["check"]["records"] = len(payload.get("records") or [])
    bundle["gate"] = unpack(bundle, "lift gate", gate)
    required = {normalize_selector(r["selector"]) for r in bundle["source_members"]}
    requested = {normalize_selector(s) for s in selectors}
    measured = {
        normalize_selector(r.get("selector")) for r in bundle["gate"].get("members", [])
    }
    if required - requested:
        bundle["errors"].append(
            "missing sibling selectors: " + ", ".join(sorted(required - requested))
        )
    if requested - measured:
        bundle["errors"].append(
            "missing gate members: " + ", ".join(sorted(requested - measured))
        )
    bundle["passed"] = not bundle["errors"]
    return bundle


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", nargs="?")
    parser.add_argument("--selectors", nargs="+")
    parser.add_argument("--limit", type=int)
    parser.add_argument("--state", type=Path)
    parser.add_argument("--lane")
    args = parser.parse_args()
    try:
        if args.state and args.lane and not (args.target or args.selectors):
            bundle = inspect_family(args.state, args.lane)
            failed = bundle["blocked"]
        elif args.target and args.selectors and not (args.state or args.lane):
            bundle = validate(args.target, args.selectors, args.limit)
            failed = not bundle["passed"]
        else:
            parser.error("use --state PATH --lane KEY or TARGET --selectors SEL ...")
    except (ValueError, OSError) as error:
        parser.error(str(error))
    print(json.dumps(bundle, indent=1))
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
