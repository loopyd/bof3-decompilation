"""Build every lift or one target-qualified function with CMake."""

from __future__ import annotations

from harness.common.paths import BUILD_ROOT, SOURCE_ROOT

import argparse
import shutil

from harness.common.cli import add_example_argument, resolve_function_selector, run_main
from harness.common.logging import emit_error, emit_text

from ..build.operations import (
    build,
    cmake_target_for_directory,
    cmake_target_for_source,
)
from ..domain.claims import manifest_source_paths
from ..domain.ids import normalize_target_id
from ..domain.registry import lookup_target_manifest
from ..common.io import repo_layout


def run(args: argparse.Namespace) -> int:
    root = repo_layout().root
    if args.selector == "clean":
        shutil.rmtree(root / BUILD_ROOT / SOURCE_ROOT, ignore_errors=True)
        return 0
    if shutil.which("cmake") is None:
        raise FileNotFoundError("cmake executable not found in PATH")

    target = "lifts"
    if args.selector != "all" and "@" in args.selector:
        _function, _manifest, source = resolve_function_selector(args.selector)
        if source is None or not source.is_file():
            raise FileNotFoundError(f"lift source not found for {args.selector}")
        target = cmake_target_for_source(root, source)
    elif args.selector != "all":
        manifest = lookup_target_manifest(root, args.selector)
        if manifest is None:
            raise ValueError(
                f"unknown target: {normalize_target_id(args.selector).value}"
            )
        if not manifest_source_paths(root, manifest):
            emit_text(f"{manifest.id.value}: no authored sources")
            return 0
        target = cmake_target_for_directory(manifest.source_dir)

    result = build(root, target)
    emit_text(result.stdout, end="")
    emit_error(result.stderr, end="")
    return result.returncode


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="bin/harness build",
        description="build all lifts, one TARGET, or one TARGET@0xADDRESS",
    )
    parser.add_argument("selector", nargs="?", default="all")
    add_example_argument(parser, "bin/harness build exe/logo@0xADDRESS")
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
