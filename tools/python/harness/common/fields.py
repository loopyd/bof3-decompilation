"""Introspect owner parsers for JSON field documentation and batch argv."""

from __future__ import annotations

import argparse
import importlib
import json
import pathlib

_SKIP_DEST = {"help", "example", "root"}


def _narrow(parser, action_name: str | None, action):
    if action_name is None or action.kind not in {"passthrough", "label"}:
        return parser
    subparsers = next(
        (
            item
            for item in parser._actions
            if isinstance(item, argparse._SubParsersAction)
        ),
        None,
    )
    if subparsers is not None and action_name in subparsers.choices:
        return subparsers.choices[action_name]
    return parser


def parser_for(domain: str, action_name: str | None, action):
    module = importlib.import_module(action.module)
    if action.module == "harness.commands.agent":
        return importlib.import_module("harness.commands.agent_context").build_parser()
    if action.module == "harness.commands.audio":
        if action.entry == "build_main":
            return module.build_command_parser()
        if action.entry == "package_main":
            return module.package_parser()
    if action.module == "harness.commands.lift":
        return module.build_parser(action_name)
    if action.module == "harness.commands.text":
        return None
    if action.module in {"harness.emi.archive", "harness.media.disc"}:
        return None
    if hasattr(module, "build_parser") and action.entry == "main":
        return _narrow(module.build_parser(), action_name, action)
    if hasattr(module, "build_parser") and action.kind in {"label", "passthrough"}:
        return _narrow(module.build_parser(), action_name, action)
    return None


def _actions(parser: argparse.ArgumentParser):
    for action in parser._actions:
        if isinstance(action, argparse._SubParsersAction):
            continue
        if action.dest in _SKIP_DEST or action.option_strings[:1] == ["-h"]:
            continue
        yield action


def _type_name(action) -> str:
    if action.nargs == 0:
        return "flag"
    tp = action.type
    if tp is int:
        return "int"
    if tp is float:
        return "float"
    if tp is not None and tp is not str:
        return getattr(tp, "__name__", "str")
    return "str"


def _meta(action) -> str:
    parts = [_type_name(action)]
    if action.option_strings and action.required:
        parts.append("required")
    if not action.option_strings and action.nargs not in ("?", "*"):
        parts.append("required")
    choices = getattr(action, "choices", None)
    if choices and not isinstance(choices, argparse._SubParsersAction):
        values = list(choices)
        parts.append("choices=" + ",".join(str(v) for v in values))
    default = action.default
    if default not in (None, argparse.SUPPRESS) and action.nargs != 0:
        parts.append(f"default={default!r}")
    return ", ".join(parts)


def _field_line(action) -> str:
    return f"- `{action.dest}` ({_meta(action)})"


def field_lines(parser: argparse.ArgumentParser | None) -> list[str]:
    if parser is None:
        return ["Fields:", "- `arguments` (list[str], forwarded CLI arguments)"]
    lines = ["Fields:"]
    for action in _actions(parser):
        lines.append(_field_line(action))
    subparsers = next(
        (a for a in parser._actions if isinstance(a, argparse._SubParsersAction)),
        None,
    )
    if subparsers is not None:
        names = ",".join(subparsers.choices)
        lines.append(f"- `command` (str, required, choices={names})")
        lines.append("Subcommands:")
        for name, subparser in subparsers.choices.items():
            subfields = [_field_line(action) for action in _actions(subparser)]
            lines.append(f"- `{name}`:")
            lines.extend(f"  {field}" for field in (subfields or ["- no fields"]))
    return lines


def _sample(action) -> str:
    choices = getattr(action, "choices", None)
    if choices:
        return str(list(choices)[0])
    name = action.dest
    preferred = {
        "target": "exe/logo",
        "source": "CMakeLists.txt" if action.type is pathlib.Path else "exe/logo",
        "selector": "exe/logo@0xADDRESS",
        "function": "exe/logo@0xADDRESS",
        "old": "old_name",
        "new": "new_name",
        "path": "out/example",
        "output": "out/text-export",
        "output_dir": "out/example",
        "root": "out/extracted",
        "candidate": "out/candidate.c",
        "entry": "BIN/BATTLE/BATL_END.EMI#0",
        "archive": "archive.EMI",
        "address": "0x80010000",
        "length": "8",
        "offset": "0",
        "limit": "1",
        "jobs": "1",
    }
    if name in preferred:
        return preferred[name]
    if action.nargs == 0:
        return "true"
    if action.type is int:
        return "1"
    if action.type is float:
        return "1.0"
    type_name = getattr(action.type, "__name__", "").lower()
    if "int" in type_name:
        return "1"
    if "float" in type_name:
        return "1.0"
    return "value"


def _example_fields(parser: argparse.ArgumentParser) -> dict[str, str]:
    actions = list(_actions(parser))
    required = [
        action
        for action in actions
        if (action.option_strings and action.required)
        or (not action.option_strings and action.nargs not in ("?", "*"))
    ]
    selected = required or actions[:1]
    result = {action.dest: _sample(action) for action in selected}
    subparsers = next(
        (a for a in parser._actions if isinstance(a, argparse._SubParsersAction)),
        None,
    )
    if subparsers is not None:
        name = next(iter(subparsers.choices))
        result = {"command": name, **_example_fields(subparsers.choices[name])}
    return result


def example_json(node: str, parser: argparse.ArgumentParser | None) -> str:
    if parser is None:
        from harness.commands.fallback_examples import EXAMPLE_ARGUMENTS

        args = list(EXAMPLE_ARGUMENTS.get(node, [])) or ["--help"]
        fields = {"arguments": args}
    else:
        fields = _example_fields(parser)
    return json.dumps([{node: fields}], separators=(",", ":"))


def _truth(value) -> bool:
    if isinstance(value, str):
        return value.strip().lower() not in {"false", "0", "no", "off", ""}
    return bool(value)


def _option(action) -> str:
    longs = [flag for flag in action.option_strings if flag.startswith("--")]
    return longs[0] if longs else action.option_strings[0]


def _field_argv(parser: argparse.ArgumentParser, fields: dict) -> list[str]:
    remaining = dict(fields)
    argv: list[str] = []
    subparsers = next(
        (a for a in parser._actions if isinstance(a, argparse._SubParsersAction)),
        None,
    )
    if subparsers is not None:
        choice = None
        for key in (subparsers.dest, "command", "subcommand", "action"):
            value = remaining.pop(key, None)
            if value in subparsers.choices:
                choice = str(value)
                break
        if choice is not None:
            argv.append(choice)
            return argv + _field_argv(subparsers.choices[choice], remaining)
    by_dest = {action.dest: action for action in _actions(parser)}
    positionals = []
    for key, value in remaining.items():
        action = by_dest.get(key)
        if action is not None and action.option_strings:
            flag = _option(action)
            if action.nargs == 0 or isinstance(
                action, (argparse._StoreTrueAction, argparse._StoreFalseAction)
            ):
                const = getattr(action, "const", True)
                if _truth(value) == bool(const):
                    argv.append(flag)
            elif isinstance(value, list):
                if action.__class__.__name__ == "_AppendAction":
                    for item in value:
                        argv.extend([flag, str(item)])
                else:
                    argv.append(flag)
                    argv.extend(str(item) for item in value)
            else:
                argv.extend([flag, str(value)])
        elif action is not None:
            positionals.append((action, value))
        else:
            flag = "--" + key.replace("_", "-")
            if isinstance(value, bool) or (
                isinstance(value, str) and value.lower() in {"true", "false"}
            ):
                if _truth(value):
                    argv.append(flag)
            elif isinstance(value, list):
                for item in value:
                    argv.extend([flag, str(item)])
            elif value is not None:
                argv.extend([flag, str(value)])
    for action, value in positionals:
        if isinstance(value, list):
            argv.extend(str(item) for item in value)
        else:
            argv.append(str(value))
    return argv


def argv_from_fields(
    parser: argparse.ArgumentParser | None, node: str, fields: dict
) -> list[str]:
    if parser is not None:
        return _field_argv(parser, fields)
    argv = []
    for key, value in fields.items():
        if key == "arguments" and isinstance(value, list):
            argv.extend(str(item) for item in value)
            continue
        flag = "--" + key.replace("_", "-")
        if isinstance(value, bool) or (
            isinstance(value, str) and value.lower() in {"true", "false"}
        ):
            if _truth(value):
                argv.append(flag)
        elif isinstance(value, list):
            for item in value:
                argv.extend([flag, str(item)])
        elif value is not None:
            argv.extend([flag, str(value)])
    return argv
