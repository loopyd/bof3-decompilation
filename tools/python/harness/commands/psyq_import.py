"""Stage the PsyQ 4.7 build-header baseline."""

from __future__ import annotations

import argparse
from pathlib import Path

from harness.common.cli import add_example_argument, add_root_argument, run_main
from harness.common.logging import emit_text

from ..common.io import DEFAULT_PSYQ_VERSION, repo_layout
from ..toolchain.psyq import import_psyq_sdk


def run(args: argparse.Namespace) -> int:
    root = args.root.resolve()
    layout = repo_layout(root)
    destination = args.dest or layout.psyq_root
    staged = import_psyq_sdk(
        dest=destination,
        archive=args.archive,
        archive_url=args.archive_url,
        private_assets_root=args.private_root or layout.private_assets_dir,
        inputs_root=layout.inputs_dir,
        version=args.version,
        force=args.force,
    )
    emit_text(staged)
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness psyq import")
    add_root_argument(parser)
    add_example_argument(
        parser, "bin/harness psyq import --archive inputs/external/psyq-4.7.zip"
    )
    parser.add_argument("--version", default=DEFAULT_PSYQ_VERSION)
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--archive-url")
    parser.add_argument("--dest", type=Path)
    parser.add_argument("--private-root", type=Path)
    parser.add_argument("--force", action="store_true")
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
