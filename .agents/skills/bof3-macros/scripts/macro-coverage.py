#!/usr/bin/env python3
"""Fast macro-coverage lookup: is a suggested opportunity already covered?

Compacts the "check the candidate against the bof3_harness macros action before proposing
an extraction" protocol (bof3-combiner discovery.md, bof3-macros selection.md)
into one call. Only the FIRST discovery of a new macro opportunity runs through
parent adjudication; a selector already represented by a recorded candidate lead
or an existing definition is ``fast-path-covered`` and skips adjudication.

Recorded membership answers discovery only. Unrecorded selectors require
live checks and member-specific byte repeats.

usage:
  macro-coverage.py [--state PATH] SELECTOR[@ADDR] [more selectors...]

``--state`` points at a lift-campaign state file so recorded candidate leads
handed off from macro lanes are consulted; without it only the ledger, the
definitions and the indexed opportunity are checked.
"""

from __future__ import annotations

import json
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools/python"))
from harness.macros.handoff import (
    candidate_covers,
    decode_envelopes,
    macros_request,
    normalize_selector,
    rank_families,
    recorded_candidates,
    run_harness,
    split_selector,
)

WORKERS = 6


def coverage_for(selector, leads):
    target, _address = split_selector(selector)
    result = {
        "selector": selector,
        "target": target,
        "covered": False,
        "by": None,
        "recommendation": "first-discovery",
        "evidence": {},
    }
    if not target:
        result["recommendation"] = "blocked"
        result["evidence"]["error"] = "selector must be target@addr"
        return result

    lead = candidate_covers(leads, selector)
    if lead:
        result["covered"] = True
        result["by"] = "recorded-candidate"
        result["evidence"]["recorded_candidate"] = {
            "lane": lead.get("lane"),
            "members_count": len(lead.get("members") or []),
            "shape": lead.get("shape"),
        }
        result["recommendation"] = "fast-path-covered"
        return result

    stdout, stderr, _code = run_harness(
        [
            macros_request("check", target, selectors=[selector]),
            macros_request(
                "list", target, kind="byte-repeats", member=selector, limit=5
            ),
        ]
    )
    (check_ok, check_payload, check_detail), (list_ok, list_payload, list_detail) = (
        decode_envelopes(stdout, stderr, 2)
    )
    if check_ok and isinstance(check_payload, dict):
        definitions = check_payload.get("definitions") or []
        total = check_payload.get("total")
        result["evidence"]["check"] = {
            "definitions": len(definitions),
            "records": len(check_payload.get("records") or []),
            "total": total,
            "passed": check_payload.get("passed"),
        }
        # A definition only covers the body when the check reports a matched
        # record; candidate definitions alone are comparison material, not an owner.
        if not result["covered"] and definitions and total:
            result["covered"] = True
            result["by"] = "definition"
            owner = definitions[0]
            result["evidence"]["definition"] = {
                "id": owner.get("id"),
                "name": owner.get("name"),
                "owner_target": owner.get("owner_target"),
            }
    elif check_detail:
        result["evidence"]["check_error"] = check_detail

    if list_ok and isinstance(list_payload, dict):
        result["evidence"]["indexed_families"] = [
            {
                "id": family["id"],
                "kind": family["kind"],
                "instruction_count": family["instruction_count"],
                "members_count": family["members_count"],
                "contains_selector": any(
                    normalize_selector(member) == normalize_selector(selector)
                    for member in family["members"]
                ),
            }
            for family in rank_families(list_payload.get("records"))
        ]

    else:
        result["evidence"]["list_error"] = list_detail or "invalid listing"
    if not all(
        ok and isinstance(payload, dict) and payload.get("passed") is True
        for ok, payload in ((check_ok, check_payload), (list_ok, list_payload))
    ):
        result["recommendation"] = "blocked"
    elif result["covered"]:
        result["recommendation"] = "fast-path-covered"
    return result


def main():
    args = sys.argv[1:]
    state_path = None
    selectors = []
    index = 0
    while index < len(args):
        if args[index] == "--state":
            index += 1
            state_path = args[index] if index < len(args) else None
        else:
            selectors.append(args[index])
        index += 1
    if not selectors:
        print(
            "usage: macro-coverage.py [--state PATH] SELECTOR[@ADDR] [more selectors...]",
            file=sys.stderr,
        )
        return 2
    try:
        leads = recorded_candidates(state_path)
    except (OSError, ValueError) as error:
        print(error, file=sys.stderr)
        return 2
    with ThreadPoolExecutor(max_workers=min(WORKERS, len(selectors))) as pool:
        results = list(
            pool.map(lambda selector: coverage_for(selector, leads), selectors)
        )
    print(json.dumps(results[0] if len(results) == 1 else results, indent=1))
    return int(any(row["recommendation"] == "blocked" for row in results))


if __name__ == "__main__":
    raise SystemExit(main())
