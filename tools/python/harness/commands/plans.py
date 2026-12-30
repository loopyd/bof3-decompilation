"""Parse persistent Markdown plans and dispatch reviewed consolidation."""

from __future__ import annotations

import argparse
from pathlib import Path

from harness.common.cli import add_root_argument, resolved_root, run_main
from harness.common.logging import emit_json

from harness.domain import plan_documents


class Once(argparse.Action):
    """Reject repeated singular options rather than accepting the last value."""

    def __call__(self, parser, namespace, values, option_string=None):
        seen = getattr(namespace, "_seen", set())
        if self.dest in seen:
            parser.error(f"duplicate option: {option_string}")
        setattr(namespace, "_seen", seen | {self.dest})
        setattr(namespace, self.dest, values if self.nargs != 0 else True)


def dispatch(args: argparse.Namespace) -> int:
    plan_documents.check_path(args.root)
    root = resolved_root(args)
    try:
        if args.command == "consolidate":
            return plan_documents.consolidate(
                root, args.review, args.apply, args.backup_dir
            )
        sources = plan_documents.inventory(root)
        plans = {
            name: plan_documents.parse_plan(raw.decode("utf-8"))
            for name, raw in sources.items()
        }
        if args.command == "list":
            rows = []
            for name, plan in plans.items():
                counts = {
                    kind: {
                        state: sum(
                            i.phase == phase and i.state == state for i in plan.items
                        )
                        for state in plan_documents.STATES
                    }
                    for kind, phase in (("phases", True), ("steps", False))
                }
                rows.append({"name": name, "counts": counts})
            emit_json({"plans": rows, "empty": not plans})
        else:
            selected = args.plan
            if selected is None:
                if len(plans) != 1:
                    raise ValueError(
                        "status requires exactly one plan or an explicit filename"
                    )
                selected = next(iter(plans))
            plan_documents.plan_name(selected)
            if selected not in plans:
                raise ValueError(f"plan not found: {selected}")
            by_id = {item.id: item for item in plans[selected].items}
            items = []
            for item in plans[selected].items:
                row = {
                    "id": item.id,
                    "state": item.state,
                    "title": item.title,
                    "fields": dict(item.fields),
                }
                if item.parent:
                    parent = by_id[item.parent]
                    row["inherited"] = {
                        "parent": parent.id,
                        "depends": parent.fields["Depends"],
                        "blocker": parent.fields["Blocker"],
                    }
                items.append(row)
            emit_json({"plan": selected, "items": items})
        return 0
    except OSError as exc:
        raise ValueError(str(exc)) from exc


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="bin/harness plans", description=__doc__, allow_abbrev=False
    )
    add_root_argument(parser)
    # Shared root declaration, with the same singular-option safety as local flags.
    action = parser._option_string_actions["--root"]
    action.__class__ = Once
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("list", allow_abbrev=False)
    status = commands.add_parser("status", allow_abbrev=False)
    status.add_argument("plan", nargs="?")
    merge = commands.add_parser("consolidate", allow_abbrev=False)
    merge.add_argument("review", type=Path)
    merge.add_argument("--apply", action=Once, nargs=0, default=False)
    merge.add_argument("--backup-dir", type=Path, action=Once)
    parser.set_defaults(handler=dispatch)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
