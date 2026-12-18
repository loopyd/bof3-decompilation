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
from pathlib import Path

from harness.analysis.candidates import select_lanes
from harness.common.config import ActionInput, ActionOutput
from harness.common.logging import emit_json, emit_text

_ROOT = Path(__file__).resolve().parents[4]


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
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    action_input = ActionInput.model_validate(vars(args))

    lanes, skipped = select_lanes(
        _ROOT,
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
    code = 0 if lanes else 1
    return ActionOutput(exit_code=code, status="ok" if not code else "error").exit_code


if __name__ == "__main__":
    raise SystemExit(main())
