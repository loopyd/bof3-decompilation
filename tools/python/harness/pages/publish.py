"""Prepare a media-backed public snapshot from an isolated source commit."""

from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from harness.common.paths import OUT_ROOT


def git(root: Path, *args: str) -> str:
    return subprocess.check_output(["git", "-C", str(root), *args], text=True).strip()


def build_revision(root: Path, revision: str, output: Path) -> None:
    revision = git(
        root, "rev-parse", "--verify", "--end-of-options", f"{revision}^{{commit}}"
    )
    output = output.resolve()
    scratch = root / OUT_ROOT / "pages"
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="build-", dir=scratch) as directory:
        checkout = Path(directory) / "source"
        git(root, "worktree", "add", "--detach", str(checkout), revision)
        try:
            pin = git(root, "rev-parse", f"{revision}:web/site")
            frontend = root / "web/site"
            if not (frontend / ".git").exists():
                raise ValueError("initialize web/site before preparing Pages data")
            git(
                frontend,
                "clone",
                "--local",
                "--no-checkout",
                ".",
                str(checkout / "web/site"),
            )
            git(checkout / "web/site", "checkout", "--detach", pin)
            for toolchain in ("rizin", "psyqo"):
                (checkout / "toolchains" / toolchain).symlink_to(
                    root / "toolchains" / toolchain, target_is_directory=True
                )
            request = {
                "pages": {
                    "command": "build",
                    "cache": str(root),
                    "output": str(output),
                    "revision": revision,
                }
            }
            result = subprocess.run(
                ["bin/harness"],
                cwd=checkout,
                input=json.dumps([request]),
                env={**os.environ, "PSX_PYTHON": sys.executable},
                text=True,
                capture_output=True,
            )
            if result.returncode:
                raise RuntimeError(
                    f"isolated pages build failed: {result.stderr or result.stdout[:2000]}"
                )
            (response,) = json.loads(result.stdout)
            if response["status"] != "ok" or response["exit_code"] != 0:
                raise RuntimeError(response["stderr"])
        finally:
            git(root, "worktree", "remove", "--force", str(checkout))


def export_public(root: Path, revision: str, output: Path) -> None:
    revision = git(
        root, "rev-parse", "--verify", "--end-of-options", f"{revision}^{{commit}}"
    )
    with tempfile.TemporaryDirectory(dir=root) as directory:
        site = Path(directory) / "site"
        build_revision(root, revision, site)
        snapshot = json.loads((site / "status.json").read_bytes())
        for target in snapshot["targets"]:
            for span in target["binary"]["spans"]:
                span.pop("preview", None)
        from gzip import compress

        inputs = git(
            root,
            "ls-tree",
            revision,
            "--",
            "config",
            "include",
            "src",
            "tools/python/harness",
            "tools/rust",
            "pyproject.toml",
            "uv.lock",
        )
        payload = {
            "inputs": hashlib.sha256(inputs.encode()).hexdigest(),
            "snapshot": snapshot,
            "api": json.loads((site / "api.json").read_bytes()),
            "calls": json.loads((site / "calls.json").read_bytes()),
        }
        with output.open("xb") as stream:
            stream.write(
                compress(json.dumps(payload, separators=(",", ":")).encode(), mtime=0)
            )
