"""Inspect the central store or apply an explicitly reviewed maintenance plan."""

import argparse
import sqlite3

from harness.common.cli import run_main
from harness.common.config import ActionInput
from harness.common.logging import emit_json
from harness.common.paths import repository_root
from harness.repository.pruning import PruneRequest, maintain


def build_parser():
    from harness.registry import DOMAINS

    parser = argparse.ArgumentParser(prog="bin/harness database", allow_abbrev=False)
    actions = parser.add_subparsers(dest="operation", required=True)
    for name in DOMAINS["database"].actions:
        command = actions.add_parser(name, allow_abbrev=False)
        command.set_defaults(handler=run)
        command.add_argument(
            "--details", action="store_true", help="include models with no findings"
        )
        command.add_argument(
            "--apply", action="store_true", help="execute the reviewed plan"
        )
        command.add_argument("--plan", help="review token from a matching report")
        command.add_argument(
            "--test-target",
            action="append",
            default=[],
            help="explicit test namespace; never inferred from names",
        )
        if name == "maintenance":
            command.add_argument(
                "--previous-bytes",
                type=int,
                help="logical_bytes from the previous report for growth advice",
            )
            command.add_argument(
                "--test-table",
                action="append",
                default=[],
                help="exact unregistered test table from report",
            )
            command.add_argument(
                "--vacuum", action="store_true", help="reclaim free pages after cleanup"
            )
        elif name == "prune":
            command.add_argument(
                "model",
                choices=[
                    key[6:].replace("-", "_")
                    for key in DOMAINS["database"].actions
                    if key.startswith("prune-")
                ],
                help="registered table name",
            )
    return parser


def run(args: ActionInput):
    fields = args.model_dump(exclude={"operation"})
    if args.operation.startswith("prune-"):
        fields["model"] = args.operation.removeprefix("prune-").replace("-", "_")
    try:
        report = maintain(repository_root(), PruneRequest.model_validate(fields))
    except sqlite3.Error as error:
        raise ValueError(f"database maintenance failed: {error}") from error
    emit_json(report)
    return 0


def main(argv=None):
    return run_main(build_parser, argv)
