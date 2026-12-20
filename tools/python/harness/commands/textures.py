"""Build and dispatch the Rust BOF3 texture component."""

from __future__ import annotations

import argparse

from harness.common.cli import run_main
from harness.common.io import repo_layout
from harness.common.logging import emit_text
from harness.common.process import exec_tool
from harness.toolchain.media import MediaBuilder


def run_tool(args: argparse.Namespace) -> int:
    binary = MediaBuilder(repo_layout()).textures()
    return exec_tool(str(binary), [args.operation, *args.arguments])


def run_build(args: argparse.Namespace) -> int:
    emit_text(MediaBuilder(repo_layout()).textures())
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness textures", add_help=False)
    parser.add_argument(
        "operation",
        choices=(
            "categories",
            "index",
            "query",
            "unpack",
            "pack",
            "frame",
            "verify",
            "coverage",
            "ranges",
            "package",
        ),
    )
    parser.add_argument("arguments", nargs=argparse.REMAINDER)
    parser.set_defaults(handler=run_tool)
    return parser


def build_command_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="bin/harness textures build",
        description="Build the Rust texture tool with its installed pinned toolchain and cached dependencies.",
    )
    parser.set_defaults(handler=run_build)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


def build_main(argv: list[str] | None = None) -> int:
    return run_main(build_command_parser, argv)
