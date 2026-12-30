"""Emit target manifest source claims for the CMake configure step.

Emit one compact JSON object per explicit claim.  The CMake
grouping pass consumes this so ``bin/harness build TARGET`` compiles every claimed
lift and header regardless of physical location (semantic ``src/bof3/``
folders may live far outside the manifest ``source_dir``).  Unmigrated
targets emit nothing; CMake keeps the legacy ``source_dir`` inventory
grouping for them.
"""

from __future__ import annotations

import argparse

from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_json

from ..domain.manifests import load_target_manifests


def run(args: argparse.Namespace) -> int:
    root = args.root.resolve()
    for manifest in load_target_manifests(root).values():
        owner = manifest.source_dir
        if manifest.has_explicit_sources:
            # Explicit-claim target: CMake must not ancestry-group unclaimed
            # files under its legacy source_dir into its build target.
            emit_json(dict(kind="migrated", owner=owner, path=""))
        for claimed in manifest.sources + manifest.support_sources:
            emit_json(dict(kind="source", owner=owner, path=claimed))
        for claimed in manifest.headers:
            emit_json(dict(kind="header", owner=owner, path=claimed))
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="manifest-claims")
    add_root_argument(parser)
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
