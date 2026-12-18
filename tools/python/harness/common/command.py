"""Pydantic command-node and CLI decorator framework adapted from easyllama.

Llamacpp's ``CommandNode`` recursive argparse dispatch is ported here with
Pydantic v2 record validation and a decorator registration interface.  Command
handlers receive the parsed namespace plus untouched trailing argv so owner
parsers keep their defaults and pass-through options.
"""

from __future__ import annotations

import argparse
from collections.abc import Callable, Sequence
from dataclasses import replace


from harness.common.models import HarnessModel, HarnessRecord, dataclass
from harness.common.logging import LOG, add_logging_arguments

try:
    from pydantic import BaseModel, ConfigDict, Field

    _PYDANTIC = True
except ModuleNotFoundError:  # pragma: no cover - python -S agent bootstrap
    BaseModel = None  # type: ignore[assignment]
    ConfigDict = None  # type: ignore[assignment]
    Field = None  # type: ignore[assignment]
    _PYDANTIC = False

Handler = Callable[[argparse.Namespace, list[str]], int]
Configurer = Callable[[argparse.ArgumentParser], None]


@dataclass(frozen=True)
class CommandNode(HarnessRecord):
    """One node in the recursive harness command tree."""

    name: str
    help: str
    handler: Handler | None = None
    configure_parser: Configurer | None = None
    add_help: bool = True
    children: tuple["CommandNode", ...] = ()


class CommandParser(argparse.ArgumentParser):
    """Argparse parser with harness-style unknown domain/action diagnostics."""

    def error(self, message: str) -> None:
        import re

        match = re.search(r"invalid choice: '([^']+)'", message)
        if match:
            choice = match.group(1)
            if self.prog == "bin/harness":
                message = f"bin/harness: unknown domain: {choice}"
            else:
                message = f"{self.prog}: unknown action: {choice}"
        super().error(message)


def add_command_nodes(
    parser: argparse.ArgumentParser, nodes: Sequence[CommandNode]
) -> None:
    """Add command nodes recursively to an argument parser."""
    if not nodes:
        return
    subparsers = parser.add_subparsers(dest=f"subcommand_{id(parser)}")
    for node in nodes:
        child_parser = subparsers.add_parser(
            node.name,
            help=node.help,
            description=node.help,
            add_help=node.add_help,
        )
        if node.configure_parser is not None:
            node.configure_parser(child_parser)
        if node.handler is not None:
            child_parser.set_defaults(_handler=node.handler)
        add_command_nodes(child_parser, node.children)


class CommandRegistry(HarnessModel if _PYDANTIC else object):
    """Pydantic command registry with a ``@registry.command`` decorator."""

    if _PYDANTIC:
        model_config = ConfigDict(arbitrary_types_allowed=True)

        prog: str
        description: str | None = None
        epilog: str | None = None
        usage: str | None = None
        nodes: list[CommandNode] = Field(default_factory=list)
        root_handler: Handler | None = None
        root_configurer: Configurer | None = None
    else:
        prog: str
        description: str | None
        epilog: str | None
        usage: str | None
        nodes: list[CommandNode]
        root_handler: Handler | None
        root_configurer: Configurer | None

        def __init__(
            self,
            prog: str,
            description: str | None = None,
            epilog: str | None = None,
            usage: str | None = None,
            nodes: tuple = (),
            root_handler: Handler | None = None,
            root_configurer: Configurer | None = None,
        ) -> None:
            self.prog = prog
            self.description = description
            self.epilog = epilog
            self.usage = usage
            self.nodes = list(nodes)
            self.root_handler = root_handler
            self.root_configurer = root_configurer

    def node(self, node: CommandNode) -> CommandNode:
        """Register or replace one command node at the root."""
        for index, current in enumerate(self.nodes):
            if current.name == node.name:
                self.nodes[index] = node
                return node
        self.nodes.append(node)
        return node

    def add_child(self, parent: str, child: CommandNode) -> None:
        for index, current in enumerate(self.nodes):
            if current.name != parent:
                continue
            children = list(current.children)
            for child_index, existing in enumerate(children):
                if existing.name == child.name:
                    children[child_index] = child
                    break
            else:
                children.append(child)
            self.nodes[index] = replace(current, children=tuple(children))
            return
        raise KeyError(f"unknown command parent: {parent}")

    def command(
        self,
        name: str,
        *,
        help: str,
        parent: str | None = None,
        configure_parser: Configurer | None = None,
        add_help: bool = False,
    ) -> Callable[[Handler], Handler]:
        """Decorate and register a command handler in this registry."""

        def register(handler: Handler) -> Handler:
            node = CommandNode(
                name=name,
                help=help,
                handler=handler,
                configure_parser=configure_parser,
                add_help=add_help,
            )
            if parent is None:
                self.node(node)
            else:
                self.add_child(parent, node)
            return handler

        return register

    def build_parser(self) -> argparse.ArgumentParser:
        """Build the root argparse parser for all registered nodes."""
        parser = CommandParser(
            prog=self.prog,
            description=self.description,
            epilog=self.epilog,
            usage=self.usage,
        )
        add_logging_arguments(parser)
        if self.root_configurer is not None:
            self.root_configurer(parser)
        if self.root_handler is not None:
            parser.set_defaults(_handler=self.root_handler)
        add_command_nodes(parser, tuple(self.nodes))
        return parser

    def dispatch(self, argv: list[str] | None = None) -> int:
        """Parse and dispatch one invocation through the command tree."""
        return dispatch_parser(self.build_parser(), argv)


def dispatch_parser(
    parser: argparse.ArgumentParser, argv: list[str] | None = None
) -> int:
    """Parse argv into a command node and run its handler with extra args."""
    args, extra_args = parser.parse_known_args(argv)
    LOG.configure_from_args(args)
    handler = getattr(args, "_handler", None)
    if handler is None:
        parser.print_help()
        return 0
    try:
        return handler(args, list(extra_args))
    except KeyboardInterrupt:
        return 130


__all__ = [
    "CommandNode",
    "CommandParser",
    "CommandRegistry",
    "add_command_nodes",
    "dispatch_parser",
]
