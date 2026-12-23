"""List current macros facts or check their mechanical consistency."""

from __future__ import annotations

import argparse
import json
from time import perf_counter_ns
from typing import Any

from harness.common import profiling

from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_json, emit_text
from .inspection import KINDS, check_report, list_report
from .queries import macros_payload, macro_uses_payload


def add_query_commands(sub: argparse._SubParsersAction) -> None:
    macros = sub.add_parser("macros", help="list indexed existing macros and templates")
    macros.add_argument("pattern", nargs="?")
    macros.add_argument("--target")
    macros.add_argument("--classification")
    macros.set_defaults(query_handler=_query_definitions)
    uses = sub.add_parser("macro-uses", help="list indexed macro expansion sites")
    uses.add_argument("pattern", nargs="?")
    uses.add_argument("--target")
    uses.set_defaults(query_handler=_query_uses)


def _query_definitions(args: argparse.Namespace, connection) -> list[dict[str, Any]]:
    return macros_payload(
        connection,
        target=args.target,
        pattern=args.pattern,
        classification=args.classification,
        limit=args.limit,
    )


def _query_uses(args: argparse.Namespace, connection) -> list[dict[str, Any]]:
    return macro_uses_payload(
        connection, target=args.target, pattern=args.pattern, limit=args.limit
    )


def run(args: argparse.Namespace) -> int:
    started = perf_counter_ns()
    result = (
        check_report(
            args.root,
            args.target,
            tuple(args.selectors),
            defer_refresh=args.defer_refresh,
        )
        if args.action == "check"
        else list_report(
            args.root,
            args.target,
            kind=args.kind,
            limit=args.limit,
            member=args.member,
            defer_refresh=args.defer_refresh,
        )
    )
    if work := profiling.active:
        work.elapsed("macro_inspection_ns", started)
    if args.json:
        emit_json(result, indent=2)
    else:
        emit_text(
            f"macros {result['action']}: {json.dumps(result['scope'], sort_keys=True)}"
        )
        for row in result["records"]:
            emit_json(row)
        for declaration in result.get("definitions", ()):
            emit_json(declaration)
        if "consumers" in result:
            emit_text("consumers=" + json.dumps(result["consumers"]))
        for finding in result["findings"]:
            emit_json(finding)
        emit_text(
            f"records={result['total']} truncated={result['truncated']} "
            f"incomplete={result['incomplete']} passed={result['passed']}"
        )
    return 0 if result["passed"] else 1


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness macros")
    actions = parser.add_subparsers(dest="action", required=True)
    for name in ("list", "check"):
        action = actions.add_parser(name)
        add_root_argument(action)
        action.add_argument("target", metavar="TARGET")
        action.add_argument("--json", action="store_true")
        action.add_argument(
            "--defer-refresh",
            action="store_true",
            help="report stale analysis for parent recovery during concurrent edits",
        )
        if name == "list":
            action.add_argument("--kind", choices=KINDS, default="definitions")
            action.add_argument("--limit", type=int)
            action.add_argument(
                "--member", help="restrict byte repeats to a target-qualified function"
            )
        else:
            action.add_argument("selectors", metavar="SELECTOR", nargs="*")
        action.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
