"""Build every lift or one target-qualified function with CMake."""

from __future__ import annotations

from harness.common.paths import BUILD_ROOT, SOURCE_ROOT

import argparse
import shutil

from harness.common.cli import run_main
from harness.domain.selectors import resolve_function_selector
from harness.common.logging import emit_error, emit_json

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
            emit_json(dict(target=manifest.id.value, sources=0))
            return 0
        target = cmake_target_for_directory(manifest.source_dir)

    result = build(root, target)
    emit_json(dict(target=target, exit_code=result.returncode))
    if result.returncode:
        emit_error((result.stderr or result.stdout)[-512:])
    return result.returncode


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="bin/harness build",
        description="build all lifts, one TARGET, or one TARGET@0xADDRESS",
    )
    parser.add_argument("selector", nargs="?", default="all")
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
