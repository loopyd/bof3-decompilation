"""Materialize reviewed executable payloads and EMI target images."""

from __future__ import annotations

import argparse

from harness.build.images import TargetImages
from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_text


def run(args: argparse.Namespace) -> int:
    images = TargetImages(root=args.root.resolve(), force=args.force).materialize()
    emit_text(f"binaries: {len(images)} images ready")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="binaries", description="Restore reviewed images from extracted media."
    )
    add_root_argument(parser)
    parser.add_argument(
        "--force", action="store_true", help="replace differing executable images"
    )
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
