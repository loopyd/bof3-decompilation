#!/usr/bin/env python3
"""Report target-qualified Rizin snapshot and reverse-index readiness without mutation."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import sys
from typing import Any


sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools" / "python"))

from harness.common.action_client import run_actions
from harness.domain.manifests import TargetManifest, load_target_manifests

ROOT = Path(__file__).resolve().parents[4]


def target_record(
    root: Path, target: str, manifest: TargetManifest, snapshot: dict
) -> dict[str, Any]:
    binary = root / manifest.binary
    manifest_path = root / "config" / "targets" / manifest.id.value / "target.toml"
    return {
        "target": target,
        "manifest": manifest_path.relative_to(root).as_posix(),
        "kind": manifest.kind,
        "disc_id": manifest.disc_id,
        "load_address": f"0x{manifest.load_address:08X}",
        "binary": {
            "path": binary.relative_to(root).as_posix(),
            "exists": binary.is_file(),
            **(
                {
                    "size": binary.stat().st_size,
                    "sha256": hashlib.sha256(binary.read_bytes()).hexdigest(),
                }
                if binary.is_file()
                else {}
            ),
        },
        "snapshot": snapshot,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "target", nargs="?", help="one target; omit to sweep every configured target"
    )
    parser.add_argument("--root", type=Path, default=ROOT)
    args = parser.parse_args()
    root = args.root.resolve()
    known = load_target_manifests(root)
    if args.target and args.target not in known:
        parser.error(f"unknown target: {args.target}")
    selected = [args.target] if args.target else sorted(known)
    requests = [
        {
            "analysis rz-project": {
                "command": "status",
                "target": target,
                "json": True,
                "decode_json": True,
            }
        }
        for target in selected
    ]
    requests.append(
        {"analysis query": {"command": "status", "json": True, "decode_json": True}}
    )
    *snapshots, index = run_actions(root, requests)
    records = [
        target_record(root, target, known[target], snapshot)
        for target, snapshot in zip(selected, snapshots, strict=True)
    ]
    fresh = sum(
        bool(record["snapshot"].get("json", {}).get("fresh")) for record in records
    )
    report = {
        "schema": "bof3.skill-rizin-snapshot-status/v1",
        "targets": records,
        "summary": {
            "total": len(records),
            "fresh": fresh,
            "stale_or_unavailable": len(records) - fresh,
        },
        "reverse_index": index,
        "next_action": (
            "request analysis rz-project analyze for each stale target, then analysis index via JSON stdin"
            if fresh != len(records)
            else "reverse-index queries are ready when reverse_index exit_code is 0"
        ),
    }
    print(json.dumps(report, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
