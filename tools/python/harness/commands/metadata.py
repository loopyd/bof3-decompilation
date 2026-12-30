"""List authored function metadata or check it against a fresh native comparison."""

from __future__ import annotations

import argparse

from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_json


def run(args: argparse.Namespace) -> int:
    from harness.decomp.metadata import report

    result = report(
        args.root,
        args.target,
        check=args.action == "check",
        selectors=tuple(getattr(args, "selectors", ())),
        limit=getattr(args, "limit", None),
    )
    emit_json(result)
    return 0 if result["passed"] else 1


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness source metadata")
    actions = parser.add_subparsers(dest="action", required=True)
    for name in ("list", "check"):
        action = actions.add_parser(name)
        add_root_argument(action)
        action.add_argument("target", metavar="TARGET")
        if name == "list":
            action.add_argument("--limit", type=int)
        else:
            action.add_argument("selectors", metavar="SELECTOR", nargs="*")
        action.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
