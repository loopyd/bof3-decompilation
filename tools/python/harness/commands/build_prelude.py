"""Emit or stage the explicit C89 typedef prelude."""

from __future__ import annotations

import argparse
import hashlib
from pathlib import Path

from harness.build.prelude import C89Prelude
from harness.common.cli import add_example_argument, run_main
from harness.common.logging import emit_json, emit_text


def run(args: argparse.Namespace) -> int:
    prelude = C89Prelude()
    digest = hashlib.sha256(prelude.data).hexdigest()
    report = {
        "path": prelude.path,
        "role": prelude.role,
        "bytes": len(prelude.data),
        "sha256": digest,
    }
    if args.output is not None:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_bytes(prelude.data)
        report["output"] = str(args.output)
    if args.json:
        emit_json({**report, "text": prelude.data.decode()}, indent=2)
    elif args.output is not None:
        emit_text(
            f"{prelude.path} -> {args.output}: {len(prelude.data)} bytes, sha256 {digest}"
        )
    else:
        emit_text(prelude.data.decode(), end="")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness build prelude")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--json", action="store_true")
    add_example_argument(
        parser,
        "bin/harness build prelude --output out/include/stdint.h",
    )
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
