"""List current macros facts or check their mechanical consistency."""

from __future__ import annotations

import argparse
from time import perf_counter_ns
from typing import Any

from harness.common import profiling

from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_json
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
    if args.action == "bind":
        from .packet import bind_reuse

        emit_json(bind_reuse(args.target, args.selector, args.generation))
        return 0
    if args.action == "review":
        from .review import review_report

        result = review_report(args.target, args.selector, args.definition)
        emit_json(result)
        return 0 if result["passed"] else 1
    if args.action == "packet":
        from .packet import packet_report

        emit_json(
            packet_report(
                args.root,
                args.target,
                args.selector,
                compare=args.compare,
                post_lift=args.post_lift,
            )
        )
        return 0
    started = perf_counter_ns()
    result = (
        check_report(
            args.root,
            args.target,
            tuple(args.selectors),
        )
        if args.action == "check"
        else list_report(
            args.root,
            args.target,
            kind=args.kind,
            limit=args.limit,
            member=args.member,
        )
    )
    if work := profiling.active:
        work.elapsed("macro_inspection_ns", started)
    if args.action == "check" and args.compact:
        result["definition_count"] = len(result["definitions"])
        result["definitions"] = [
            row["id"]
            for row in result["definitions"]
            if row["classification"] == "body_emitting_template"
        ]
    emit_json(result, indent=2)
    return 0 if result["passed"] else 1


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness macros")
    actions = parser.add_subparsers(dest="action", required=True)
    review = actions.add_parser("review", help="review an installed function template")
    review.add_argument("target")
    review.add_argument("selector")
    review.add_argument("definition")
    review.set_defaults(handler=run)
    bind = actions.add_parser(
        "bind", help="apply only proven resident imports for a verified reuse packet"
    )
    for key in ("target", "selector", "generation"):
        bind.add_argument(key)
    bind.set_defaults(handler=run)
    packet = actions.add_parser("packet")
    add_root_argument(packet)
    packet.add_argument("target")
    packet.add_argument("selector")
    packet.add_argument(
        "--compare",
        action="store_true",
        help="compile the donor and relink at the target address; not a live target gate",
    )
    packet.add_argument("--post-lift", action="store_true")
    packet.set_defaults(handler=run)
    for name in ("list", "check"):
        action = actions.add_parser(name)
        add_root_argument(action)
        action.add_argument("target", metavar="TARGET")
        if name == "list":
            action.add_argument("--kind", choices=KINDS, default="definitions")
            action.add_argument("--limit", type=int)
            action.add_argument(
                "--member", help="restrict byte repeats to a target-qualified function"
            )
        else:
            action.add_argument("selectors", metavar="SELECTOR", nargs="*")
            action.add_argument(
                "--compact",
                action="store_true",
                help="return definition IDs instead of full bodies",
            )
        action.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
