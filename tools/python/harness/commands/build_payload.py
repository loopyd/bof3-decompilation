"""Build a verified hybrid executable or resident EMI payload."""

from __future__ import annotations

import argparse
from pathlib import Path

from harness.build.payload import build_payload
from harness.common.cli import (
    SingleValue,
    add_root_argument,
    resolved_root,
    run_main,
)

from harness.common.logging import emit_json


def run(args: argparse.Namespace) -> int:
    root = resolved_root(args)
    report = build_payload(root, args.target, args.output_dir)
    emit_json(report)
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness build payload")
    parser.add_argument("target")
    parser.add_argument("--output-dir", type=Path, action=SingleValue, required=True)
    add_root_argument(parser)
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
