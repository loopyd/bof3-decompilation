"""Confined repository directory traversal and descriptor identity checks."""

from __future__ import annotations

import os
import stat
from pathlib import Path


def _repo_parts(value: object) -> list[str]:
    if not isinstance(value, str) or not value or "\\" in value:
        raise ValueError("transaction path must be canonical repo-relative")
    parts = value.split("/")
    if any(part in {"", ".", ".."} for part in parts):
        raise ValueError("transaction path must be canonical repo-relative")
    return parts


def validate_repo_path(value: object) -> str:
    _repo_parts(value)
    return value


def open_parent_chain(
    root: Path, name: str, *, create: bool = False, held_root: int | None = None
) -> tuple[list[int], str]:
    parts = _repo_parts(name)
    if held_root is not None:
        if create or not os.path.samestat(
            os.fstat(held_root), os.stat(root, follow_symlinks=False)
        ):
            raise ValueError("invalid retained repository root")
    descriptors = [root_fd(root) if held_root is None else os.dup(held_root)]
    try:
        for part in parts[:-1]:
            try:
                child = os.open(
                    part,
                    os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW,
                    dir_fd=descriptors[-1],
                )
            except FileNotFoundError:
                if not create:
                    raise
                try:
                    os.mkdir(part, dir_fd=descriptors[-1])
                except FileExistsError:
                    pass
                else:
                    os.fsync(descriptors[-1])
                child = os.open(
                    part,
                    os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW,
                    dir_fd=descriptors[-1],
                )
            except OSError as error:
                raise ValueError(
                    f"transaction path has unsafe component: {name}"
                ) from error
            descriptors.append(child)
        return descriptors, parts[-1]
    except BaseException:
        for descriptor in reversed(descriptors):
            os.close(descriptor)
        raise


def open_parent_fd(root: Path, name: str, *, create: bool = False) -> tuple[int, str]:
    descriptors, leaf = open_parent_chain(root, name, create=create)
    for descriptor in descriptors[:-1]:
        os.close(descriptor)
    return descriptors[-1], leaf


def verify_parent_chain(root: Path, name: str, descriptors: list[int]) -> None:
    root_stat = os.stat(root, follow_symlinks=False)
    opened_root = os.fstat(descriptors[0])
    if stat.S_ISLNK(root_stat.st_mode) or (
        root_stat.st_dev,
        root_stat.st_ino,
    ) != (opened_root.st_dev, opened_root.st_ino):
        raise ValueError(f"transaction parent detached from canonical path: {name}")
    for index, part in enumerate(_repo_parts(name)[:-1]):
        try:
            linked = os.stat(part, dir_fd=descriptors[index], follow_symlinks=False)
        except FileNotFoundError as error:
            raise ValueError(
                f"transaction parent detached from canonical path: {name}"
            ) from error
        opened = os.fstat(descriptors[index + 1])
        if not stat.S_ISDIR(linked.st_mode) or (linked.st_dev, linked.st_ino) != (
            opened.st_dev,
            opened.st_ino,
        ):
            raise ValueError(f"transaction parent detached from canonical path: {name}")


def close_descriptors(descriptors: list[int]) -> None:
    for descriptor in reversed(descriptors):
        os.close(descriptor)


def root_fd(root: Path) -> int:
    if root.is_symlink():
        raise ValueError("transaction root must not be a symlink")
    try:
        resolved = root.resolve(strict=True)
    except OSError as error:
        raise ValueError("transaction root is invalid") from error
    if not resolved.is_dir():
        raise ValueError("transaction root is invalid")
    return os.open(resolved, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW)
