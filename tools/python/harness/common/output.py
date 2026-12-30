"""Shared output-detail contract for context-heavy commands."""

from __future__ import annotations

import argparse


DETAIL_LEVELS = ("minimal", "normal", "full")


def add_detail_argument(parser: argparse.ArgumentParser) -> None:
    parser.add_argument(
        "--detail",
        choices=DETAIL_LEVELS,
        help="output detail; defaults to full JSON",
    )


def resolve_detail(*, requested: str | None) -> str:
    if requested is not None:
        return requested
    return "full"
