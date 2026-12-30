"""Compiler variant catalog inspection and lifecycle commands."""

from __future__ import annotations

import argparse

from harness.common.cli import run_main
from harness.common.logging import emit_error, emit_json

from ..common.io import repo_layout
from ..toolchain.gcc_variants import load_variants, lookup_variant, resolve_variant


def _cmd_list(args: argparse.Namespace) -> int:
    layout = repo_layout()
    try:
        candidates = load_variants(layout, validate=args.validate)
        if not candidates:
            emit_json(
                {
                    "schema": "harness.compiler-variants/v1",
                    "candidates": [],
                    "status": "empty",
                }
            )
            return 0
        payload = {
            "schema": "harness.compiler-variants/v1",
            "candidates": [{"id": v.id, "label": v.label} for v in candidates],
        }
        emit_json(payload)
    except ValueError as exc:
        emit_error(f"compiler-variants: schema validation error: {exc}")
        return 2
    return 0


def _cmd_install(args: argparse.Namespace) -> int:
    layout = repo_layout()
    try:
        variant = lookup_variant(layout, args.id)
        status = variant.install(layout, force=args.force)
        emit_json({"id": args.id, "status": status})
    except (ValueError, FileNotFoundError, RuntimeError, OSError) as exc:
        emit_error(f"install {args.id}: {exc}")
        return 2
    return 0


def _cmd_verify(args: argparse.Namespace) -> int:
    layout = repo_layout()
    try:
        variant = lookup_variant(layout, args.id)
        status = variant.verify(layout)
        identity = variant.verify_identity(layout)
        emit_json(
            {
                "id": args.id,
                "status": status,
                "version": identity.split(chr(10))[0],
            }
        )
    except (ValueError, FileNotFoundError, RuntimeError) as exc:
        emit_error(f"verify {args.id}: {exc}")
        return 2
    return 0


def _cmd_path(args: argparse.Namespace) -> int:
    """Print the verified installed GCC path without changing installation state."""
    layout = repo_layout()
    try:
        variant = lookup_variant(layout, args.id)
        # CMake configure captures this stdout verbatim as PSX_GCC.
        emit_json({"path": str(resolve_variant(layout, variant))})
    except (ValueError, FileNotFoundError, RuntimeError, OSError) as exc:
        emit_error(f"path {args.id}: {exc}")
        return 2
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness build variants")
    subparsers = parser.add_subparsers(dest="command")

    p = subparsers.add_parser("list", help="Show catalog entries")
    p.add_argument(
        "--no-validate",
        dest="validate",
        action="store_false",
        default=True,
        help="Skip full schema validation",
    )
    p.set_defaults(handler=_cmd_list)

    p = subparsers.add_parser("install", help="Download and install a variant")
    p.add_argument("id", help="Catalog ID to install")
    p.add_argument("--force", action="store_true", help="Re-install even if present")
    p.set_defaults(handler=_cmd_install)

    p = subparsers.add_parser("verify", help="Verify installed variant")
    p.add_argument("id", help="Catalog ID to verify")
    p.set_defaults(handler=_cmd_verify)

    p = subparsers.add_parser("path", help="Print verified GCC path for CMake")
    p.add_argument("id", help="Catalog ID")
    p.set_defaults(handler=_cmd_path)

    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
