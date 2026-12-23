"""Report the live matching status of every tracked C lift."""

from __future__ import annotations

import argparse

from harness.common.cli import run_main
from harness.common.logging import emit_json, emit_text

from ..common.output import resolve_detail
from ..decomp.status import (
    build_report,
    project_report,
    render_text,
    status_page,
    write_report,
)
from ..decomp.status_args import status_parser


def run(args: argparse.Namespace) -> int:
    paged = any(value is not None for value in (args.state, args.limit, args.cursor))
    if paged and (not args.json or args.coverage_only or args.detail is not None):
        raise ValueError(
            "status pages require --json without --coverage-only or --detail"
        )
    limit = 100 if args.limit is None else args.limit
    if not 1 <= limit <= 1000:
        raise ValueError("status limit must be between 1 and 1000")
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
    page = status_page(report, args.state, limit, args.cursor) if paged else None
    if args.out is not None:
        output = args.out if args.out.is_absolute() else root / args.out
        write_report(output, report)
    detail = resolve_detail(requested=args.detail, json_output=args.json)
    if args.json:
        emit_json(page if paged else project_report(report, detail), indent=2)
    else:
        emit_text(render_text(report, detail))
    return 2 if report["lifts"]["invalid"] else 0


def build_parser() -> argparse.ArgumentParser:
    parser = status_parser()
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
