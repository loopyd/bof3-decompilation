"""Generate the ignored compilation database used by focused tooling."""

from __future__ import annotations

import argparse

from harness.build.database import CompilationDatabase
from harness.common.cli import add_root_argument, run_main
from harness.common.io import repo_layout
from harness.common.logging import emit_json


def run(args: argparse.Namespace) -> int:
    root = args.root.resolve()
    emit_json(
        {"path": str(CompilationDatabase(repo_layout(root)).write().relative_to(root))}
    )
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="compile-commands")
    add_root_argument(parser)
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
