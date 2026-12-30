"""Introspect owner parsers for JSON field documentation and batch argv."""

from __future__ import annotations

import argparse
from functools import cache
import importlib
import json
import math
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


@cache
def _ledger_fields() -> argparse.ArgumentParser:
    from harness.pi.cli import build_parser

    return build_parser()


def parser_for(domain: str, action_name: str | None, action):
    if action.module == "harness.pi.cli" and action.entry == "main":
        return _ledger_fields()
    if action.module == "harness.commands.decomp_status":
        return importlib.import_module("harness.decomp.status_args").status_parser()
    module = importlib.import_module(action.module)
    if action.module == "harness.commands.agent":
        return importlib.import_module("harness.context.cli").build_parser()
    if action.entry == "build_main":
        return module.build_command_parser()
    if action.entry == "driver_main":
        return module.driver_parser()
    if action.kind == "fixed" or action.module in {
        "harness.commands.audio",
        "harness.commands.text",
        "harness.commands.textures",
        "harness.commands.objects",
    }:
        return None
    if action.module == "harness.commands.lift":
        return module.build_parser(action_name)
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


def json_object(value: str) -> dict:
    from harness.common.io import unique_object

    result = json.loads(value, object_pairs_hook=unique_object)
    if not isinstance(result, dict):
        raise argparse.ArgumentTypeError("expected a JSON object")
    return result


def json_array(value: str) -> list:
    from harness.common.io import unique_object

    result = json.loads(value, object_pairs_hook=unique_object)
    if not isinstance(result, list):
        raise argparse.ArgumentTypeError("expected a JSON array")
    return result


def _type_name(action) -> str:
    if (
        isinstance(action, argparse._AppendAction)
        or action.nargs in ("*", "+", argparse.REMAINDER)
        or type(action.nargs) is int
        and action.nargs > 0
    ):
        return "list[str]"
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
    if not action.option_strings and action.nargs not in ("?", "*", argparse.REMAINDER):
        parts.append("required")
    choices = getattr(action, "choices", None)
    if choices and not isinstance(choices, argparse._SubParsersAction):
        values = list(choices)
        parts.append("choices=" + ",".join(str(v) for v in values))
    default = action.default
    if default not in (None, argparse.SUPPRESS) and action.nargs != 0:
        parts.append(f"default={default!r}")
    return ", ".join(parts)


def _field_lines(parser):
    groups = {}
    for action in _actions(parser):
        groups.setdefault(_meta(action), []).append(f"`{action.dest}`")
    return [f"- {', '.join(names)} ({meta})" for meta, names in groups.items()]


def field_lines(parser: argparse.ArgumentParser | None) -> list[str]:
    if parser is None:
        return ["Fields:", "- `arguments` (list[str], forwarded CLI arguments)"]
    lines = ["Fields:", *_field_lines(parser)]
    subparsers = next(
        (a for a in parser._actions if isinstance(a, argparse._SubParsersAction)),
        None,
    )
    if subparsers is not None:
        names = ",".join(subparsers.choices)
        lines.append(f"- `command` (str, required, choices={names})")
        lines.append("Subcommands:")
        for name, subparser in subparsers.choices.items():
            subfields = _field_lines(subparser)
            lines.append(f"- `{name}`:")
            lines.extend(f"  {field}" for field in (subfields or ["- no fields"]))
    return lines


def _sample(action):
    choices = getattr(action, "choices", None)
    if choices:
        return str(list(choices)[0])
    name = action.dest
    if action.nargs == 0:
        return not isinstance(action, argparse._StoreFalseAction)
    if action.type is int:
        return 1
    if action.type is float:
        return 1.0
    preferred = {
        "target": "exe/logo",
        "source": "src/bof3/boot/noopHandler.c"
        if action.type is pathlib.Path
        else "exe/logo@0x801CE758",
        "selector": "exe/logo@0x801CE758",
        "selectors": ["exe/logo@0x801CE758"],
        "function": "exe/logo@0x801CE758",
        "targets": ["exe/logo"],
        "range": "0x758:0x760",
        "variants": ["out/candidate.c"],
        "revision": "HEAD",
        "object": "out/example.o",
        "entry_symbol": "noopHandler",
        "version": "4.7",
        "out": "out/validation.json",
        "request": "out/request.json",
        "diagnosis": "out/diagnosis.json",
        "proposal": "out/proposal.json",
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
    if name.startswith("expected_"):
        return "REPLACE_WITH_VERIFIED_SHA256"
    type_name = getattr(action.type, "__name__", "").lower()
    if "int" in type_name:
        return "1"
    if "float" in type_name:
        return "1.0"
    return name.upper()


def _example_fields(parser: argparse.ArgumentParser) -> dict:
    actions = list(_actions(parser))
    required = [
        action
        for action in actions
        if (action.option_strings and action.required)
        or (not action.option_strings and action.nargs not in ("?", "*"))
    ]
    selected = required or actions[:1]
    result = {
        action.dest: _sample(action)
        for action in selected
        if action.nargs != argparse.REMAINDER
    }
    subparsers = next(
        (a for a in parser._actions if isinstance(a, argparse._SubParsersAction)),
        None,
    )
    if subparsers is not None:
        name = next(
            (
                key
                for key in ("list", "status", "preview", "check")
                if key in subparsers.choices
            ),
            next(iter(subparsers.choices)),
        )
        result = {"command": name, **_example_fields(subparsers.choices[name])}
    return result


def example_json(node: str, parser: argparse.ArgumentParser | None) -> str:
    if parser is None:
        from harness.common.examples import EXAMPLE_ARGUMENTS

        fields = {"arguments": EXAMPLE_ARGUMENTS[node]}
    else:
        from harness.common.examples import EXAMPLE_FIELDS

        fields = (
            EXAMPLE_FIELDS[node] if node in EXAMPLE_FIELDS else _example_fields(parser)
        )
    argv_from_fields(parser, node, fields)
    return json.dumps([{node: fields}], separators=(",", ":"))


def _truth(value) -> bool:
    if isinstance(value, bool):
        return value
    raise ValueError("flag value must be true or false")


def _scalar(value, name: str) -> str:
    if (
        type(value) not in (str, int, float)
        or isinstance(value, float)
        and not math.isfinite(value)
    ):
        raise ValueError(f"{name} requires a finite number or string")
    if isinstance(value, str) and "\x00" in value:
        raise ValueError(f"invalid NUL in {name}")
    return str(value)


def _option(action) -> str:
    longs = [flag for flag in action.option_strings if flag.startswith("--")]
    return longs[0] if longs else action.option_strings[0]


def _field_argv(parser: argparse.ArgumentParser, fields: dict) -> list[str]:
    remaining = dict(fields)
    argv: list[str] = []
    positional: list[str] = []
    subparsers = next(
        (a for a in parser._actions if isinstance(a, argparse._SubParsersAction)), None
    )
    child = None
    if subparsers is not None:
        choice = remaining.pop("command", None)
        if not isinstance(choice, str) or choice not in subparsers.choices:
            raise ValueError(f"command must be one of {', '.join(subparsers.choices)}")
        child = subparsers.choices[choice]
    actions = [
        a
        for a in parser._actions
        if not isinstance(a, argparse._SubParsersAction)
        and a.dest not in {"help", "example", argparse.SUPPRESS}
    ]
    omitted_position = None
    for action in actions:
        key = action.dest
        if key not in remaining:
            if not action.option_strings and omitted_position is None:
                omitted_position = key
            continue
        value = remaining.pop(key)
        if action.type in (json_object, json_array):
            if action.type is json_array and not isinstance(value, list):
                raise ValueError(f"{key} requires an array")
            if action.type is json_object and not isinstance(value, dict):
                raise ValueError(f"{key} requires an object")
            value = json.dumps(value, separators=(",", ":"), allow_nan=False)
        if action.nargs == 0:
            enabled = _truth(value)
            for candidate in actions:
                if (
                    candidate.dest == key
                    and (not isinstance(candidate, argparse._StoreFalseAction))
                    == enabled
                ):
                    argv.append(_option(candidate))
                    break
            continue
        repeated = isinstance(action, argparse._AppendAction)
        multiple = action.nargs in ("*", "+", argparse.REMAINDER) or isinstance(
            action.nargs, int
        )
        if isinstance(value, list) and not (repeated or multiple):
            raise ValueError(f"{key} requires a single value")
        if action.nargs == argparse.REMAINDER and (
            not isinstance(value, list)
            or not all(isinstance(item, str) for item in value)
        ):
            raise ValueError(f"{key} requires a list of string arguments")
        values = [
            _scalar(item, key)
            for item in (value if isinstance(value, list) else [value])
        ]
        if isinstance(action.nargs, int) and len(values) != action.nargs:
            raise ValueError(f"{key} requires {action.nargs} values")
        if action.option_strings:
            flag = _option(action)
            for item in values:
                argv.append(f"{flag}={item}")
        else:
            if values and omitted_position is not None:
                raise ValueError(
                    f"{key} requires preceding positional field {omitted_position}"
                )
            if action.nargs != argparse.REMAINDER and any(
                item.startswith("-")
                and item != "-"
                and not parser._negative_number_matcher.match(item)
                for item in values
            ):
                raise ValueError(f"{key} cannot contain option tokens")
            positional.extend(values)
    argv.extend(positional)
    if child is not None:
        return [*argv, choice, *_field_argv(child, remaining)]
    if remaining:
        raise ValueError(f"unknown field(s): {', '.join(sorted(remaining))}")
    return argv


def argv_from_fields(
    parser: argparse.ArgumentParser | None, node: str, fields: dict
) -> list[str]:
    if parser is not None:
        return _field_argv(parser, fields)
    arguments = fields.get("arguments", [])
    if (
        fields.keys() - {"arguments"}
        or not isinstance(arguments, list)
        or not all(isinstance(item, str) for item in arguments)
    ):
        raise ValueError(f"{node} accepts only arguments: list[str]")
    if "--json" in arguments:
        raise ValueError("output_format_fixed")
    return [_scalar(item, "arguments") for item in arguments]
