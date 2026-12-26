#!/usr/bin/env python3
"""Fast macro-coverage lookup: is a suggested opportunity already covered?

Compacts the "check the candidate against $bof3-harness macros before proposing
an extraction" protocol (bof3-combiner discovery.md, bof3-macros selection.md)
into one call. Only the FIRST discovery of a new macro opportunity runs through
parent adjudication; a selector already represented by a recorded candidate lead
or an existing definition is ``fast-path-covered`` and skips adjudication.

usage:
  macro-coverage.py [--state PATH] SELECTOR[@ADDR] [more selectors...]

``--state`` points at a lift-campaign state file so recorded candidate leads are
consulted; without it only definitions and the indexed opportunity are checked.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from macro_common import (  # noqa: E402
    candidate_covers,
    decode_request,
    macros_request,
    normalize_selector,
    rank_families,
    recorded_candidates,
    split_selector,
)


def coverage_for(selector, state_path):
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
        result["evidence"]["error"] = "selector must be target@addr"
        return result

    leads = recorded_candidates(state_path)
    lead = candidate_covers(leads, selector)
    if lead:
        result["covered"] = True
        result["by"] = "recorded-candidate"
        result["evidence"]["recorded_candidate"] = {
            "lane": lead.get("lane"),
            "members_count": len(lead.get("members") or []),
            "shape": lead.get("shape"),
        }

    ok, payload, detail = decode_request(
        macros_request("check", target, selectors=[selector])
    )
    if ok and isinstance(payload, dict):
        definitions = payload.get("definitions") or []
        total = payload.get("total")
        result["evidence"]["check"] = {
            "definitions": len(definitions),
            "records": len(payload.get("records") or []),
            "total": total,
            "passed": payload.get("passed"),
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
    elif detail:
        result["evidence"]["check_error"] = detail

    ok, payload, _detail = decode_request(
        macros_request("list", target, kind="byte-repeats", member=selector, limit=5)
    )
    if ok and isinstance(payload, dict):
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
            for family in rank_families(payload.get("records"))
        ]

    if result["covered"]:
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
    results = [coverage_for(selector, state_path) for selector in selectors]
    print(json.dumps(results[0] if len(results) == 1 else results, indent=1))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
