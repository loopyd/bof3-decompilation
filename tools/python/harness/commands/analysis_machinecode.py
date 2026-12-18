"""Derive bounded MIPS-I leaf schedules from function bytes."""

from __future__ import annotations

import argparse
from dataclasses import asdict, is_dataclass
from pathlib import Path
from types import SimpleNamespace

from harness.analysis.machinecode import MachineCodeSchedules
from harness.common.cli import add_example_argument, run_main
from harness.common.logging import emit_json, emit_text

_METHODS = {
    "zero-return": MachineCodeSchedules.derive_zero_return_leaf,
    "empty-return": MachineCodeSchedules.derive_empty_return_leaf,
    "byte-comparison": MachineCodeSchedules.derive_byte_comparison_leaf,
}


def _jsonable(value):
    if is_dataclass(value):
        return {key: _jsonable(item) for key, item in asdict(value).items()}
    if isinstance(value, (tuple, list)):
        return [_jsonable(item) for item in value]
    if isinstance(value, dict):
        return {key: _jsonable(item) for key, item in value.items()}
    return value


def run(args: argparse.Namespace) -> int:
    content = args.source.read_bytes()
    length = len(content) - args.offset if args.length is None else args.length
    if args.offset < 0 or length < 0 or args.offset + length > len(content):
        raise ValueError("machine-code interval outside source bounds")
    data = content[args.offset : args.offset + length]
    member = SimpleNamespace(
        key=args.member or f"{args.source}@{args.address:#x}",
        start=args.address,
        end=args.address + len(data),
    )
    source = SimpleNamespace(instruction_bytes=data, pc=args.address)
    kinds = tuple(_METHODS) if args.kind == "all" else (args.kind,)
    report = {kind: _jsonable(_METHODS[kind](member, source)) for kind in kinds}
    if args.json:
        emit_json(report, indent=2)
    else:
        for kind, facts in report.items():
            leaf = facts.get("leaf")
            emit_text(
                f"{kind}: {'matched' if leaf else 'unmatched'} "
                f"expected_pcs={len(facts['expected_pcs'])} "
                f"covered_pcs={len(facts['covered_pcs'])}"
            )
    return 0


def _integer(value: str) -> int:
    return int(value, 0)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness analysis machinecode")
    parser.add_argument("source", type=Path)
    parser.add_argument("--address", type=_integer, required=True)
    parser.add_argument("--offset", type=_integer, default=0)
    parser.add_argument("--length", type=_integer)
    parser.add_argument("--member")
    parser.add_argument(
        "--kind",
        choices=(*_METHODS, "all"),
        default="all",
    )
    parser.add_argument("--json", action="store_true")
    add_example_argument(
        parser,
        "bin/harness analysis machinecode out/unit.bin --address 0x80010000 --length 8 --json",
    )
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
