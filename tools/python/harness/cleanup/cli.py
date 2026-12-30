"""Assess or remove known disposable repository outputs."""

from __future__ import annotations

import argparse

from harness.cleanup.inventory import Options, assess, estimate_bytes
from harness.cleanup.operations import execute
from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_json


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="bin/harness cleanup",
        description="Remove stale generated outputs; preview with --dry-run.",
    )
    add_root_argument(parser)
    parser.add_argument(
        "--dry-run", action="store_true", help="print operations without writes"
    )
    parser.add_argument(
        "--with-worktrees",
        action="store_true",
        help="include clean, merged, inactive local linked worktrees",
    )
    parser.add_argument(
        "--with-session-history",
        action="store_true",
        help="include inactive session history older than 24 hours",
    )
    parser.add_argument(
        "--with-evidence",
        action="store_true",
        help="include eligible historical out/ evidence older than 24 hours",
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help="include all optional categories, retaining safeguards",
    )
    parser.set_defaults(handler=run)
    return parser


def run(args: argparse.Namespace) -> int:
    options = Options(
        worktrees=args.all or args.with_worktrees,
        session_history=args.all or args.with_session_history,
        evidence=args.all or args.with_evidence,
    )
    plan = assess(args.root, options)
    report = {
        "dry_run": args.dry_run,
        "planned": len(plan.operations),
        "operations": [
            {
                "category": operation.category,
                "path": operation.path,
                "reason": operation.reason,
                "estimated_bytes": estimate_bytes([operation]),
            }
            for operation in plan.operations
        ],
        "skipped": [
            {"path": skipped.path, "reason": skipped.reason} for skipped in plan.skipped
        ],
        "unreadable_processes": list(plan.unreadable_processes),
        "estimated_bytes": plan.estimated_bytes,
    }
    if args.dry_run:
        emit_json(report)
        return 0
    result = execute(plan, emit=lambda _message: None)
    report["removed"] = [
        {"category": operation.category, "path": operation.path}
        for operation in result.completed
    ]
    report["removed_bytes"] = result.estimated_bytes
    report["observed_bytes"] = result.observed_bytes
    if result.error:
        report["error"] = result.error
    emit_json(report)
    return 1 if result.error else 0


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
