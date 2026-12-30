"""List current types facts or check their mechanical consistency."""

from __future__ import annotations

import argparse

from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_json
from .inspection import KINDS, check_report, list_report
from typing import Any
from harness.common.output import add_detail_argument, resolve_detail
from .queries import types_payload, type_usages_payload


def add_query_commands(sub: argparse._SubParsersAction) -> None:
    types = sub.add_parser("types", help="list target-owned type declarations")
    types.add_argument("pattern", nargs="?")
    types.add_argument("--target")
    types.add_argument("--untyped", action="store_true")
    add_detail_argument(types)
    types.set_defaults(query_handler=_query_declarations)
    uses = sub.add_parser("type-uses", help="list indexed type use sites")
    uses.add_argument("pattern", nargs="?")
    uses.add_argument("--target")
    add_detail_argument(uses)
    uses.set_defaults(query_handler=_query_uses)


def _query_declarations(args: argparse.Namespace, connection) -> list[dict[str, Any]]:
    return types_payload(
        connection,
        target=args.target,
        pattern=args.pattern,
        untyped=args.untyped,
        limit=args.limit,
        detail=resolve_detail(requested=args.detail),
    )


def _query_uses(args: argparse.Namespace, connection) -> list[dict[str, Any]]:
    return type_usages_payload(
        connection, target=args.target, pattern=args.pattern, limit=args.limit
    )


def run(args: argparse.Namespace) -> int:
    result = (
        check_report(args.root, args.target, tuple(args.selectors))
        if args.action == "check"
        else list_report(args.root, args.target, kind=args.kind, limit=args.limit)
    )
    emit_json(result, indent=2)
    return 0 if result["passed"] else 1


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness types")
    actions = parser.add_subparsers(dest="action", required=True)
    for name in ("list", "check"):
        action = actions.add_parser(name)
        add_root_argument(action)
        action.add_argument("target", metavar="TARGET")
        if name == "list":
            action.add_argument("--kind", choices=KINDS, default="declarations")
            action.add_argument("--limit", type=int)
        else:
            action.add_argument("selectors", metavar="SELECTOR", nargs="*")
        action.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
