"""Observed workspace and owned PRE inputs for review-pending lift missions."""

from __future__ import annotations

import base64
import hashlib
import os
import stat
from concurrent.futures import ThreadPoolExecutor
from itertools import groupby
from pathlib import Path

from harness.common.directory import (
    close_descriptors,
    open_parent_chain,
    root_fd,
    validate_repo_path,
    verify_parent_chain,
)
from harness.common.files import read_file
from harness.common.git import git_index_backup, read_git
from harness.repository.memory import InMemoryCache

EXCLUSIONS = ("out/", "sessions/subagent-artifacts/", ".pi/subagents/")


_DIGESTS = InMemoryCache("decomp.inventory.digests", maxsize=65536)


def _identity(info: os.stat_result) -> tuple[int, ...]:
    return (
        info.st_dev,
        info.st_ino,
        stat.S_IFMT(info.st_mode),
        info.st_nlink,
        info.st_uid,
        info.st_gid,
        info.st_size,
        info.st_mtime_ns,
        info.st_ctime_ns,
    )


def observe_path(root: Path, name: str) -> dict | None:
    try:
        chain, leaf = open_parent_chain(root, name)
    except FileNotFoundError:
        return None
    try:
        return _observe_leaf(root, chain[-1], leaf, name)
    finally:
        close_descriptors(chain)


def _observe_leaf(root: Path, parent: int, leaf: str, name: str) -> dict | None:
    try:
        before = os.stat(leaf, dir_fd=parent, follow_symlinks=False)
    except FileNotFoundError:
        return None
    identity = _identity(before)
    if stat.S_ISLNK(before.st_mode):
        payload = {"symlink": os.readlink(leaf, dir_fd=parent)}
    elif stat.S_ISDIR(before.st_mode):
        payload = {"directory": True}
    elif stat.S_ISREG(before.st_mode):
        descriptor = os.open(
            leaf, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK, dir_fd=parent
        )
        try:
            if _identity(os.fstat(descriptor)) != identity:
                raise ValueError(f"lift inventory open raced: {name}")
            checksum = _DIGESTS.get_or_load(
                (root, name), lambda: _checksum(descriptor), fingerprint=identity
            )
            payload = {"sha256": checksum}
        finally:
            os.close(descriptor)
    else:
        raise ValueError(f"unsupported lift inventory entry: {name}")
    after = os.stat(leaf, dir_fd=parent, follow_symlinks=False)
    if identity != _identity(after):
        raise ValueError(f"lift inventory observation raced: {name}")
    return {
        **payload,
        "device": after.st_dev,
        "inode": after.st_ino,
        "links": after.st_nlink,
        "uid": after.st_uid,
        "gid": after.st_gid,
        "mtime_ns": after.st_mtime_ns,
        "ctime_ns": after.st_ctime_ns,
    }


def _checksum(descriptor: int) -> str:
    checksum = hashlib.sha256()
    while chunk := os.read(descriptor, 1024 * 1024):
        checksum.update(chunk)
    return checksum.hexdigest()


def list_workspace(root: Path) -> set[str]:
    def enumerate_files(prefix: str) -> str:
        return read_git(
            root,
            [
                "-C",
                str(root / prefix),
                "ls-files",
                "-co",
                "--exclude-standard",
                "-z",
            ],
        )

    base = os.fspath(root)
    names = set()
    pending = [""]
    with ThreadPoolExecutor(max_workers=4) as workers:
        while pending:
            current, pending = pending, []
            for prefix, output in zip(
                current, workers.map(enumerate_files, current), strict=True
            ):
                for leaf in output.split("\0"):
                    if not leaf:
                        continue
                    name = f"{prefix}/{leaf}" if prefix else leaf
                    validate_repo_path(name)
                    if name in names or name.startswith(EXCLUSIONS):
                        continue
                    names.add(name)
                    try:
                        metadata = os.lstat(os.path.join(base, name))
                    except FileNotFoundError:
                        continue
                    if stat.S_ISDIR(metadata.st_mode) and os.path.exists(
                        os.path.join(base, name, ".git")
                    ):
                        pending.append(name)
    return names


def capture_inventory(root: Path, paths: list[str]) -> dict:
    if not (root / ".git").exists():
        raise ValueError("native lifting requires a Git-aware workspace")
    names = list_workspace(root) | set(paths)
    held_root = root_fd(root)
    try:
        entries = {}
        for _, siblings in groupby(
            sorted(names), key=lambda name: name.rpartition("/")[0]
        ):
            first = next(siblings)
            try:
                chain, leaf = open_parent_chain(root, first, held_root=held_root)
            except FileNotFoundError:
                entries[first] = None
                for name in siblings:
                    entries[name] = observe_path(root, name)
                continue
            try:
                entries[first] = _observe_leaf(root, chain[-1], leaf, first)
                for name in siblings:
                    validate_repo_path(name)
                    entries[name] = _observe_leaf(
                        root, chain[-1], name.rpartition("/")[2], name
                    )
                verify_parent_chain(root, first, chain)
            finally:
                close_descriptors(chain)
    finally:
        os.close(held_root)
    index = git_index_backup(root)
    if index is None or index.path.with_name(index.path.name + ".lock").exists():
        raise ValueError("lift mission requires an available unlocked Git index")
    return {
        "entries": entries,
        "index": {
            "path": str(index.path),
            "state": list(index.state) if index.state is not None else None,
            "content_base64": base64.b64encode(index.content).decode()
            if index.content is not None
            else None,
        },
    }


def capture_owned(root: Path, paths: list[str], inventory: dict) -> dict:
    owned = {}
    for name in paths:
        state = inventory["entries"][name]
        if state is not None and ("sha256" not in state or state["links"] != 1):
            raise ValueError(f"lift path is not a single-link regular file: {name}")
        content = read_file(root, name, missing_ok=True)
        if observe_path(root, name) != state or (
            state is not None and hashlib.sha256(content).hexdigest() != state["sha256"]
        ):
            raise ValueError(f"lift PRE changed during capture: {name}")
        owned[name] = {
            "state": state,
            "content_base64": base64.b64encode(content).decode()
            if content is not None
            else None,
        }
    return owned


def verify_scope(before: dict, after: dict, paths: list[str]) -> list[str]:
    if before["index"] != after["index"]:
        raise ValueError("lift Git index drifted; preserve state for parent inspection")
    changed = sorted(
        name
        for name in set(before["entries"]) | set(after["entries"])
        if before["entries"].get(name) != after["entries"].get(name)
    )
    outside = sorted(set(changed) - set(paths))
    if outside:
        raise ValueError(
            f"out-of-scope lift changes retained for inspection: {outside}"
        )
    for name in paths:
        state = after["entries"].get(name)
        if state is not None and ("sha256" not in state or state["links"] != 1):
            raise ValueError(f"unsafe retained lift path: {name}")
        original = before["entries"].get(name)
        if original is not None and (
            state is None or any(original[key] != state[key] for key in ("uid", "gid"))
        ):
            raise ValueError(f"lift removed or changed owned ownership: {name}")
    return changed
