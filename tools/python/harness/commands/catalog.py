"""Describe active harness nodes without executing them."""

from __future__ import annotations

import argparse
import json

from harness.common import fields
from harness.common.cli import run_main
from harness.common.config import ActionInput, ActionOutput
from harness.common.logging import emit_json
from harness.registry import DOMAINS


def nodes():
    for domain, spec in DOMAINS.items():
        if spec.passthrough is not None:
            yield domain, (domain, None, spec.passthrough)
        for name, action in spec.actions.items():
            yield f"{domain} {name}", (domain, name, action)


def describe(node: str, entry):
    domain, name, action = entry
    parser = fields.parser_for(domain, name, action)
    example = json.loads(fields.example_json(node, parser))[0][node]
    return {
        "action": node,
        "help": action.help,
        "workflow": DOMAINS[domain].workflow,
        "owner": action.module,
        "entry": action.entry,
        "kind": action.kind,
        "name": action.name,
        "fields": fields.field_lines(parser),
        "example": {"action": node, "args": example},
    }


def catalog(node: str | None = None):
    entries = dict(nodes())
    if node is not None:
        if node not in entries:
            raise ValueError(f"Unknown harness action: {node}")
        return describe(node, entries[node])
    return {
        "domains": {
            domain: {
                "purpose": spec.task_delegation,
                "actions": [key for key, item in entries.items() if item[0] == domain],
            }
            for domain, spec in DOMAINS.items()
        },
        "contract": {
            model.__name__: model.model_json_schema()
            for model in (ActionInput, ActionOutput)
        },
    }


def run(args: argparse.Namespace) -> int:
    emit_json(catalog(args.node))
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness catalog", description=__doc__)
    parser.add_argument("--node", help="Exact action key, e.g. lift gate")
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)
