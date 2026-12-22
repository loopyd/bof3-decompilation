"""Build and dispatch the Rust BOF3 textures workspace."""

from __future__ import annotations

import argparse

from harness.common.cli import run_main
from harness.media.cli import build_media_parser, operation_parser


def build_parser() -> argparse.ArgumentParser:
    return operation_parser("textures")


def build_command_parser() -> argparse.ArgumentParser:
    return build_media_parser("textures")


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


def build_main(argv: list[str] | None = None) -> int:
    return run_main(build_command_parser, argv)
