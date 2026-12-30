"""Build and dispatch the Rust BOF3 audio workspace."""

from __future__ import annotations

import argparse

from harness.common.cli import run_main
from harness.common.io import repo_layout
from harness.common.logging import emit_json
from harness.toolchain.media import MediaBuilder
from harness.media.cli import build_media_parser, operation_parser


def build_parser() -> argparse.ArgumentParser:
    return operation_parser("audio")


def build_command_parser() -> argparse.ArgumentParser:
    return build_media_parser("audio")


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


def build_main(argv: list[str] | None = None) -> int:
    return run_main(build_command_parser, argv)


def run_export_driver(args: argparse.Namespace) -> int:
    emit_json({"driver": str(MediaBuilder(repo_layout()).export_driver())})
    return 0


def driver_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness audio export-driver")
    parser.set_defaults(handler=run_export_driver)
    return parser


def driver_main(argv: list[str] | None = None) -> int:
    return run_main(driver_parser, argv)
