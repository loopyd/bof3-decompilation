"""``bin/harness text``: repository-owned BOF3 area dialogue text tooling."""

from __future__ import annotations

from harness.common.paths import SOURCE_ROOT, ORIGINAL_DISC_JSON_RELATIVE

import os
import shutil
import subprocess
from pathlib import Path

from harness.common.process import exec_tool
from harness.commands.textures import build_binary as build_texture_binary
from harness.common.io import repo_layout
from harness.common.logging import emit_error


def tool_binary() -> str | None:
    """The tool's binary, built or refreshed when needed; ``None`` after an actionable message.

    Shared with `bin/harness text windows`, which needs the same freshness guarantee.
    """
    layout = repo_layout()
    executable = _binary(layout)
    if executable is None:
        return None
    if not os.environ.get("PSX_BOF3_TEXTURES"):
        try:
            os.environ["PSX_BOF3_TEXTURES"] = str(build_texture_binary(layout))
        except RuntimeError as error:
            emit_error(error)
            return None
    return executable


def _sources_newer(layout, binary: Path) -> bool:
    """Whether any crate source, manifest or lock file is newer than the built binary.

    The crate is binary-only, so `cargo test` builds only its test executable: an existing
    ``bof3-text`` file proves nothing about freshness. Treating a source-newer-than-binary state as
    needing a build keeps the harness from running gates against a stale executable.
    """
    built = binary.stat().st_mtime
    sources = [
        layout.bof3_text_src / "Cargo.toml",
        layout.bof3_text_src / "Cargo.lock",
        layout.root / ORIGINAL_DISC_JSON_RELATIVE,
    ]
    sources += list((layout.bof3_text_src / SOURCE_ROOT).rglob("*.rs"))
    sources += list((layout.bof3_text_src / "data").rglob("*.json"))
    return any(path.is_file() and path.stat().st_mtime > built for path in sources)


def _binary(layout) -> str | None:
    """The tool path, building it once with cargo when it is missing.

    Mirrors the audio command's build-then-exec shape so a fresh checkout can run
    ``bin/harness text`` without a prior ``just setup``. Returns ``None`` after printing an
    actionable message when the build cannot be produced.
    """
    override = os.environ.get("PSX_BOF3_TEXT")
    if override:
        return override
    binary = layout.bof3_text_bin
    if binary.is_file() and not _sources_newer(layout, binary):
        return str(binary)
    if shutil.which("cargo") is None:
        emit_error(
            "cargo: command not found; install a Rust toolchain, or run `just setup`"
        )
        return None
    result = subprocess.run(
        [
            "cargo",
            "build",
            "--locked",
            "--release",
            "--manifest-path",
            str(layout.bof3_text_src / "Cargo.toml"),
            "--target-dir",
            str(binary.parent.parent),
        ],
        cwd=layout.root,
        capture_output=True,
        text=True,
    )
    if result.returncode or not binary.is_file():
        emit_error(
            "bof3-text build failed: run `just setup`, or "
            "`cargo build --release --manifest-path tools/rust/bof3-text/Cargo.toml`, "
            "then retry"
        )
        if result.stderr.strip():
            emit_error(result.stderr.strip()[-800:])
        return None
    return str(binary)


def main(argv: list[str] | None = None) -> int:
    args = list(argv or [])
    executable = tool_binary()
    if executable is None:
        return 2
    return exec_tool(executable, args)
