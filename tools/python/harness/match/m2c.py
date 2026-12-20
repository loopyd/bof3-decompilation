"""m2ctx/m2c command handlers.

Input preparation (splat assembly lookup, deterministic context rendering,
and glabel extraction) lives in ``toolchain.m2c``; selector resolution lives
in ``commands._common``. This module only adapts parsed arguments.
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path

from harness.domain.selectors import resolve_function_selector
from harness.common.logging import emit_error, emit_json, emit_text

from ..common.io import repo_layout
from ..toolchain.m2c import (
    M2cToolchain,
    asm_label,
    context_path,
    jump_table_assembly,
    render_context,
    splat_assembly,
)


def run_m2ctx(args: argparse.Namespace) -> int:
    function, manifest, _ = resolve_function_selector(args.function)
    destination = Path(args.out) if args.out else context_path(function)
    if not destination.is_absolute():
        destination = repo_layout().root / destination
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(render_context(function, manifest), encoding="utf-8")
    if args.json:
        emit_json(
            {
                "target": manifest.id.value,
                "address": f"0x{function.address:08X}",
                "context": str(destination),
            }
        )
    else:
        emit_text(destination)
    return 0


def run_m2c(args: argparse.Namespace) -> int:
    function, manifest, _ = resolve_function_selector(args.function)
    assembly = splat_assembly(manifest, function.address)
    context = context_path(function)
    context.parent.mkdir(parents=True, exist_ok=True)
    context.write_text(render_context(function, manifest), encoding="utf-8")
    layout = repo_layout()
    root = layout.root
    m2c = M2cToolchain(layout)
    arguments: list[str] = [
        "-t",
        "mipsel-gcc-c",
        "-f",
        asm_label(assembly),
        "--globals",
        "used",
        "--valid-syntax",
        "--knr",
        "--deterministic-vars",
        "--comment-style",
        "multiline",
        "--context",
        str(context),
    ]
    for extra in args.context:
        arguments.extend(("--context", extra))
    if args.void:
        arguments.append("--void")
    # A table this function jumps through lives outside it; m2c needs the bytes.
    arguments.append(
        str(jump_table_assembly(manifest, function.address, assembly) or assembly)
    )
    result = m2c.execute(arguments, capture_output=True, text=True)
    seed = re.sub(
        r"\bfunc_([0-9A-Fa-f]{8})\b",
        lambda match: f"func_{match.group(1).upper()}",
        result.stdout,
    )
    if args.out is not None:
        output = Path(args.out)
        if not output.is_absolute():
            output = root / output
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(seed, encoding="utf-8")
    else:
        emit_text(seed, end="")
    if result.stderr:
        emit_error(result.stderr, end="")
    if result.returncode:
        return result.returncode
    return 0
