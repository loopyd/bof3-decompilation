"""Introspect owner parsers for JSON field documentation and batch argv."""

from __future__ import annotations

import argparse
import importlib
import json

_SKIP_DEST = {"help", "example", "root"}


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
        return module.build_parser()
    if hasattr(module, "build_parser") and action.kind in {"label", "passthrough"}:
        return module.build_parser()
    return None


def _actions(parser: argparse.ArgumentParser):
    for action in parser._actions:
        if isinstance(action, argparse._SubParsersAction):
            continue
        if action.dest in _SKIP_DEST or action.option_strings[:1] == ["-h"]:
            continue
        yield action


def field_names(parser: argparse.ArgumentParser | None) -> list[str]:
    if parser is None:
        return []
    names = [action.dest for action in _actions(parser)]
    for action in parser._actions:
        if isinstance(action, argparse._SubParsersAction):
            for subparser in action.choices.values():
                for name in field_names(subparser):
                    if name not in names:
                        names.append(name)
    return names


def _sample(action) -> str:
    choices = getattr(action, "choices", None)
    if choices:
        return str(list(choices)[0])
    name = action.dest
    preferred = {
        "target": "exe/logo",
        "source": "exe/logo",
        "selector": "exe/logo@0xADDRESS",
        "function": "exe/logo@0xADDRESS",
        "old": "old_name",
        "new": "new_name",
        "path": "out/example",
        "output": "out/example",
        "output_dir": "out/example",
        "root": ".",
        "candidate": "out/candidate.c",
    }
    if name in preferred:
        return preferred[name]
    if action.nargs == 0:
        return "true"
    if action.type is int:
        return "1"
    return "value"


def example_fields(parser: argparse.ArgumentParser | None) -> dict[str, str]:
    if parser is None:
        return {}
    actions = list(_actions(parser))
    required = [
        action
        for action in actions
        if action.option_strings
        and action.required
        or not action.option_strings
        and action.nargs not in ("?", "*")
    ]
    selected = required or actions[:1]
    return {action.dest: _sample(action) for action in selected}


def example_json(node: str, parser: argparse.ArgumentParser | None) -> str:
    return json.dumps([{node: example_fields(parser)}], separators=(",", ":"))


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
    actions = list(parser._actions)
    subparsers = next(
        (a for a in actions if isinstance(a, argparse._SubParsersAction)), None
    )
    if subparsers is not None:
        choice = None
        for key in (subparsers.dest, "command", "subcommand", "action"):
            value = remaining.pop(key, None)
            if value in subparsers.choices:
                choice = str(value)
                break
        if choice is None:
            for value in remaining.values():
                if isinstance(value, str) and value in subparsers.choices:
                    choice = value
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
