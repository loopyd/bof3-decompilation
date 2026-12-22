"""Verify the text registry, generated examples and native command forwarding."""

from __future__ import annotations

import json
import os
from pathlib import Path
import subprocess

import pytest

from harness import cli
from harness.common.fields import example_json, parser_for
from harness.common.io import repo_layout
from harness.registry import DOMAINS

ROOT = Path(__file__).resolve().parents[4]
HARNESS = ROOT / "bin" / "harness"
BINARY = repo_layout(ROOT).media("text").binary

ACTIONS = (
    "analyze",
    "coverage",
    "extract-corpus",
    "package",
    "prepare",
    "build-index",
    "extract",
    "index",
    "map",
    "pack",
    "payloads",
    "probe",
    "query",
    "readability",
    "scan",
    "search",
    "validate",
    "verify",
    "vocabulary",
    "windows",
)


def _run(action: str, *args: str) -> subprocess.CompletedProcess:
    request = [{f"text {action}": {"arguments": list(args)}}]
    result = subprocess.run(
        [str(HARNESS)],
        cwd=ROOT,
        capture_output=True,
        text=True,
        input=json.dumps(request),
        env={k: v for k, v in os.environ.items() if k != "PSX_BOF3_TEXT"},
    )
    (response,) = json.loads(result.stdout)
    assert not result.stderr and response["result"] is None
    assert result.returncode == response["exit_code"]
    assert response["status"] == ("error" if result.returncode else "ok")
    return subprocess.CompletedProcess(
        result.args, result.returncode, response["stdout"], response["stderr"]
    )


def _direct(*args: str) -> subprocess.CompletedProcess:
    assert BINARY.is_file(), f"the tool binary is missing at {BINARY}; run `just setup`"
    return subprocess.run(
        [str(BINARY), *args],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )


@pytest.mark.parametrize("action", ACTIONS)
def test_the_action_is_registered(action: str) -> None:
    domain = DOMAINS["text"]
    assert set(domain.actions) == {"build", *ACTIONS}
    assert action in cli.domain_help("text", domain)
    parser = parser_for("text", action, domain.actions[action])
    (request,) = json.loads(example_json(f"text {action}", parser))
    assert isinstance(request[f"text {action}"]["arguments"], list)


@pytest.mark.parametrize("action", ACTIONS)
def test_the_action_forwards_its_flags_and_returns_the_tools_status_verbatim(
    action: str,
) -> None:
    forwarded = _run(action, "--definitely-not-a-flag")
    direct = _direct(action, "--definitely-not-a-flag")
    assert direct.returncode == 2, (
        f"the tool should refuse an unknown flag, got {direct.returncode}"
    )
    assert forwarded.returncode == direct.returncode, (
        f"`{action}`: the harness returned {forwarded.returncode}, the tool returns {direct.returncode}"
    )
    assert "--definitely-not-a-flag" in forwarded.stderr, (
        f"`{action}`: the tool's refusal did not reach the caller"
    )
    assert forwarded.stderr == direct.stderr, (
        f"`{action}`: stderr was not passed through verbatim"
    )
    assert forwarded.stdout == direct.stdout, (
        f"`{action}`: stdout was not passed through verbatim"
    )


def test_a_successful_action_returns_the_tools_bytes() -> None:
    archive = "out/extracted/BIN/WORLD00/AREA000.EMI"
    for args in (
        ("scan", archive, "--json"),
        ("readability", "--text", "the village", "--json"),
        ("query", archive, "--entry", "11", "--grep", "Saved", "--json"),
    ):
        forwarded = _run(*args)
        direct = _direct(*args)
        assert forwarded.returncode == direct.returncode == 0, (
            f"{args}: {forwarded.stderr}"
        )
        assert forwarded.stdout == direct.stdout, (
            f"{args}: the harness did not return the tool's output"
        )
        assert forwarded.stdout.strip(), f"{args}: the action printed nothing"
