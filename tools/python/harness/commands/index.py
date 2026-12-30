"""Rebuild the generated cross-target reverse index."""

from __future__ import annotations

import argparse

from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_json

from ..analysis.index import connect, index_path, rebuild
from ..analysis.refresh import ensure_index
from ..analysis.project import analyze_project, status
from ..domain.manifests import load_target_manifests


def run(args: argparse.Namespace) -> int:
    root = args.root.resolve()
    path = ensure_index(
        root,
        load=load_target_manifests,
        inspect=status,
        analyze=analyze_project,
        open_index=connect,
        build=rebuild,
        location=index_path,
    )
    emit_json({"path": str(path.relative_to(root))})
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="bin/harness analysis index", description=__doc__
    )
    add_root_argument(parser)
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
