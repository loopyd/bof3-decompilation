"""Command transport for isolated PCSX-Redux evidence missions."""

from __future__ import annotations

import argparse
from pathlib import Path

from harness.common.cli import (
    add_root_argument,
    resolved_root,
    run_main,
)
from harness.common.logging import emit_json
from harness.common.io import repo_layout
from harness.runtime.session import run_session
from harness.toolchain.pcsx import PcsxReduxToolchain


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness runtime", description=__doc__)
    add_root_argument(parser)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser(
        "status", help="inspect pinned source, emulator and SDL identities"
    ).set_defaults(handler=run_runtime)
    catalogue = commands.add_parser(
        "missions",
        aliases=["catalog"],
        help="inspect verified embedded mission resources",
    )
    catalogue.set_defaults(handler=run_runtime)
    command = commands.add_parser(
        "run", help="execute a trusted Lua mission with bounded process ownership"
    )
    for name in ("bios", "output"):
        command.add_argument(f"--{name}", type=Path, required=True)
    selection = command.add_mutually_exclusive_group(required=True)
    selection.add_argument("--script", type=Path)
    selection.add_argument("--mission")
    command.add_argument("--executable", type=Path, help="optional PS-X EXE to load")
    command.add_argument(
        "--movie",
        action="append",
        default=[],
        metavar="NAME,MAX_SECONDS,MAX_BYTES",
        help="declare a bounded Matroska movie (repeatable for trusted scripts)",
    )
    audio = command.add_mutually_exclusive_group()
    audio.add_argument(
        "--audio-cold-capture",
        metavar="SAMPLES,BLOCKS,EVENTS,SCHEDULING",
        help="record from the first SPU worker after initial reset, with explicit limits",
    )
    audio.add_argument(
        "--audio-cooperative-capture",
        metavar="SAMPLES,BLOCKS,EVENTS,SCHEDULING,QUANTUM,CHUNK",
        help="select serialized native audio turns with an explicit CPU quantum and callback chunk",
    )
    command.add_argument(
        "--origin",
        type=Path,
        help="verify saved-state capture receipt and tool/media identities",
    )
    command.add_argument(
        "--disc", type=Path, help="CUE with BINARY tracks; pin and mount declared media"
    )
    command.add_argument(
        "--replacement",
        action="append",
        default=[],
        metavar="NAME=CUE",
        help="declare a named replacement disc (at most seven; 8 GiB aggregate)",
    )
    command.add_argument(
        "--module",
        action="append",
        default=[],
        metavar="NAME=PATH",
        help="stage and hash a Lua module (repeatable)",
    )
    command.add_argument(
        "--input",
        action="append",
        default=[],
        metavar="NAME=PATH",
        help="stage and hash a mission input (repeatable)",
    )
    command.add_argument(
        "--argument",
        action="append",
        default=[],
        metavar="NAME=VALUE",
        help="mission argument exposed as PSX_RUNTIME_ARG_NAME (repeatable)",
    )
    command.add_argument("--output-limit", type=int, default=2 * 1024 * 1024)
    command.set_defaults(handler=run_runtime)
    return parser


def run_runtime(args: argparse.Namespace) -> int:
    toolchain = PcsxReduxToolchain(repo_layout(resolved_root(args)))
    if args.command == "status":
        report = {"schema": "psx.runtime-status/v1", **toolchain.verified_identity()}
    elif args.command in {"missions", "catalog"}:
        report = toolchain.verified_identity()["resources"]
    else:
        report = run_session(
            toolchain,
            bios=args.bios,
            executable=args.executable,
            script=args.script,
            mission=args.mission,
            output=args.output,
            output_limit=args.output_limit,
            arguments=args.argument,
            modules=args.module,
            files=args.input,
            disc=args.disc,
            replacements=args.replacement,
            origin=args.origin,
            audio_cold_capture=args.audio_cold_capture,
            audio_cooperative_capture=args.audio_cooperative_capture,
            movies=args.movie,
        )
    emit_json(report, indent=2)
    return int(report.get("status") == "failed")


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)
