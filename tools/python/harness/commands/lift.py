"""Target-qualified entry points for the one-function lifting loop.

These commands deliberately resolve a ``TARGET@0xADDRESS`` before touching a
source file.  This prevents an identically-addressed function in another EMI
entry from accidentally becoming the build or match target.
"""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

from harness.domain.selectors import resolve_function_selector
from harness.common.cli import run_main
from harness.common.logging import emit_json, emit_text

from ..domain.ids import FUNCTION_ID_HELP
from ..common.io import repo_layout
from ..match.measurement import NativeMeasurement
from ..common.output import add_detail_argument, resolve_detail
from ..match.output import (
    format_asm_diff_llm,
    format_asm_diff_summary,
    format_asm_side_by_side,
)
from ..match.m2c import run_m2c, run_m2ctx


def _print_match(
    payload: dict[str, object],
    *,
    json_output: bool,
    bytes_only: bool,
    detail: str | None = None,
) -> int:
    exact = bool(payload["byte_match"])
    resolved = resolve_detail(requested=detail, json_output=json_output)
    if json_output:
        if bytes_only:
            emit_json(payload, indent=2)
        else:
            projected = payload
            if resolved == "minimal":
                projected = {
                    key: payload[key]
                    for key in (
                        "schema",
                        "function",
                        "address",
                        "status",
                        "byte_match",
                        "instruction_count",
                    )
                }
            elif resolved == "normal":
                projected = {
                    key: payload[key]
                    for key in (
                        "schema",
                        "function",
                        "address",
                        "status",
                        "byte_match",
                        "instruction_count",
                        "original_size",
                        "current_size",
                        "size_delta",
                        "first_mismatch",
                    )
                }
                outputs = payload["outputs"]
                if not isinstance(outputs, dict):
                    raise ValueError("invalid asm-diff payload outputs")
                projected["diff"] = outputs["diff"]
            emit_json(projected, indent=2)
    elif bytes_only:
        status = "MATCH" if exact else "DIFFER"
        emit_text(f"{status} {payload['function']}@{payload['address']} bytes")
    else:
        root = repo_layout().root
        if resolved == "minimal":
            emit_text(format_asm_diff_summary(payload, root=root))
        elif resolved == "normal":
            emit_text(format_asm_diff_llm(payload, root=root))
        else:
            outputs = payload["outputs"]
            if not isinstance(outputs, dict):
                raise ValueError("invalid asm-diff payload outputs")
            diff = Path(outputs["diff"])
            emit_text(format_asm_diff_summary(payload, root=root))
            if diff.is_file() and diff.stat().st_size:
                emit_text(diff.read_text(encoding="utf-8"), end="")
    return 0 if exact else 1


def _measurement(selector: str) -> NativeMeasurement:
    function, manifest, source = resolve_function_selector(selector)
    if source is None or not source.is_file():
        raise FileNotFoundError(
            f"lifted source does not exist for {function.target.value}@0x{function.address:08X}; "
            "generate and review it (a lift source must carry '@source' and "
            "'@behavior' metadata)"
        )
    return NativeMeasurement(
        root=repo_layout().root, function=function, manifest=manifest, source=source
    )


def _run_comparison(args: argparse.Namespace) -> int:
    from harness.match.comparison import compare_units

    if args.function and args.selectors:
        raise ValueError("supply function or selectors, not both")
    if getattr(args, "image_evidence", False) or getattr(args, "detail", None):
        raise ValueError("grouped comparison does not support image_evidence or detail")
    payload = compare_units(
        repo_layout().root,
        args.selectors or [args.function],
        context=3 if args.context is None else args.context,
        offset=args.offset,
        limit=args.limit,
        passes=args.passes,
    )
    emit_json(payload)
    if any("error" in row for row in payload["members"]):
        return 2
    return int(not all(row["exact_match"] for row in payload["members"]))


def run_asm_diff(args: argparse.Namespace) -> int:
    if (
        args.selectors
        or args.passes
        or args.context is not None
        or args.offset
        or args.limit != 64
    ):
        return _run_comparison(args)
    return _print_match(
        _measurement(args.function).run(
            diagnostics=True,
            image_evidence=getattr(args, "image_evidence", False),
        ),
        json_output=args.json,
        bytes_only=False,
        detail=args.detail,
    )


def run_asm_compare(args: argparse.Namespace) -> int:
    if args.json or args.selectors or args.passes or args.offset or args.limit != 64:
        return _run_comparison(args)
    payload = _measurement(args.function).run(diagnostics=True)
    emit_text(
        format_asm_side_by_side(payload, root=repo_layout().root, context=args.context)
    )
    return 0 if payload["exact_match"] else 1


def run_byte_match(args: argparse.Namespace) -> int:
    return _print_match(
        _measurement(args.function).run(
            diagnostics=False,
            image_evidence=getattr(args, "image_evidence", False),
        ),
        json_output=args.json,
        bytes_only=True,
    )


def run_promote(args: argparse.Namespace) -> int:
    measurement = _measurement(args.function)
    source = measurement.source
    candidate = Path(args.candidate).resolve()
    if not candidate.is_file():
        raise FileNotFoundError(f"candidate source does not exist: {candidate}")
    # Promotion intentionally never copies a candidate.  Exact matching is
    # target-local, so a candidate must first be installed at its owned path by
    # the maintainer, then this command validates it.
    if candidate != source.resolve():
        raise ValueError(
            "validate-only promotion requires the candidate at its owned source path: "
            f"{source.relative_to(repo_layout().root)}"
        )
    format_check = subprocess.run(
        ["clang-format", "--dry-run", "--Werror", str(candidate)],
        capture_output=True,
        text=True,
    )
    if format_check.returncode:
        raise RuntimeError(
            f"candidate is not clang-format clean: {format_check.stderr}"
        )
    payload = measurement.run(diagnostics=True)
    result = _print_match(
        payload, json_output=args.json, bytes_only=False, detail=args.detail
    )
    if result == 0 and not args.json:
        emit_text(
            "validated; manually retain the source, Splat boundary, and symbol-map edits"
        )
    return result


def build_parser(command: str) -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog=f"bin/harness lift {command}")
    if command in {"asm-compare", "asm-diff"}:
        parser.add_argument("--selectors", action="append")
        parser.add_argument("--passes", action="store_true")
        parser.add_argument("--limit", type=int, default=64)
        parser.add_argument("--offset", type=int, default=0)
    if command == "m2ctx":
        parser.add_argument("function", nargs="?", help=FUNCTION_ID_HELP)
        parser.add_argument("-o", "--out")
        parser.add_argument("--json", action="store_true")
        parser.set_defaults(handler=run_m2ctx)
    elif command == "m2c":
        parser.add_argument("function", nargs="?", help=FUNCTION_ID_HELP)
        parser.add_argument("--void", action="store_true")
        parser.add_argument("-o", "--out")
        parser.add_argument("-c", "--context", action="append", default=[])
        parser.set_defaults(handler=run_m2c)
    elif command in {"asm-diff", "byte-match"}:
        parser.add_argument("function", nargs="?", help=FUNCTION_ID_HELP)
        parser.add_argument("--json", action="store_true")
        parser.add_argument(
            "--image-evidence",
            action="store_true",
            help="include original and freshly linked function-image hashes in full JSON",
        )
        if command == "asm-diff":
            parser.add_argument("--context", type=int)
            add_detail_argument(parser)
        parser.set_defaults(
            handler=run_asm_diff if command == "asm-diff" else run_byte_match
        )
    elif command == "asm-compare":
        parser.add_argument("--json", action="store_true")
        parser.add_argument("function", nargs="?", help=FUNCTION_ID_HELP)
        parser.add_argument(
            "--context",
            type=int,
            default=None,
            help="show differing rows plus this many equal rows each side; default is every row",
        )
        parser.set_defaults(handler=run_asm_compare)
    elif command == "promote":
        parser.add_argument("function", nargs="?", help=FUNCTION_ID_HELP)
        parser.add_argument("candidate", nargs="?")
        parser.add_argument("--json", action="store_true")
        add_detail_argument(parser)
        parser.set_defaults(handler=run_promote)
    else:
        raise ValueError(f"unknown lift command: {command}")
    return parser


def main(argv: list[str] | None = None) -> int:
    """Run one lift command from ``[command, *args]``."""
    args = sys.argv[1:] if argv is None else list(argv)
    if not args:
        raise SystemExit("bin/harness lift: action is required")
    command, *arguments = args

    def parser_for_command():
        parser = build_parser(command)
        parser.set_defaults(argument_validator=validate)
        return parser

    def validate(parser, fields):
        if not fields.function and not getattr(fields, "selectors", None):
            parser.error(f"{FUNCTION_ID_HELP} is required")
        if command == "promote" and not fields.candidate:
            parser.error("candidate.c is required")

    return run_main(parser_for_command, arguments)
