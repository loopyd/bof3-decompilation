"""Build progress pages or prepare a public export from local media."""

from __future__ import annotations

import argparse
from pathlib import Path

from harness.common.cli import add_root_argument, run_main
from harness.pages.build import build_site
from harness.pages.publish import build_revision, export_public


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness pages")
    commands = parser.add_subparsers(dest="action", required=True)
    for action in ("build", "preview", "export"):
        command = commands.add_parser(action)
        add_root_argument(command)
        command.set_defaults(handler=run)
        command.add_argument("--revision", required=True, help="source commit")
        command.add_argument("--output", type=Path, required=True)
        if action == "build":
            inputs = command.add_mutually_exclusive_group()
            inputs.add_argument("--cache", type=Path)
            inputs.add_argument(
                "--public-inputs", help="expected public export input digest"
            )
    return parser


def run(args) -> int:
    root = args.root.resolve()
    if args.action == "preview":
        build_revision(root, args.revision, args.output)
    elif args.action == "export":
        export_public(root, args.revision, args.output)
    else:
        build_site(
            root,
            args.output,
            args.revision,
            args.cache,
            public_inputs=args.public_inputs,
        )
    return 0


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
