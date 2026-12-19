"""Prepare exact-commit pages in isolation and fast-forward the public branch."""

from __future__ import annotations

import fcntl
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

from harness.common.logging import emit_text
from harness.common.models import FrozenHarnessModel
from harness.common.paths import OUT_ROOT
from harness.pages.build import ASSETS


def git(root: Path, *args: str, input: str | None = None) -> str:
    result = subprocess.run(
        ["git", "-C", str(root), *args],
        input=input,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if result.returncode:
        raise RuntimeError(f"git {args[0]} failed: {result.stderr.strip()}")
    return result.stdout.strip()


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
            # These are installed tools, never inputs copied into the public site.
            for toolchain in ("rizin", "psyqo"):
                (checkout / "toolchains" / toolchain).symlink_to(
                    root / "toolchains" / toolchain, target_is_directory=True
                )
            env = {**os.environ, "PYTHONPATH": str(checkout / "tools/python")}
            command = [
                sys.executable,
                "-m",
                "harness.pages.cli",
                "build",
                "--root",
                str(checkout),
                "--cache",
                str(root),
                "--output",
                str(output),
                "--revision",
                revision,
            ]
            result = subprocess.run(command, cwd=checkout, env=env)
            if result.returncode:
                raise RuntimeError("isolated pages build failed; main push stopped")
        finally:
            git(root, "worktree", "remove", "--force", str(checkout))


class PagesPublisher(FrozenHarnessModel):
    root: Path
    remote: str

    def remote_head(self) -> str | None:
        refs = git(self.root, "ls-remote", "--", self.remote, "refs/heads/gh-pages")
        if not refs:
            return None
        fields = refs.split()
        if len(fields) != 2 or fields[1] != "refs/heads/gh-pages":
            raise ValueError("unexpected gh-pages ref response")
        return fields[0]

    def publish(self, revision: str) -> None:
        revision = git(
            self.root,
            "rev-parse",
            "--verify",
            "--end-of-options",
            f"{revision}^{{commit}}",
        )
        scratch = self.root / OUT_ROOT / "pages"
        scratch.mkdir(parents=True, exist_ok=True)
        with (scratch / "publish.lock").open("a") as lock:
            try:
                fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except BlockingIOError as exc:
                raise RuntimeError("another pages publication is running") from exc
            parent = self.remote_head()
            if parent:
                git(
                    self.root,
                    "fetch",
                    "--no-tags",
                    "--no-write-fetch-head",
                    "--",
                    self.remote,
                    "refs/heads/gh-pages",
                )
                previous = json.loads(git(self.root, "show", f"{parent}:status.json"))
                if previous.get("revision") == revision:
                    emit_text("pages: pushed commit is already prepared")
                    return
            with tempfile.TemporaryDirectory(
                prefix="publish-", dir=scratch
            ) as directory:
                output = Path(directory) / "site"
                build_revision(self.root, revision, output)
                commit = create_commit(self.root, output, revision, parent)
                git(
                    self.root,
                    "push",
                    "--",
                    self.remote,
                    f"{commit}:refs/heads/gh-pages",
                )
                if self.remote_head() != commit:
                    raise RuntimeError(
                        "remote gh-pages revision changed during publication"
                    )
                emit_text(
                    f"pages: prepared gh-pages {commit[:12]} for main {revision[:12]}"
                )

    def pre_push(self, updates) -> None:
        for update in updates:
            fields = update.split()
            if len(fields) != 4:
                raise ValueError("malformed Git pre-push update")
            _local_ref, revision, remote_ref, _old = fields
            if remote_ref == "refs/heads/main" and set(revision) != {"0"}:
                self.publish(revision)


def create_commit(root: Path, output: Path, revision: str, parent: str | None) -> str:
    expected = {*ASSETS, "status.json", ".nojekyll"}
    if {path.name for path in output.iterdir()} != expected:
        raise ValueError("unexpected files in pages output")
    paths = [output / name for name in sorted(expected)]
    for path in paths:
        if path.is_symlink() or not path.is_file() or path.stat().st_nlink != 1:
            raise ValueError(f"not a regular site artifact: {path.name}")
    blobs = git(
        root, "hash-object", "-w", "--", *(str(path.absolute()) for path in paths)
    ).splitlines()
    entries = "".join(
        f"100644 blob {blob}\t{path.name}\n"
        for path, blob in zip(paths, blobs, strict=True)
    )
    tree = git(root, "mktree", input=entries)
    parents = ["-p", parent] if parent else []
    return git(
        root,
        "commit-tree",
        tree,
        *parents,
        input=f"Publish decompilation status for {revision}\n",
    )


def install_hook(root: Path) -> None:
    configured = subprocess.run(
        ["git", "-C", str(root), "config", "--get", "core.hooksPath"],
        capture_output=True,
        text=True,
    )
    if configured.returncode not in {0, 1}:
        raise RuntimeError("cannot read core.hooksPath")
    hooks_path = configured.stdout.strip()
    if hooks_path == ".githooks":
        emit_text("pages: hook is already installed")
        return
    if hooks_path:
        raise ValueError("existing core.hooksPath must be integrated explicitly")
    hook = Path(git(root, "rev-parse", "--git-path", "hooks/pre-push"))
    if not hook.is_absolute():
        hook = root / hook
    if hook.exists():
        raise ValueError("existing pre-push hook must be integrated explicitly")
    git(root, "config", "--local", "core.hooksPath", ".githooks")
    emit_text("pages: installed .githooks/pre-push")
