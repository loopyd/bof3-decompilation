"""Generate and check the bof3-harness skill from live registry metadata."""

from __future__ import annotations

import argparse
import json
import pathlib
import types
import typing

from harness.common import fields as common_fields
from harness.common.cli import run_main
from harness.common.config import ActionInput, ActionOutput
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
    if annotation is type(None):
        return "None"
    if isinstance(annotation, type):
        return annotation.__name__
    return str(annotation).replace("typing.", "")


def _default_text(field) -> str:
    if field.is_required():
        return ""
    value = (
        field.default_factory() if field.default_factory is not None else field.default
    )
    if isinstance(value, str):
        return f" = {json.dumps(value)}"
    return f" = {value!r}"


def _model_field_lines(model) -> list[str]:
    return [
        f"  - `{name}: {_type_text(field.annotation)}{_default_text(field)}`"
        for name, field in model.model_fields.items()
    ]


def _contract_lines() -> list[str]:
    return [
        "- `ActionInput` (`harness.common.config.ActionInput`, Pydantic v2): parser-defined extras from node `Fields` are allowed.",
        *_model_field_lines(ActionInput),
        "- `ActionOutput` (`harness.common.config.ActionOutput`, frozen Pydantic v2):",
        *_model_field_lines(ActionOutput),
    ]


def _node(domain: str, action_name: str | None, action, level: int) -> str:
    heading = action_name or domain
    node = f"{domain} {action_name}" if action_name else domain
    parser = common_fields.parser_for(domain, action_name, action)
    lines: list[str] = []
    if node == "macros":
        from harness.macros.similarity import SIMILARITY_PERCENT

        lines.extend(
            [
                f"Whole-function cutoff: ≥{SIMILARITY_PERCENT}%. Review [selection](../../bof3-macros/references/selection.md) before extraction. Similarity is not native proof.",
                "",
            ]
        )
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
            *common_fields.field_lines(parser),
            "",
            "Request:",
            "",
            "```json",
            common_fields.example_json(node, parser),
            "```",
        ]
    )
    return "\n".join(lines)


def _render(root: pathlib.Path) -> dict[pathlib.Path, str]:
    from harness.registry import DOMAINS

    skill_root = root / ".agents" / "skills" / "bof3-harness"
    references = skill_root / "references"
    nodes = []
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
        if workflow := DOMAINS[domain].workflow:
            chunks.extend([workflow, ""])
        passthrough = next((entry for entry in entries if entry[0] is None), None)
        actions = [(name, action) for name, action in entries if name is not None]
        if passthrough is not None:
            chunks.extend([_node(domain, None, passthrough[1], 1), ""])
        for action_name, action in actions:
            chunks.extend([_node(domain, action_name, action, 2), ""])
        expected[references / f"{domain}.md"] = "\n".join(chunks).rstrip() + "\n"
    rows = []
    for domain in sorted(by_domain):
        entries = by_domain[domain]
        names = [name or domain for name, _ in entries]
        links = ", ".join(f"[{name}](references/{domain}.md#{name})" for name in names)
        rows.append(f"| `{domain}` | {DOMAINS[domain].task_delegation} | {links} |")
    body = [
        "",
        "# BOF3 harness",
        "",
        "Load applicable assigned skills once. Startup is not discovery: run `bin/harness context <role>` once with your own role, no `cd`, redirects or pipes. This is the only argv exception. Stop and report startup failures.",
        "## Invocation contract",
        "After startup use JSON stdin only. No CLI probing, guessed options or repeated discovery. Refill only missing or stale evidence.",
        "Use `domain action` keys (`domain` for passthrough). Pipe one item or batch independent actions:",
        "```sh",
        "printf '%s\\n' '[{\"build prelude\":{\"json\":true}}]' | bin/harness",
        'printf \'%s\\n\' \'[{"skill generate":{"check":true}},{"build prelude":{"json":true}}]\' | bin/harness',
        "```",
        "- Use the linked reference and verified inputs. Examples grant no write or publication authority.",
        "- Search Hindsight before rediscovery. Verify and credit relevant facts. Coordinate durable corrections with the parent; never store secrets.",
        *_contract_lines(),
        "- Invalid request, duplicate keys, unknown nodes or field-shape errors return one error object, exit 2, no execution. Inspect each ordered envelope and stderr.",
        "- Set `decode_json: true` on any node emitting one JSON value. Harness moves valid stdout into `result` even on failure. Check exit status separately. Invalid output keeps stdout and existing failure or returns error 2 after execution. Native flags stay separate.",
        "- First failure sets exit. Interruption or uncertain cleanup stops later items. Never blindly replay. Use `command` for subcommands, `arguments` arrays for opaque tools and booleans for flags.",
        "",
        "## Batched evidence",
        "",
        "Set `BOF3_HARNESS_PROFILE=1` for a `harness.profile/v1` JSON line on stderr. Compare caller wall time separately. Nested work and concurrent child times overlap; missing counters are not proof of zero work.",
        "",
        "Use `decode_json: true` with these requests. Keep `lift gate` for live acceptance; diagnostics and lexical references do not prove a match or binding.",
        "",
        "- `analysis query`: `mission-batch` accepts 1–64 same-target selectors. `symbol-batch` accepts 1–64 qualified selectors; follow `next_offset` per member. `naming list` with `selectors` restricts this lookup to one target.",
        "- `byte-windows`: 1–32 selectors, `width` 1/2/4 bytes, optional `signed`, `byte_order`, `stride` ≥ width, `count` per selector. For windows and symbols use `limit` 1–256. Repeat the selection with `cursor` from `next_cursor` for windows.",
        "- `lift status`: `json: true`, optional `state` and `limit` 1–1000. Repeat the same request with `cursor` from `next_cursor`. Totals and exit status cover the entire selection; `out` writes the full report.",
        "- `lift asm-compare` and `lift asm-diff`: `selectors` 1–64, `context` 0–32, `limit` 1–256, `offset` per window. `passes: true` adds RTL/CSE excerpts from a separate diagnostic compile. Check member errors and `next_offset`.",
        "",
        "```json",
        '[{"analysis query":{"command":"byte-windows","selectors":["exe/logo@0x801CE758"],"width":4,"count":2,"decode_json":true}},{"analysis query":{"command":"symbol-batch","selectors":["exe/logo@0x801CE758"],"decode_json":true}}]',
        "```",
        "",
        "## Active registry nodes",
        "",
        "| Domain | Task delegation | Nodes |",
        "| --- | --- | --- |",
        *rows,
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
            if path.parent == references:
                if actual.get(path) != content:
                    problems.append(f"stale or missing: {path.relative_to(root)}")
            elif path.name == "SKILL.md" and path.read_text() != content:
                problems.append(f"stale: {path.relative_to(root)}")
        for path in actual:
            if path not in expected:
                problems.append(f"unexpected: {path.relative_to(root)}")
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
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
