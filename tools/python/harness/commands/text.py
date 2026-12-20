"""Dispatch the repository-owned BOF3 dialogue text tool."""

from __future__ import annotations

import os

from harness.common.io import repo_layout
from harness.common.logging import emit_error
from harness.common.process import exec_tool
from harness.toolchain.media import MediaBuilder


def main(argv: list[str] | None = None) -> int:
    builder = MediaBuilder(repo_layout())
    executable = builder.text()
    if executable is None:
        return 2
    environment = dict(os.environ)
    if not environment.get("PSX_BOF3_TEXTURES"):
        try:
            environment["PSX_BOF3_TEXTURES"] = str(builder.textures())
        except RuntimeError as error:
            emit_error(error)
            return 2
    return exec_tool(executable, list(argv or []), env=environment)
