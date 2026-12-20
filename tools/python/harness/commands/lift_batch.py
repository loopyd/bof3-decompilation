"""Select a batch of lift lanes across targets with the measured screens.

``lift next`` answers one target. Campaign runs need ten disjoint targets per
wave, and two failure classes are cheap to reject before a lane starts: an
in-payload code-pointer run at the candidate address (a data head, not a
function) and an address that the SDK map already owns.

Lanes come out as ``{key, target, refs}``, ready for
``.pi/workflows/bof3-lift-lanes.js``.
"""

from __future__ import annotations

import argparse

from harness.analysis.candidates import select_lanes
from harness.common.cli import run_main
from harness.common.config import ActionInput
from harness.common.paths import repository_root
from harness.common.logging import emit_json, emit_text


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness lift batch", description=__doc__)
    parser.add_argument(
        "--limit", type=int, default=10, help="lanes to return (default: 10)"
    )
    parser.add_argument(
        "--pool",
        type=int,
        default=400,
        help="unlifted rows to consider before giving up (default: 400)",
    )
    parser.add_argument(
        "--exclude",
        action="append",
        default=[],
        help="selector to skip; repeat for several",
    )
    parser.add_argument("--json", action="store_true")
    parser.set_defaults(handler=run)
    return parser


def run(action_input: ActionInput) -> int:
    lanes, skipped = select_lanes(
        repository_root(),
        limit=action_input.limit,
        pool=action_input.pool,
        exclude=set(action_input.exclude),
    )
    if action_input.json:
        emit_json({"lanes": lanes, "skipped": skipped}, indent=2)
    else:
        for lane in lanes:
            emit_text(f"{lane['target']}  {lane['refs'][0]}")
        for row in skipped:
            emit_text(f"skipped {row['selector']}: {row['reason']}")
        emit_text(f"{len(lanes)} lane(s)")
    return 0 if lanes else 1


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
