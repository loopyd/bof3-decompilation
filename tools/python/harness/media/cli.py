"""Forward ordered media arguments and preserve the native command's streams."""

from __future__ import annotations

import argparse
import os

from harness.common.io import repo_layout
from harness.common.logging import emit_error, emit_json
from harness.common.process import exec_tool
from harness.toolchain.media import MediaBuilder

_JSON_OPERATIONS = {
    "objects": {"index", "query", "verify"},
    "textures": {
        "categories",
        "ranges",
        "query",
        "unpack",
        "pack",
        "verify",
        "coverage",
    },
}


def native_arguments(component: str, arguments: list[str]) -> list[str]:
    if "--json" in arguments:
        raise ValueError("output_format_fixed")
    if not arguments or arguments[0] == "package":
        return arguments
    if component in {"text", "audio"} or arguments[0] in _JSON_OPERATIONS.get(
        component, ()
    ):
        return [*arguments, "--json"]
    return arguments


def _dispatch(args: argparse.Namespace) -> int:
    builder = MediaBuilder(repo_layout())
    if args.operation == "build":
        paths = builder.build(args.component)
        if not args.arguments:
            emit_json({"products": [str(path) for path in paths.products]})
            return 0
        binary = paths.binary
        arguments = args.arguments
    else:
        override = os.environ.get("PSX_BOF3_TEXT") if args.component == "text" else None
        if override:
            emit_error(f"PSX_BOF3_TEXT overrides the text command: {override}")
        binary = override or builder.executable(args.component)
        arguments = [args.operation, *args.arguments]
    return exec_tool(str(binary), native_arguments(args.component, arguments))


def operation_parser(component: str) -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog=f"bin/harness {component}", add_help=False)
    parser.add_argument("operation")
    parser.add_argument("arguments", nargs=argparse.REMAINDER)
    parser.set_defaults(handler=_dispatch, component=component)
    return parser


def build_media_parser(component: str) -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog=f"bin/harness {component} build",
        description=f"Build the {component} workspace with its installed Rust toolchain and cached dependencies.",
    )
    if component == "audio":
        parser.add_argument(
            "arguments",
            nargs=argparse.REMAINDER,
            help="optionally run OPERATION and its arguments after building",
        )
    parser.set_defaults(
        handler=_dispatch, component=component, operation="build", arguments=[]
    )
    return parser
