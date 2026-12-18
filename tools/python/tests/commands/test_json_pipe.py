"""JSON batch stdin control for bin/harness ActionInput/ActionOutput contracts."""

from __future__ import annotations

import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]


def test_bin_harness_json_batch_runs_nodes_in_order() -> None:
    payload = [
        {"skill generate": {"check": "true"}},
        {"build prelude": {"json": "true"}},
    ]
    result = subprocess.run(
        [str(ROOT / "bin/harness"), "--json-stdin"],
        input=json.dumps(payload),
        text=True,
        capture_output=True,
        check=False,
    )
    assert result.returncode == 0, result.stderr
    outputs = json.loads(result.stdout)
    assert len(outputs) == 2
    assert all(item["exit_code"] == 0 and item["status"] == "ok" for item in outputs)
    assert "bof3-harness skill is current" in outputs[0]["stdout"]
    assert "include/stdint.h" in outputs[1]["stdout"]


def test_bin_harness_json_batch_rejects_invalid_input() -> None:
    for payload in ([], {"argv": []}, [{"unknown node": {}}], [{"skill generate": []}]):
        result = subprocess.run(
            [str(ROOT / "bin/harness")],
            input=json.dumps(payload),
            text=True,
            capture_output=True,
            check=False,
        )
        assert result.returncode == 2
        error = json.loads(result.stdout)
        assert error["exit_code"] == 2
        assert error["status"] == "error"
