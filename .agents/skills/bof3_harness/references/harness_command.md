# harness.command
Purpose: Pydantic command-node/CLI decorator framework ported from easyllama.

- `CommandParser(argparse.ArgumentParser)`: harness-style unknown domain/action diagnostics on invalid choices.
- `CommandNode(name: str, help: str, handler: Callable[[Namespace, list[str]], int]|None=None, configure_parser: Callable[[ArgumentParser], None]|None=None, add_help: bool=True, children: tuple[CommandNode,...]=())` (Pydantic dataclass inheriting HarnessRecord).
- `add_command_nodes(parser, nodes: Sequence[CommandNode]) -> None`: recursive argparse subparsers; sets `_handler` default on each node with handler.
- `CommandRegistry(HarnessModel)`: fields `prog`, `description=None`, `usage=None`, `nodes`, `root_handler=None`, `root_configurer=None`; methods `node(node) -> CommandNode`, `add_child(parent, child) -> None`, `command(name, *, help, parent=None, configure_parser=None, add_help=False) -> decorator`, `build_parser() -> CommandParser`, `dispatch(argv=None) -> int`.
- `dispatch_parser(parser, argv=None) -> int`: `parse_known_args`, configures Logger from args, calls handler(args, extra_args), catches KeyboardInterrupt -> 130; no handler prints help -> 0.
Return contract: handler returns process exit status int; extra_args preserve untouched trailing argv.
