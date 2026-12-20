"""``bin/harness context``: isolated bounded context emission.

The stable contract renders context in a site-isolated interpreter (``-S``),
while the bounded legacy-compatible mode needs the ambient interpreter.  The
choice is a trust boundary, so this owner re-execs the rendering process with
the matching isolation instead of forwarding to the shared dispatcher.
"""

from __future__ import annotations

import os
import sys
from pathlib import Path

from harness.common.process import exec_tool

_ISOLATED = "-S"


def main(argv: list[str] | None = None) -> int:
    from harness.context.cli import build_parser, main as render

    args = list(argv or [])
    parsed = build_parser().parse_args(args)
    naming_lane = parsed.role in {"cleanup", "bof3-cleaner"} and parsed.scope[:1] == [
        "naming-lane"
    ]
    isolated = parsed.mode == "stable" and not naming_lane
    if isolated and sys.flags.no_site:
        return render(args)
    command = [_ISOLATED] if isolated else []
    command += ["-m", "harness.context.cli", *args]
    environment = {
        **os.environ,
        "PYTHONPATH": str(Path(__file__).resolve().parents[2]),
        "PYTHONSAFEPATH": "1",
    }
    return exec_tool(sys.executable, command, env=environment)
