"""JSON stdin pipe control for bin/harness ActionInput/ActionOutput models."""

from __future__ import annotations

import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]


def test_bin_harness_json_pipe_action_input_output() -> None:
    result = subprocess.run(
        [str(ROOT / "bin/harness"), "--json-stdin"],
        input=json.dumps({"argv": ["--example"]}),
        text=True,
        capture_output=True,
        check=False,
    )
    assert result.returncode == 0, result.stderr
    payload = json.loads(result.stdout)
    assert payload["exit_code"] == 0
    assert payload["status"] == "ok"
    assert "bin/harness lift" in payload["stdout"]
    assert payload["stderr"] == ""


def test_bin_harness_json_pipe_rejects_invalid_action_input() -> None:
    result = subprocess.run(
        [str(ROOT / "bin/harness")],
        input=json.dumps({"argv": []}),
        text=True,
        capture_output=True,
        check=False,
    )
    assert result.returncode == 2
    payload = json.loads(result.stdout)
    assert payload["exit_code"] == 2
    assert payload["status"] == "error"
    assert "argv" in payload["detail"]
