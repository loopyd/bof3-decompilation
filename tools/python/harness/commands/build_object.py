"""Inspect or extract symbols from ELF32 MIPS relocatable objects."""

from __future__ import annotations

import argparse
from dataclasses import asdict, is_dataclass
from pathlib import Path

from harness.build.objectfile import RelocatableObjectInspector
from harness.common.cli import add_example_argument, run_main
from harness.common.logging import emit_json, emit_text


def _jsonable(value):
    if isinstance(value, bytes):
        return value.hex()
    if is_dataclass(value):
        return _jsonable(asdict(value))
    if isinstance(value, (tuple, list)):
        return [_jsonable(item) for item in value]
    if isinstance(value, dict):
        return {key: _jsonable(item) for key, item in value.items()}
    return value


def run(args: argparse.Namespace) -> int:
    data = args.object.read_bytes()
    if args.mode == "inspect":
        record = RelocatableObjectInspector.inspect_relocatable_object(
            data, args.entry_symbol
        )
    elif args.mode == "extract":
        record = RelocatableObjectInspector.extract_function(
            data, args.entry_symbol, limit=args.limit
        )
    elif args.mode == "sections":
        record = RelocatableObjectInspector.inspect_sections(
            data, args.entry_symbol, limit=args.limit
        )
    else:
        record = RelocatableObjectInspector.read_object_image(
            data, args.entry_symbol, limit=args.limit
        )
    report = _jsonable(record)
    if args.json:
        emit_json(report, indent=2)
    else:
        emit_text(f"{args.object}: {args.entry_symbol} ({args.mode})")
        emit_json(report, indent=2)
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness build object")
    parser.add_argument("object", type=Path)
    parser.add_argument("entry_symbol")
    parser.add_argument(
        "--mode",
        choices=("inspect", "extract", "sections", "image"),
        default="inspect",
    )
    parser.add_argument("--limit", type=int, default=64 << 20)
    parser.add_argument("--json", action="store_true")
    add_example_argument(
        parser,
        "bin/harness build object build/out/unit.o main --mode extract --json",
    )
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
