"""Canonical ``bin/harness`` domain/action command tree.

Dispatch is owned by the Pydantic ``CommandRegistry`` / ``CommandNode``
framework ported from easyllama: each domain and action is a registered
``CommandNode`` handler, argparse parses the recursive tree, and handlers
forward the untouched trailing argv to owner policy modules.  JSON stdin pipe
control validates one ActionInput request and emits one ActionOutput response.
"""

from __future__ import annotations

import argparse
import contextlib
import json
import os
import sys
import tempfile
from threading import RLock

from .common.command import CommandNode, CommandRegistry
from .common.dispatch import Action, Argv, Domain
from .common.logging import emit_error, emit_text, LOG
from .registry import COMMANDS, DOMAINS, CommandCatalog


def root_help(domains=DOMAINS) -> str:
    lines = [
        "usage: bin/harness <domain> <action> [options]",
        "",
        "domains and actions:",
    ]
    for name, domain in domains.items():
        names = list(domain.actions)
        if domain.passthrough is not None:
            names.append(
                "<args>" if domain.passthrough.kind == "passthrough" else "<selector>"
            )
        lines.append(f"  {name:<10} {' '.join(names)}")
    lines += [
        "",
        "run `bin/harness <domain> --help` for a domain's actions and",
        "`bin/harness <domain> <action> --help` for the owner's options.",
    ]
    return "\n".join(lines)


def domain_help(name: str, domain: Domain) -> str:
    lines = [f"usage: bin/harness {name} <action> [options]", "", f"{domain.help}:", ""]
    for action_name, action in domain.actions.items():
        lines.append(f"  {action_name:<16} {action.help}")
    if domain.passthrough is not None:
        lines.append(f"  {'<native>':<16} {domain.passthrough.help}")
    return "\n".join(lines)


def _action_handler(action: Action, action_name: str):
    def handler(args: argparse.Namespace, extra_args: list[str]) -> int:
        return action.run([action_name, *extra_args])

    return handler


def _domain_handler(name: str, domain: Domain, catalog: CommandCatalog):
    def handler(args: argparse.Namespace, extra_args: list[str]) -> int:
        passthrough = catalog.lookup_passthrough(name)
        rest = list(extra_args)
        if not rest:
            if passthrough is not None:
                return passthrough.run([])
            emit_error(domain_help(name, domain))
            return 2
        if rest[0] in {"-h", "--help"}:
            if passthrough is not None:
                return passthrough.run(["--help"])
            emit_text(domain_help(name, domain))
            return 0
        action = catalog.lookup_action(name, rest[0])
        if action is None:
            if passthrough is not None:
                return passthrough.run(rest)
            emit_error(f"bin/harness {name}: unknown action: {rest[0]}")
            emit_error(domain_help(name, domain))
            return 2
        return action.run(rest)

    return handler


def _root_handler(args: argparse.Namespace, extra_args: list[str]) -> int:
    if extra_args:
        emit_error(f"bin/harness: unknown domain: {extra_args[0]}")
        emit_error(root_help())
        return 2
    emit_text(root_help())
    return 0


def build_registry(domains=DOMAINS) -> CommandRegistry:
    """Build the Pydantic command tree over the harness domain registry."""
    catalog = COMMANDS if domains is DOMAINS else CommandCatalog(domains)
    registry = CommandRegistry(
        prog="bin/harness",
        description="BOF3 reverse-engineering harness",
        usage="bin/harness <domain> <action> [options]",
        epilog=root_help(catalog.domains),
        root_handler=_root_handler,
    )
    for name, domain in domains.items():
        if domain.actions and domain.passthrough is not None:
            # Mixed domain: keep owner pass-through reachable for non-action tokens.
            registry.node(
                CommandNode(
                    name=name,
                    help=domain.help,
                    handler=_domain_handler(name, domain, catalog),
                    add_help=False,
                )
            )
        elif domain.actions:
            registry.node(
                CommandNode(
                    name=name,
                    help=domain.help,
                    handler=_domain_handler(name, domain, catalog),
                    add_help=False,
                )
            )
            for action_name, action in domain.actions.items():
                registry.add_child(
                    name,
                    CommandNode(
                        name=action_name,
                        help=action.help,
                        handler=_action_handler(action, action_name),
                        add_help=False,
                    ),
                )
        elif domain.passthrough is not None:
            passthrough = domain.passthrough

            def handler(
                args: argparse.Namespace,
                extra_args: list[str],
                _passthrough=passthrough,
            ) -> int:
                return _passthrough.run(extra_args)

            registry.node(
                CommandNode(
                    name=name,
                    help=domain.help,
                    handler=handler,
                    add_help=False,
                )
            )
    return registry


def _dispatch(raw: list[str]) -> int:
    parser = build_registry().build_parser()
    args, extra_args = parser.parse_known_args(raw)
    LOG.configure_from_args(args)
    LOG.get("harness.cli").debug("dispatch %s", " ".join(raw))
    handler = getattr(args, "_handler", None)
    if handler is None:
        parser.print_help()
        return 0
    try:
        return handler(args, list(extra_args))
    except KeyboardInterrupt:
        return 130


def _batch_error(detail: str) -> int:
    from harness.common.config import ActionOutput

    output = ActionOutput(
        exit_code=2,
        status="error",
        detail=detail,
        stdout="",
        stderr="",
    )
    sys.stdout.write(json.dumps(output.model_dump(), sort_keys=True) + "\n")
    return 2


class ActionCapture:
    """Capture one action's Python and native output, including subprocesses."""

    @staticmethod
    @contextlib.contextmanager
    def redirect(descriptor: int, stream):
        saved = os.dup(descriptor)
        try:
            os.dup2(stream.fileno(), descriptor)
            try:
                yield
            finally:
                os.dup2(saved, descriptor)
        finally:
            os.close(saved)

    def run(self, argv: list[str]):
        from harness.common.config import ActionOutput

        with (
            tempfile.TemporaryFile(
                mode="w+", encoding="utf-8", errors="replace"
            ) as stdout,
            tempfile.TemporaryFile(
                mode="w+", encoding="utf-8", errors="replace"
            ) as stderr,
        ):
            sys.stdout.flush()
            sys.stderr.flush()
            with (
                self.redirect(1, stdout),
                self.redirect(2, stderr),
                contextlib.redirect_stdout(stdout),
                contextlib.redirect_stderr(stderr),
                LOG.isolated(),
            ):
                try:
                    code = int(_dispatch(argv))
                except KeyboardInterrupt:
                    code = 130
                except SystemExit as error:
                    code = int(error.code) if isinstance(error.code, int) else 2
                except Exception as error:
                    code = 2
                    stderr.write(f"error: {error}\n")
            stdout.seek(0)
            stderr.seek(0)
            return ActionOutput(
                exit_code=code,
                status="ok" if code == 0 else "error",
                stdout=stdout.read(),
                stderr=stderr.read(),
            )


_DISPATCH_LOCK = RLock()


def _run_json_pipe(payload: str) -> int:
    from harness.common import fields as common_fields

    try:
        if not payload.strip():
            raise ValueError("empty JSON stdin request")
        request = json.loads(payload)
    except Exception as error:
        return _batch_error(str(error))
    if not isinstance(request, list) or not request:
        return _batch_error("batch request must be a non-empty JSON array")
    entries = []
    for item in request:
        if not isinstance(item, dict) or len(item) != 1:
            return _batch_error("each batch entry must be a single-key object")
        node, values = next(iter(item.items()))
        if not isinstance(node, str) or not isinstance(values, dict):
            return _batch_error("batch entry must map a node string to a field object")
        if not all(isinstance(key, str) for key in values):
            return _batch_error("batch field names must be strings")
        try:
            domain_name, action_name, action = COMMANDS.resolve(node.split())
        except ValueError as error:
            return _batch_error(str(error))
        parser = common_fields.parser_for(domain_name, action_name, action)
        try:
            argv = common_fields.argv_from_fields(parser, node, values)
        except (TypeError, ValueError) as error:
            return _batch_error(f"{node}: {error}")
        entries.append(([domain_name] + ([action_name] if action_name else []), argv))
    outputs = []
    overall = 0
    capture = ActionCapture()
    for words, argv in entries:
        output = capture.run([*words, *argv])
        outputs.append(output)
        if output.exit_code and overall == 0:
            overall = output.exit_code
    sys.stdout.write(
        json.dumps([output.model_dump() for output in outputs], sort_keys=True) + "\n"
    )
    return overall


def main(argv: Argv | None = None) -> int:
    with _DISPATCH_LOCK:
        return _invoke(argv)


def _invoke(argv: Argv | None) -> int:
    raw = sys.argv[1:] if argv is None else list(argv)
    explicit_pipe = "--json-stdin" in raw
    if explicit_pipe:
        raw = [word for word in raw if word != "--json-stdin"]
    if explicit_pipe or (not raw and not sys.stdin.isatty()):
        payload = sys.stdin.read()
        if explicit_pipe or payload.strip():
            return _run_json_pipe(payload)
    return _dispatch(raw)


if __name__ == "__main__":
    raise SystemExit(main())
