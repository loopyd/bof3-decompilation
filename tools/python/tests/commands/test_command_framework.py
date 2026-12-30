"""Pydantic CommandRegistry/CommandNode recursively dispatched CLI framework."""

from __future__ import annotations

import argparse

from harness.cli import build_registry
from harness.common.command import (
    CommandNode,
    CommandParser,
    CommandRegistry,
    add_command_nodes,
    dispatch_parser,
)


def test_command_registry_decorator_and_dispatch() -> None:
    registry = CommandRegistry(prog="demo")
    registry.node(CommandNode(name="group", help="group help", add_help=False))
    seen = []

    @registry.command("run", help="run help", parent="group", add_help=False)
    def run_handler(args: argparse.Namespace, extra_args: list[str]) -> int:
        seen.append((args, extra_args))
        return 7

    parser = registry.build_parser()
    assert isinstance(parser, CommandParser)
    assert dispatch_parser(parser, ["group", "run", "--flag", "x"]) == 7
    assert seen and seen[0][1] == ["--flag", "x"]


def test_recursive_command_nodes_and_harness_registry() -> None:
    seen = []
    parser = argparse.ArgumentParser(prog="root")
    add_command_nodes(
        parser,
        (
            CommandNode(
                name="outer",
                help="outer",
                add_help=False,
                children=(
                    CommandNode(
                        name="inner",
                        help="inner",
                        handler=lambda args, extra: seen.append(extra) or 0,
                        add_help=False,
                    ),
                ),
            ),
        ),
    )
    assert dispatch_parser(parser, ["outer", "inner", "--x"]) == 0
    assert seen == [["--x"]]

    registry = build_registry()
    names = {node.name for node in registry.nodes}
    assert {"analysis", "naming", "cleanup"} <= names
    analysis = next(node for node in registry.nodes if node.name == "analysis")
    assert any(child.name == "index" for child in analysis.children)


def test_mixed_domain_build_passthrough_reaches_owner(capsys) -> None:
    from harness import cli

    assert cli.main(["build", "exe/nonexistent@0x80000000"]) == 2
    captured = capsys.readouterr()
    assert "unknown target" in captured.out and not captured.err
