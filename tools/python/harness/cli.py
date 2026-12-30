"""Canonical ``bin/harness`` domain/action command tree.

Dispatch is owned by the Pydantic ``CommandRegistry`` / ``CommandNode``
framework ported from easyllama: each domain and action is a registered
``CommandNode`` handler, argparse parses the recursive tree, and handlers
forward the untouched trailing argv to owner policy modules.  JSON stdin pipe
control validates ordered requests and emits one ActionOutput per dispatched item.
"""

from __future__ import annotations

import argparse
import contextlib
import json
import math
import os
import sys
import tempfile
from threading import RLock
from time import perf_counter_ns
from typing import TYPE_CHECKING

from . import _STARTED
from .common import profiling

from .common.dispatch import Action, Argv, Domain
from .common.logging import collect_results, emit_error, emit_json, LOG
from .common.process import ProcessCleanupError
from .registry import COMMANDS, DOMAINS, CommandCatalog

if TYPE_CHECKING:
    from .common.command import CommandRegistry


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
            emit_json(
                {"domain": name, "actions": sorted(domain.actions), "help": domain.help}
            )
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
    emit_json({"domains": sorted(DOMAINS)})
    return 0


def build_registry(domains=DOMAINS) -> CommandRegistry:
    """Build the Pydantic command tree over the harness domain registry."""
    from .common.command import CommandNode, CommandRegistry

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
        error={"code": "invalid_request", "message": detail[:480]},
    )
    sys.stdout.write(output.model_dump_json(exclude_none=True, exclude={"logs"}) + "\n")
    return 2


def _records(text, level):
    from harness.common.io import unique_object

    if not text.strip():
        return []
    decoder = json.JSONDecoder(
        object_pairs_hook=unique_object,
        parse_constant=_finite_float,
        parse_float=_finite_float,
    )
    rows = []
    offset = 0
    while offset < len(text):
        if text[offset].isspace():
            offset += 1
            continue
        try:
            row, end = decoder.raw_decode(text, offset)
            if not isinstance(row, (dict, list)):
                row = {"value": row}
        except json.JSONDecodeError:
            end = text.find("\n", offset)
            if end < 0:
                end = len(text)
            row = {"level": level, "message": text[offset:end][:512]}
        rows.append(row)
        offset = end
    return rows


def _finite_float(token: str) -> float:
    value = float(token)
    if not math.isfinite(value):
        raise ValueError("Out of range float values are not JSON compliant")
    return value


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

    def run(self, action: Action | None, argv: list[str]):
        from harness.common.config import ActionOutput

        detail = None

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
                collect_results(stdout) as results,
                LOG.isolated(),
            ):
                try:
                    LOG.configure()
                    code = int(
                        action.run(argv) if action is not None else _dispatch(argv)
                    )
                except KeyboardInterrupt:
                    code = 130
                    detail = "interrupted"
                except ProcessCleanupError as error:
                    code = 2
                    detail = "process cleanup unconfirmed"
                    stderr.write(f"error: {error}\n")
                except SystemExit as error:
                    code = 0 if error.code is None else error.code
                    if not isinstance(code, int):
                        stderr.write(f"{code}\n")
                        code = 2
                except Exception as error:
                    code = 2
                    stderr.write(f"error: {error}\n")
            stdout.seek(0)
            stderr.seek(0)
            raw = stdout.read()
            if profiling.active:
                profiling.active.add("stdout_bytes", len(raw.encode("utf-8")))
            try:
                rows = (
                    [{"help": raw.strip().splitlines()}]
                    if not code
                    and ("--help" in argv or "-h" in argv)
                    and raw.lstrip().startswith("usage:")
                    else _records(raw, "info")
                )
                logs = _records(stderr.read(), "error")
            except (ValueError, RecursionError) as error:
                return ActionOutput(
                    exit_code=code or 2,
                    status="error",
                    error={"code": "invalid_output", "message": str(error)[:240]},
                )
            for row in rows:
                if isinstance(row, dict) and (
                    "level" in row and "message" in row or row.get("event") == "status"
                ):
                    logs.append(row)
                else:
                    results.append(row)
            logs = [
                entry if isinstance(entry, dict) else {"events": entry}
                for entry in logs
            ]
            result = results[0] if len(results) == 1 else results or {}
            error = None
            if code:
                message = detail or next(
                    (
                        log.get("message")
                        for log in reversed(logs)
                        if log.get("level") == "error"
                    ),
                    None,
                )
                error = {
                    "code": "cleanup_unconfirmed"
                    if detail == "process cleanup unconfirmed"
                    else "interrupted"
                    if code == 130
                    else "nonmatch"
                    if code == 1
                    and isinstance(result, dict)
                    and result.get("passed") is False
                    else "action_failed"
                }
                if message:
                    error["message"] = str(message)[:512]
                    logs = [log for log in logs if log.get("message") != message]
            return ActionOutput(
                exit_code=128 - code if code < 0 else code,
                status="ok" if not code else "error",
                result=result,
                error=error,
                logs=logs,
            )


_DISPATCH_LOCK = RLock()


def _run_json_pipe(payload: str, profile: profiling.BatchProfile | None = None) -> int:
    validating = perf_counter_ns()
    from harness.common import fields as common_fields
    from harness.common.config import ActionBatch, ActionOutput
    from harness.common.io import unique_object

    try:
        if not payload.strip():
            raise ValueError("empty JSON stdin request")
        document = json.loads(
            payload,
            object_pairs_hook=unique_object,
            parse_float=_finite_float,
            parse_constant=_finite_float,
        )
        single = isinstance(document, dict)
        request = ActionBatch.model_validate([document] if single else document)
    except (ValueError, RecursionError) as error:
        from pydantic import ValidationError

        if isinstance(error, ValidationError):
            issue = error.errors(include_url=False, include_input=False)[0]
            return _batch_error(f"{'.'.join(map(str, issue['loc']))}: {issue['msg']}")
        return _batch_error(str(error))
    entries = []
    parsers = {}
    for item in request.root:
        node, values = next(iter(item.root.items()))
        try:
            if node not in parsers:
                domain, name, action = COMMANDS.resolve(node.split())
                parsers[node] = (
                    name,
                    action,
                    common_fields.parser_for(domain, name, action),
                )
            name, action, parser = parsers[node]
            argv = common_fields.argv_from_fields(parser, node, values)
        except (ImportError, OSError, RuntimeError, TypeError, ValueError) as error:
            return _batch_error(f"{node}: {error}")
        entries.append((node, action, [name, *argv] if name else argv))
    if profile:
        profile.work.elapsed("validation_ns", validating)
    outputs = []
    overall = 0
    capture = ActionCapture()
    stopped = None
    for node, action, argv in entries:
        if stopped is not None:
            output = ActionOutput(
                exit_code=stopped.exit_code,
                status="error",
                error={
                    "code": "skipped",
                    "message": "interrupted"
                    if stopped.exit_code == 130
                    else "cleanup_unconfirmed",
                },
            )
        else:
            with profile.action(node) if profile else contextlib.nullcontext() as work:
                output = capture.run(action, argv)
                if work:
                    work.add("exit_code", output.exit_code)
            if output.exit_code == 130 or (
                output.error and output.error.code == "cleanup_unconfirmed"
            ):
                stopped = output
        outputs.append(output.compact())
        if output.exit_code and overall == 0:
            overall = output.exit_code
    serializing = perf_counter_ns()
    response = (
        json.dumps(
            outputs[0] if single else outputs,
            separators=(",", ":"),
            ensure_ascii=False,
            allow_nan=False,
        )
        + "\n"
    )
    if profile:
        profile.work.elapsed("serialization_ns", serializing)
        profile.work.add("output_bytes", len(response))
        profile.work.add("skipped", len(entries) - len(profile.actions))
    sys.stdout.write(response)
    return overall


def main(argv: Argv | None = None) -> int:
    with _DISPATCH_LOCK:
        return _invoke(argv)


def _invoke(argv: Argv | None) -> int:
    started = perf_counter_ns()
    raw = sys.argv[1:] if argv is None else list(argv)
    explicit_pipe = raw[:1] == ["--json-stdin"]
    if explicit_pipe and len(raw) != 1:
        return _batch_error("--json-stdin cannot be combined with command arguments")
    if explicit_pipe or (not raw and not sys.stdin.isatty()):
        payload = sys.stdin.read()
        if explicit_pipe or payload.strip():
            with profiling.batch(
                _STARTED if __name__ == "__main__" else started
            ) as profile:
                result = _run_json_pipe(payload, profile)
                if profile:
                    profile.exit_code = result
                return result
    if "--json" in raw or "--decode-json" in raw:
        return _batch_error("output_format_fixed")
    output = ActionCapture().run(None, raw)
    sys.stdout.write(
        json.dumps(
            output.compact(), separators=(",", ":"), ensure_ascii=False, allow_nan=False
        )
        + "\n"
    )
    return output.exit_code


if __name__ == "__main__":
    raise SystemExit(main())
