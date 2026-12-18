"""Generate and check the bof3-harness skill from live registry metadata."""

from __future__ import annotations

import argparse
import importlib
import json
import pathlib
import shlex
import types
import typing

from harness.common.cli import add_example_argument, run_main
from harness.common.io import repository_root
from harness.common.logging import emit_error, emit_text

_FRONTMATTER = """---
name: bof3-harness
description: Operate the BOF3 Python harness through active registry domain/action nodes and ActionInput/ActionOutput JSON control. Use when a skill or task needs harness CLI/JSON invocation, node parameters, module behavior, cache, logging, or registry routing.
metadata:
  compatibility: "Codex and Pi; BOF3 repository harness; Python 3.10+"
  author: BOF3
  version: "1.0.0"
  invocation: "$bof3-harness"
  platform: BOF3
---
"""


def _type_name(tp) -> str:
    if tp is None or tp is str:
        return "str"
    if tp is int:
        return "int"
    if tp is float:
        return "float"
    if tp is pathlib.Path:
        return "Path"
    return getattr(tp, "__name__", "value")


def _default(value) -> str:
    if value is None or value is argparse.SUPPRESS:
        return ""
    if isinstance(value, str):
        return f" default={json.dumps(value)}"
    if isinstance(value, (list, tuple)):
        return f" default={json.dumps(list(value))}"
    return f" default={value!r}"


def _choices(action, fixed: str | None = None) -> str:
    if fixed is not None:
        return f" fixed={fixed}"
    choices = getattr(action, "choices", None)
    if choices is None:
        return ""
    values = list(choices)
    if len(values) > 24:
        return f" choices={len(values)} values"
    return " choices=" + ",".join(str(value) for value in values)


def _entries(parser: argparse.ArgumentParser) -> tuple[list[str], list]:
    lines: list[str] = []
    subcommands: list = []
    for action in parser._actions:
        if isinstance(action, argparse._SubParsersAction):
            subcommands = list(action.choices.items())
            continue
        if action.dest in {"help", "example", "root"} or action.option_strings[:1] == [
            "-h"
        ]:
            continue
        if action.option_strings:
            flags = "/".join(action.option_strings)
            kind = "flag" if action.nargs == 0 else _type_name(action.type)
            required = " required" if action.required else ""
            line = f"- `{flags}` -> `{action.dest}` ({kind}{required}{_choices(action)}{_default(action.default)})"
            if action.help and action.help != "==SUPPRESS==":
                line += f" - {action.help}"
            lines.append(line)
        else:
            required = "required" if action.nargs not in ("?", "*") else "optional"
            line = f"- `{action.dest}` (positional {required}{_choices(action)}{_default(action.default)})"
            if action.help:
                line += f" - {action.help}"
            lines.append(line)
    return lines, subcommands


def _parser_fields(parser: argparse.ArgumentParser) -> list[str]:
    lines, subcommands = _entries(parser)
    result: list[str] = ["Fields:", *lines]
    if subcommands:
        result.append("Subcommands:")
        for name, subparser in subcommands:
            sub_lines, nested = _entries(subparser)
            detail = "; ".join(
                line.lstrip("- ").split(" - ")[0] for line in sub_lines[:12]
            )
            if len(sub_lines) > 12:
                detail += f"; +{len(sub_lines) - 12} more"
            if nested:
                detail += " subcommands=" + ",".join(child for child, _ in nested)
            result.append(f"- `{name}`: {detail or 'no options'}")
    return result


def _parser_for(domain: str, action_name: str | None, action):
    module = importlib.import_module(action.module)
    if action.module == "harness.commands.lift":
        return module.build_parser(action_name)
    if action.module == "harness.commands.text":
        return None
    if action.module in {"harness.emi.archive", "harness.media.disc"}:
        return None
    if action.module == "harness.commands.agent":
        return importlib.import_module("harness.commands.agent_context").build_parser()
    if action.module == "harness.commands.audio":
        if action.entry == "build_main":
            return module.build_command_parser()
        if action.entry == "package_main":
            return module.package_parser()
    if hasattr(module, "build_parser") and action.entry == "main":
        return module.build_parser()
    if hasattr(module, "build_parser") and action.kind in {"label", "passthrough"}:
        return module.build_parser()
    return None


def _fallback_help(action_name: str | None, action) -> str | None:
    if action.module == "harness.commands.text":
        from harness.commands.text_help import HELP_BY_ACTION

        return HELP_BY_ACTION[action_name or ""]
    module = importlib.import_module(action.module)
    value = getattr(module, "HELP", None)
    return value if isinstance(value, str) else None


def _type_text(annotation) -> str:
    if annotation is typing.Any or annotation is None:
        return "Any"
    if isinstance(annotation, types.UnionType):
        return " | ".join(_type_text(item) for item in annotation.__args__)
    origin = typing.get_origin(annotation)
    if origin is list:
        args = typing.get_args(annotation)
        return f"list[{_type_text(args[0]) if args else 'Any'}]"
    if origin is dict:
        args = typing.get_args(annotation)
        return f"dict[{_type_text(args[0]) if args else 'Any'}, {_type_text(args[1]) if len(args) > 1 else 'Any'}]"
    if isinstance(annotation, type):
        return annotation.__name__
    return str(annotation).replace("typing.", "")


def _default_text(field) -> str:
    if field.is_required():
        return ""
    if field.default_factory is not None:
        value = field.default_factory()
    else:
        value = field.default
    if isinstance(value, str):
        return f" = {json.dumps(value)}"
    return f" = {value!r}"


def _model_field_lines(model) -> list[str]:
    return [
        f"  - `{name}: {_type_text(field.annotation)}{_default_text(field)}`"
        for name, field in model.model_fields.items()
    ]


def _contract_lines() -> list[str]:
    from harness.common.config import ActionInput, ActionOutput

    return [
        "- `ActionInput` (`harness.common.config.ActionInput`, Pydantic v2): parser-defined extras from node `Fields` are allowed.",
        *_model_field_lines(ActionInput),
        "- `ActionOutput` (`harness.common.config.ActionOutput`, frozen Pydantic v2):",
        *_model_field_lines(ActionOutput),
    ]


def _node(domain: str, action_name: str | None, action, level: int) -> str:
    heading = action_name or domain
    parser = _parser_for(domain, action_name, action)
    help_text = None if parser is not None else _fallback_help(action_name, action)
    fields = (
        _parser_fields(parser)
        if parser is not None
        else ["Fields:", "- forwarded arguments."]
    )
    example = action.example or "bin/harness " + (
        f"{domain} {action_name}" if action_name else domain
    )
    words = shlex.split(example)
    if words[:1] == ["bin/harness"]:
        words = words[1:]
    lines: list[str] = []
    if action_name is not None:
        lines.extend([f"{'#' * level} {heading}", ""])
    lines.extend(
        [
            action.help.rstrip(".") + ".",
            "",
            f"Owner: `{action.module}` entry `{action.entry}` kind `{action.kind}`"
            + (f" name `{action.name}`" if action.name else "")
            + ".",
            "",
            "Usage:",
            "```text",
            parser.format_usage().strip()
            if parser is not None
            else (help_text or example).strip(),
            "```",
            "",
            *fields,
            "",
            "Request:",
            "",
            "```json",
            json.dumps({"argv": words}, separators=(",", ":")),
            "```",
        ]
    )
    return "\n".join(lines)


def _render(root: pathlib.Path) -> dict[pathlib.Path, str]:
    from harness.registry import DOMAINS

    skill_root = root / ".agents" / "skills" / "bof3-harness"
    references = skill_root / "references"
    nodes: list[tuple[str, str | None, object]] = []
    for domain, spec in DOMAINS.items():
        if spec.passthrough is not None:
            nodes.append((domain, None, spec.passthrough))
        for name, action in spec.actions.items():
            nodes.append((domain, name, action))
    by_domain: dict[str, list[tuple[str | None, object]]] = {}
    for domain, action_name, action in nodes:
        by_domain.setdefault(domain, []).append((action_name, action))
    expected: dict[pathlib.Path, str] = {}
    for domain in sorted(by_domain):
        entries = by_domain[domain]
        chunks = [
            f"# {domain}",
            "",
            "Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).",
            "",
        ]
        passthrough = next((entry for entry in entries if entry[0] is None), None)
        actions = [(name, action) for name, action in entries if name is not None]
        if passthrough is not None:
            chunks.append(_node(domain, None, passthrough[1], 1))
            chunks.append("")
        for action_name, action in actions:
            chunks.append(_node(domain, action_name, action, 2))
            chunks.append("")
        expected[references / f"{domain}.md"] = "\n".join(chunks).rstrip() + "\n"
    table_rows = []
    for domain in sorted(by_domain):
        entries = by_domain[domain]
        names = [name or domain for name, _ in entries]
        links = ", ".join(f"[{name}](references/{domain}.md#{name})" for name in names)
        table_rows.append(f"| `{domain}` | {links} |")
    body = [
        "",
        "# BOF3 harness",
        "",
        "Use this skill for JSON `ActionInput` and `ActionOutput` calls to active harness nodes. Pick the node, open its domain reference section, and send one request.",
        "",
        "## Invocation contract",
        "",
        "- JSON pipe: send one `ActionInput` object to `bin/harness --json-stdin` or stdin; receive one `ActionOutput` object.",
        "- References: one file per active domain in `references/`; link a node as `references/<domain>.md#<action>`.",
        *_contract_lines(),
        '- Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout. Action failures keep nonzero exits and stderr diagnostics.',
        "- Common parser fields: every argparse node supports `-h/--help` and `--example`; nodes whose usage lists `--root` accept it with repo-root default.",
        "- Owner `kind`: `label` runs the handler; `passthrough` forwards action token and remaining args; `fixed` forwards fixed tool `name`. Owner output is captured on stdout/stderr; JSON-pipe handlers leave `result` null.",
        "",
        "## Active registry nodes",
        "",
        "| Domain | Nodes |",
        "| --- | --- |",
        *table_rows,
    ]
    expected[skill_root / "SKILL.md"] = (
        _FRONTMATTER + "\n" + "\n".join(body).lstrip("\n") + "\n"
    )
    return expected


def run(args: argparse.Namespace) -> int:
    root = repository_root()
    expected = _render(root)
    references = root / ".agents" / "skills" / "bof3-harness" / "references"
    if args.check:
        problems: list[str] = []
        actual = {path: path.read_text() for path in references.glob("*.md")}
        for path, content in expected.items():
            if path.suffix != ".md" or path.parent != references:
                continue
            if actual.get(path) != content:
                problems.append(f"stale or missing: {path.relative_to(root)}")
        for path in actual:
            if path not in expected:
                problems.append(f"unexpected: {path.relative_to(root)}")
        for path, content in expected.items():
            if (
                path.parent == references.parent
                and path.name == "SKILL.md"
                and path.read_text() != content
            ):
                problems.append(f"stale: {path.relative_to(root)}")
        if problems:
            for problem in problems:
                emit_error(problem)
            return 1
        emit_text("bof3-harness skill is current")
        return 0
    references.mkdir(parents=True, exist_ok=True)
    wrote = 0
    for path, content in expected.items():
        path.parent.mkdir(parents=True, exist_ok=True)
        if not path.exists() or path.read_text() != content:
            path.write_text(content)
            wrote += 1
    for path in references.glob("*.md"):
        if path not in expected:
            path.unlink()
            wrote += 1
    emit_text(f"generated {len(expected)} bof3-harness files ({wrote} updated)")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness skill generate")
    parser.add_argument(
        "--check", action="store_true", help="fail if generated skill files are stale"
    )
    add_example_argument(parser, "bin/harness skill generate --check")
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
