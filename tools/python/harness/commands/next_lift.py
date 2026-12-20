"""Return the first liftable candidate for a target in one call.

Consolidates the per-lane sequence measured in the fan-out runs: run
``rev-query quick-wins``, then screen every row's original bytes for
``div``/``break`` trap opcodes, then take the first survivor. Lanes repeated
that loop for up to 8 rows on every mission.
"""

from __future__ import annotations

import argparse

from harness.analysis.candidates import candidate_address, surviving_rows
from harness.common.cli import run_main
from harness.common.config import ActionInput
from harness.common.paths import repository_root
from harness.common.logging import emit_json, emit_text


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness lift next", description=__doc__)
    parser.add_argument("target", help="target id, e.g. emi/battle/battle/15")
    parser.add_argument(
        "--limit",
        type=int,
        default=12,
        help="initial rows to screen; the pool doubles while nothing survives",
    )
    parser.add_argument("--json", action="store_true")
    parser.set_defaults(handler=run)
    return parser


def run(action_input: ActionInput) -> int:
    survivors, _screened = surviving_rows(
        repository_root(), action_input.target, action_input.limit
    )
    if not survivors:
        if action_input.json:
            emit_json({"target": action_input.target, "candidate": None}, indent=2)
        else:
            emit_text(
                f"{action_input.target}: no candidate survived "
                "the claimed + div/break screen"
            )
        return 1
    best = survivors[0]
    address = candidate_address(best)
    if action_input.json:
        emit_json(best, indent=2)
        return 0
    emit_text(
        f"{best['target']}@{address:#010x}"
        f"  insns={best['instruction_count']} size={best['size']}"
        f"  trap_screened={best.get('trap_screened')}"
        f"  unresolved_calls={best['unresolved_calls']}"
    )
    emit_text(
        f"bin/harness lift gate {best['target']}@{address:#010x} {best['target']}"
    )
    return 0


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
