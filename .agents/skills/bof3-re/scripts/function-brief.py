"""Print a target-qualified BOF3 lift brief."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools/python"))
from harness.common.cli import add_root_argument
from harness.decomp.brief import briefs
from harness.domain.ids import FUNCTION_ID_FORMAT, FUNCTION_ID_HELP, parse_function_id


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    add_root_argument(parser)
    parser.add_argument(
        "function",
        type=parse_function_id,
        metavar=FUNCTION_ID_FORMAT,
        help=FUNCTION_ID_HELP,
    )
    parser.add_argument(
        "--prepare",
        action="store_true",
        help="regenerate disposable splat/m2ctx/m2c evidence under out/skill-evidence",
    )
    args = parser.parse_args()
    root = args.root.resolve()
    target = args.function.target.value
    if not (root / "config/targets" / target / "target.toml").is_file():
        parser.error(f"unknown target: {target}")
    (report,) = briefs(root, target, [args.function.address], args.prepare)
    print(json.dumps(report, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
