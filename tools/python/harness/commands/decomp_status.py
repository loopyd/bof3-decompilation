"""Report the live matching status of every tracked C lift."""

from __future__ import annotations

import argparse
from pathlib import Path

from harness.common.cli import add_example_argument, add_root_argument, run_main
from harness.common.logging import emit_json, emit_text

from ..decomp.status import build_report, project_report, render_text, write_report
from ..common.output import add_detail_argument, resolve_detail


def run(args: argparse.Namespace) -> int:
    if args.coverage_only:
        if args.out is not None:
            raise ValueError("--coverage-only rejects --out; coverage is stdout-only")
        from ..decomp.coverage import build_coverage, render_coverage

        report = build_coverage(args.root, args.targets)
        detail = resolve_detail(requested=args.detail, json_output=args.json)
        if args.json:
            emit_json(report, indent=2)
        else:
            emit_text(render_coverage(report, detail))
        return 2
    root = args.root.resolve()
    report = build_report(root, args.targets, use_cache=not args.no_cache)
    if args.out is not None:
        output = args.out if args.out.is_absolute() else root / args.out
        write_report(output, report)
    detail = resolve_detail(requested=args.detail, json_output=args.json)
    if args.json:
        emit_json(project_report(report, detail), indent=2)
    else:
        emit_text(render_text(report, detail))
    return 2 if report["lifts"]["invalid"] else 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness lift status")
    add_root_argument(parser)
    add_example_argument(parser, "bin/harness lift status exe/logo")
    parser.add_argument(
        "--json",
        action="store_true",
        help="print JSON; complete unless --detail projects it",
    )
    add_detail_argument(parser)
    parser.add_argument(
        "--no-cache",
        action="store_true",
        help="recompute every lift instead of reusing disposable audit summaries",
    )
    parser.add_argument(
        "--coverage-only",
        action="store_true",
        help="report original coverage without builds or writes",
    )
    parser.add_argument("-o", "--out", type=Path, help="write the complete JSON report")
    parser.add_argument(
        "targets", metavar="TARGET", nargs="*", help="target IDs to check"
    )
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
