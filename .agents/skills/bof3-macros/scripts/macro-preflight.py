#!/usr/bin/env python3
"""Fast macro-discovery bundle: reach a macro verdict in one tool call.

Compacts the selection.md sequence (definitions list -> byte-repeats ranking ->
selector check -> recorded-candidate coverage) into a single conclusion-ready
bundle. Run it once per macro stage, save it as the stage evidence, and requery
the harness only for a distinct gap the bundle does not answer.

usage:
  macro-preflight.py TARGET [--selector SELECTOR] [--state PATH] [--limit N]
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools/python"))
from harness.macros.handoff import (
    candidate_covers,
    decode_envelopes,
    run_harness,
    macros_request,
    rank_families,
    recorded_candidates,
)


def preflight(target, selector, state_path, limit):
    bundle = {"target": target, "selector": selector, "limit": limit, "errors": []}

    leads = recorded_candidates(state_path)
    recorded = candidate_covers(leads, selector) if selector else None
    actions = [macros_request("list", target, kind="definitions", limit=limit)]
    if not recorded:
        actions.append(
            macros_request(
                "list",
                target,
                kind="byte-repeats",
                limit=limit,
                **({"member": selector} if selector else {}),
            )
        )
    if selector:
        actions.append(macros_request("check", target, selectors=[selector]))
    stdout, stderr, _ = run_harness(actions)
    results = iter(decode_envelopes(stdout, stderr, len(actions)))
    ok, payload, detail = next(results)
    if ok and isinstance(payload, dict):
        bundle["definitions_total"] = payload.get("total")
        bundle["definitions"] = [
            {
                "id": record.get("id"),
                "name": record.get("name"),
                "owner_target": record.get("owner_target"),
                "source_path": record.get("source_path"),
            }
            for record in (payload.get("records") or [])
        ]
    else:
        bundle["errors"].append(f"definitions: {detail}")

    if not recorded:
        ok, payload, detail = next(results)
        if ok and isinstance(payload, dict):
            bundle["byte_repeats_total"] = payload.get("total")
            bundle["families"] = rank_families(payload.get("records"))[:limit]
        else:
            bundle["errors"].append(f"byte-repeats: {detail}")
    else:
        bundle["recorded_lane"] = recorded["lane"]
    bundle["recorded_candidates"] = [
        {
            "lane": lead.get("lane"),
            "members_count": len(lead.get("members") or []),
            "shape": lead.get("shape"),
        }
        for lead in leads
    ]

    if selector:
        ok, payload, detail = next(results)
        if ok and isinstance(payload, dict):
            definitions = payload.get("definitions") or []
            bundle["selector_check"] = {
                "definitions": len(definitions),
                "consumers": payload.get("consumers"),
                "total": payload.get("total"),
                "passed": payload.get("passed"),
                "definition_ids": [
                    item.get("id") for item in definitions if isinstance(item, dict)
                ],
            }
            if definitions and payload.get("total"):
                bundle["selector_coverage"] = "definition"
            elif recorded:
                bundle["selector_coverage"] = "recorded-candidate"
            else:
                bundle["selector_coverage"] = "first-discovery"
        else:
            bundle["errors"].append(f"check: {detail}")

    return bundle


def main():
    args = sys.argv[1:]
    selector = None
    state_path = None
    limit = 40
    positional = []
    index = 0
    while index < len(args):
        arg = args[index]
        if arg == "--selector":
            index += 1
            selector = args[index] if index < len(args) else None
        elif arg == "--state":
            index += 1
            state_path = args[index] if index < len(args) else None
        elif arg == "--limit":
            index += 1
            try:
                limit = int(args[index]) if index < len(args) else 40
            except ValueError:
                limit = 40
        else:
            positional.append(arg)
        index += 1
    if not positional:
        print(
            "usage: macro-preflight.py TARGET [--selector SELECTOR] [--state PATH] [--limit N]",
            file=sys.stderr,
        )
        return 2
    bundle = preflight(positional[0], selector, state_path, limit)
    print(json.dumps(bundle, indent=1))
    return int(bool(bundle["errors"]))


if __name__ == "__main__":
    raise SystemExit(main())
