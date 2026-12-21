"""Dispatch the repository-owned BOF3 dialogue text tool."""

from __future__ import annotations

from harness.common.io import repo_layout
from harness.common.process import exec_tool
from harness.toolchain.media import MediaBuilder


def main(argv: list[str] | None = None) -> int:
    executable = MediaBuilder(repo_layout()).text()
    if executable is None:
        return 2
    return exec_tool(executable, list(argv or []))
