"""``bin/harness analysis rz-project`` command surface."""

from __future__ import annotations

import argparse

from harness.common.process import exec_tool
from harness.common.cli import (
    add_root_argument,
    resolved_root,
    run_main,
)

from harness.common.logging import emit_json, emit_text

from ..analysis.coordination import analysis_writer
from ..analysis.engine import find_engine
from ..analysis.project import analyze_project, prepare_target, rizin_argv, status

_root = resolved_root


def run_open(args: argparse.Namespace) -> int:
    project = prepare_target(_root(args), args.target)
    engine = find_engine("rizin", root=_root(args))
    command = rizin_argv(project, engine)
    return exec_tool(str(command[0]), command[1:])


def run_query(args: argparse.Namespace) -> int:
    root = _root(args)
    project = prepare_target(root, args.target)
    engine = find_engine("rizin", root=root)
    command = rizin_argv(project, engine, commands=tuple(args.execute), quiet=True)
    return exec_tool(str(command[0]), command[1:])


def run_status(args: argparse.Namespace) -> int:
    payload = status(_root(args), args.target)
    if args.json:
        emit_json(payload, indent=2)
    else:
        emit_text(f"{payload['target']}: {'fresh' if payload['fresh'] else 'stale'}")
        emit_text(f"snapshot: {payload['snapshot']}")
    return 0 if payload["fresh"] else 1


def run_analyze(args: argparse.Namespace) -> int:
    root = _root(args)
    with analysis_writer(root):
        project = analyze_project(root, args.target)
    emit_text(project.snapshot.relative_to(root))
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness analysis rz-project")
    add_root_argument(parser)
    sub = parser.add_subparsers(dest="command", required=True)
    for name, handler, help_text in (
        ("open", run_open, "open a target-isolated interactive Rizin session"),
        ("status", run_status, "report snapshot freshness"),
    ):
        command = sub.add_parser(name, help=help_text)
        command.add_argument("target")
        command.set_defaults(handler=handler)
    status_parser = sub.choices["status"]
    status_parser.add_argument("--json", action="store_true")
    analyze = sub.add_parser("analyze", help="rebuild generated snapshot using Rizin")
    analyze.add_argument("target")
    analyze.set_defaults(handler=run_analyze)
    query = sub.add_parser("query", help="run bounded commands on a target and exit")
    query.add_argument("target")
    query.add_argument(
        "-c",
        "--execute",
        action="append",
        required=True,
        help="Rizin command to execute; repeat for multiple commands",
    )
    query.set_defaults(handler=run_query)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
