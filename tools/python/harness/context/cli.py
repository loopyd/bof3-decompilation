"""Emit bounded, role-specific BOF3 context in one read-only command."""

from __future__ import annotations

import argparse
from pathlib import Path

from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_json

from ..context.base import PROFILES, render_context
from ..domain.ids import FUNCTION_ID_HELP, parse_function_id


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness context", description=__doc__)
    parser.add_argument(
        "role", nargs="?", default="agents", choices=sorted(PROFILES.names())
    )
    parser.add_argument(
        "scope",
        nargs="*",
        metavar="SCOPE",
        help=f"cleanup request tokens or {FUNCTION_ID_HELP}",
    )
    parser.add_argument(
        "--section",
        help="one role reference path to refill instead of repeating startup",
    )
    parser.add_argument(
        "--lead",
        action="append",
        default=[],
        metavar="SELECTOR",
        help="explicit canonical source lead for cleanup naming-lane; never reads its payload",
    )
    parser.add_argument(
        "->",
        "--rename-to",
        dest="rename_to",
        nargs=1,
        metavar="NEW",
        help="shell-safe transport for cleanup symbol/type OLD -> NEW",
    )
    parser.add_argument(
        "--mode",
        choices=("stable", "compatibility"),
        default="stable",
        help="bounded tracked prefill (default) or legacy-compatible full context",
    )
    add_root_argument(parser, default=_repository_root())
    parser.set_defaults(
        handler=_run,
        argument_validator=_validate_arguments,
        error_prefix="",
    )
    return parser


def _validate_arguments(
    parser: argparse.ArgumentParser, args: argparse.Namespace
) -> None:
    args.function = None
    args.cleanup = None
    if args.section is not None and (
        args.scope or args.mode != "stable" or args.rename_to or args.lead
    ):
        parser.error("section refill requires a stable role without task arguments")
    if args.rename_to is not None:
        args.scope.extend(("->", args.rename_to[0]))
    if args.lead:
        if args.role != "cleanup" or not args.scope or args.scope[0] != "naming-lane":
            parser.error("--lead requires cleanup naming-lane")
        for lead in args.lead:
            args.scope.extend(("--lead", lead))
    args.target_compatibility = None
    if args.mode == "compatibility" and args.role == "agents":
        if len(args.scope) > 1:
            parser.error(f"unrecognized arguments: {' '.join(args.scope[1:])}")
        if args.scope:
            try:
                args.function = _selector(args.scope[0])
            except argparse.ArgumentTypeError as error:
                parser.error(str(error))
        return
    if _documented_placeholder(args.role, args.scope):
        args.documented_placeholder = True
        return
    if args.role in {"cleanup", "bof3-cleaner"}:
        if args.mode != "stable":
            parser.error("cleanup requires canonical stable context")
        if args.role == "cleanup" or args.scope:
            from ..context.bof3_cleanup import parse_cleanup_request

            try:
                args.cleanup = parse_cleanup_request(
                    args.scope,
                    root=args.root,
                )
            except ValueError as error:
                parser.error(str(error))
        return
    if args.rename_to is not None:
        parser.error("-> transport requires cleanup symbol or type mode")
    if args.mode == "compatibility" and args.role not in {
        "reverse",
        "review",
        "cleanup",
        "bof3-lifter",
        "bof3-reviewer",
        "bof3-cleaner",
        "bof3-macro",
        "bof3-namer",
        "psx-emulator",
    }:
        if len(args.scope) > 1:
            parser.error(f"unrecognized arguments: {' '.join(args.scope[1:])}")
        if args.scope:
            try:
                _selector(args.scope[0])
            except argparse.ArgumentTypeError as error:
                parser.error(str(error))
        return
    if args.role in {"reverse", "review"}:
        if len(args.scope) != 1:
            parser.error(f"{args.role} requires a function selector")
        try:
            args.function = _selector(args.scope[0])
        except argparse.ArgumentTypeError as error:
            parser.error(str(error))
    elif args.role in {"bof3-lifter", "bof3-reviewer"}:
        if len(args.scope) > 1:
            parser.error(f"unrecognized arguments: {' '.join(args.scope[1:])}")
        if args.scope:
            try:
                args.function = _selector(args.scope[0])
            except argparse.ArgumentTypeError as error:
                parser.error(str(error))
    elif args.scope and args.mode == "stable":
        parser.error(f"{args.role} does not accept a function selector")


def _selector(value: str):
    try:
        return parse_function_id(value)
    except ValueError as error:
        raise argparse.ArgumentTypeError(f"expected {FUNCTION_ID_HELP}") from error


def _run(args: argparse.Namespace) -> int:
    if getattr(args, "documented_placeholder", False):
        emit_json({"context": _documented_placeholder_usage(args.role)})
        return 0
    emit_json(
        {
            "context": render_context(
                args.root.resolve(),
                args.role,
                args.function,
                target=args.target_compatibility,
                mode=args.mode,
                cleanup=args.cleanup,
                section=args.section,
            )
        }
    )
    return 0


def _repository_root() -> Path:
    return Path(__file__).resolve().parents[4]


# Documented literal placeholder invocations quoted verbatim in the .pi agent
# files. They are documentation self-checks, not real requests: the CLI
# answers them with scoped usage instead of running a canonical parse.
_DOCUMENTED_PLACEHOLDER_SCOPES = {
    "cleanup": "CANONICAL_REQUEST...",
    "reverse": "SELECTOR",
    "review": "SELECTOR",
}


def _documented_placeholder(role: str, scope: list[str]) -> bool:
    return len(scope) == 1 and scope[0] == _DOCUMENTED_PLACEHOLDER_SCOPES.get(role, "")


def _documented_placeholder_usage(role: str) -> str:
    forms = {
        "cleanup": (
            "symbol TARGET OLD -> NEW",
            "type TARGET OLD -> NEW",
            "repair TARGET [ROW...]",
            "retained-lift TARGET SELECTOR exact|improved-partial [ROW...]",
            "relocate-batch TARGET CLASS SELECTOR...",
            "audit-target TARGET",
            "naming-lane TARGET SELECTOR...",
            "macro-opportunity TARGET ID",
            "type-opportunity TARGET ID",
            "naming-opportunity TARGET ID",
            "combiner-opportunity TARGET ID",
        ),
        "reverse": (
            '`bof3_harness({"action":"context","args":{"role":"reverse","scope":["TARGET@0xADDRESS"]}})`',
        ),
        "review": (
            '`bof3_harness({"action":"context","args":{"role":"review","scope":["TARGET@0xADDRESS"]}})`',
        ),
    }[role]
    lines = [
        "===== context prefill contract =====",
        "This `bof3_harness` context placeholder is a documentation",
        "self-check, not a request: nothing was parsed and no target context is",
        "emitted. The owning agent substitutes one real canonical invocation:",
    ]
    lines.extend(f"- {form}" for form in forms)
    lines.append(
        "The owning agent definition and the selected skill body own the execution"
        " rules; run the real invocation once, then follow its bounded, tracked prefill."
    )
    return "\n".join(lines) + "\n"


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
