"""Argument schema for lift status and registry field discovery."""

from __future__ import annotations

import argparse
from pathlib import Path

from harness.common.cli import add_root_argument
from harness.common.output import add_detail_argument


def status_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness lift status")
    add_root_argument(parser)
    parser.add_argument(
        "--json",
        action="store_true",
        help="print JSON; complete unless --detail projects it",
    )
    add_detail_argument(parser)
    parser.add_argument("--state", choices=("exact", "partial", "invalid"))
    parser.add_argument(
        "--limit", type=int, help="compact JSON rows per page (1-1000, default 100)"
    )
    parser.add_argument("--cursor", help="continue the same measured JSON selection")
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
    return parser
