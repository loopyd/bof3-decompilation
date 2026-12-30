"""Run skill requests through the repository's JSON action pipe."""

from __future__ import annotations

from pathlib import Path
import subprocess
from typing import Any

from pydantic import TypeAdapter

from .config import ActionBatch, ActionOutput, ActionRequest

_OUTPUTS = TypeAdapter(list[ActionOutput])


def run_local(request: dict) -> ActionOutput:
    from harness.cli import ActionCapture, _DISPATCH_LOCK
    from harness.common.fields import argv_from_fields, parser_for
    from harness.registry import COMMANDS

    node, fields = next(iter(ActionRequest.model_validate(request).root.items()))
    if node not in {
        "lift gate",
        "lift asm-diff",
        "lift sweep",
        "lift packet",
        "lift family",
    }:
        raise ValueError("unsupported nested action")
    with _DISPATCH_LOCK:
        domain, name, action = COMMANDS.resolve(node.split())
        argv = argv_from_fields(parser_for(domain, name, action), node, fields)
        return ActionCapture().run(action, [name, *argv])


def run_actions(
    root: Path, requests: list[dict[str, dict[str, Any]]]
) -> list[dict[str, Any]]:
    batch = ActionBatch.model_validate(requests)
    completed = subprocess.run(
        ("bin/harness",),
        cwd=root,
        text=True,
        input=batch.model_dump_json(),
        capture_output=True,
    )
    try:
        outputs = _OUTPUTS.validate_json(completed.stdout)
    except ValueError as error:
        raise RuntimeError(
            f"invalid action response: {completed.stderr[-500:]} {completed.stdout[:500]}"
        ) from error
    if len(outputs) != len(requests):
        raise RuntimeError(
            f"batch stopped after {len(outputs)}/{len(requests)} actions: {outputs[-1].error if outputs else completed.stderr}"
        )
    first_error = next((item.exit_code for item in outputs if item.exit_code), 0)
    if first_error != completed.returncode:
        raise RuntimeError(
            f"unexpected harness exit {completed.returncode}: {completed.stderr[-500:]}"
        )
    return [
        dict(command=request, **output.compact())
        for request, output in zip(requests, outputs, strict=True)
    ]
