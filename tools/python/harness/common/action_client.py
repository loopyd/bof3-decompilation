"""Run skill requests through the repository's JSON action pipe."""

from __future__ import annotations

import json
from pathlib import Path
import subprocess
from typing import Any

from pydantic import TypeAdapter

from .config import ActionBatch, ActionOutput

_OUTPUTS = TypeAdapter(list[ActionOutput])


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
            f"batch stopped after {len(outputs)}/{len(requests)} actions: {outputs[-1].stderr if outputs else completed.stderr}"
        )
    first_error = next((item.exit_code for item in outputs if item.exit_code), 0)
    if first_error != completed.returncode:
        raise RuntimeError(
            f"unexpected harness exit {completed.returncode}: {completed.stderr[-500:]}"
        )
    results = []
    for request, output in zip(requests, outputs, strict=True):
        result = {"command": request, "exit_code": output.exit_code}
        if output.stdout:
            try:
                result["json"] = json.loads(output.stdout)
            except json.JSONDecodeError:
                result["stdout"] = output.stdout.strip()[-2000:]
        if output.stderr or output.detail:
            result["stderr"] = str(output.stderr or output.detail).strip()[-2000:]
        results.append(result)
    return results
