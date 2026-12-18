"""Canonical path-set validation for review transactions."""

from __future__ import annotations

import hashlib
import os
import stat
from functools import lru_cache
from pathlib import Path, PurePosixPath

from harness.common.directory import validate_repo_path, open_parent_fd


@lru_cache(maxsize=32768)
def is_path_within(path: Path, parent: Path) -> bool:
    """Cache lexical containment for immutable paths."""
    if isinstance(path, PurePosixPath) and isinstance(parent, PurePosixPath):
        prefix = parent.parts
        return path.parts[: len(prefix)] == prefix if prefix else not path.anchor
    return path.is_relative_to(parent)


@lru_cache(maxsize=32768)
def format_relative_path(root: Path, path: Path) -> str:
    """Format a lexical descendant without resolving filesystem paths."""
    if not isinstance(path, PurePosixPath):
        return path.relative_to(root).as_posix()
    parent = root if isinstance(root, PurePosixPath) else path.with_segments(root)
    parts = path.parts
    count = len(parent.parts)
    if parts[:count] != parent.parts or (not count and path.anchor):
        raise ValueError(f"{str(path)!r} is not in the subpath of {str(parent)!r}")
    return "/".join(parts[count:]) or "."


def require_absent(root: Path, name: str) -> None:
    """Reject any occupied confined leaf, including symlinks, without reading it."""
    parent, leaf = open_parent_fd(root, name)
    try:
        try:
            os.stat(leaf, dir_fd=parent, follow_symlinks=False)
        except FileNotFoundError:
            return
        raise FileExistsError(name)
    finally:
        os.close(parent)


def leaf_stat(root: Path, name: str) -> os.stat_result | None:
    try:
        parent, leaf = open_parent_fd(root, name)
    except FileNotFoundError:
        return None
    try:
        try:
            value = os.stat(leaf, dir_fd=parent, follow_symlinks=False)
        except FileNotFoundError:
            return None
        if stat.S_ISLNK(value.st_mode) or not stat.S_ISREG(value.st_mode):
            raise ValueError(f"transaction path is not a regular file: {name}")
        return value
    finally:
        os.close(parent)


def file_state(root: Path, paths: set[str]) -> dict[str, str | None]:
    from harness.common.files import read_file

    result = {}
    for name in sorted(validate_paths(root, paths)):
        content = read_file(root, name, missing_ok=True)
        result[name] = (
            hashlib.sha256(content).hexdigest() if content is not None else None
        )
    return result


def validate_paths(root: Path, paths: object) -> set[str]:
    if not isinstance(paths, (set, list, tuple)) or any(
        not isinstance(name, str) for name in paths
    ):
        raise ValueError("transaction paths are invalid")
    result = {validate_repo_path(name) for name in paths}
    if len(result) != len(paths):
        raise ValueError("transaction paths must be unique")
    for name in result:
        leaf_stat(root, name)
    return result


# Shared repository path contract. Harness logic derives source/target paths
# from manifests and these canonical roots instead of hardcoding them inline.
CONFIG_ROOT = "config"
TARGETS_ROOT = f"{CONFIG_ROOT}/targets"
TARGET_MANIFEST_NAME = "target.toml"
TARGET_SYMBOLS_NAME = "symbols.txt"
TARGET_SPLAT_NAME = "splat.yaml"
REVIEWED_OVERLAY_NAME = "reviewed.rz"
SPLAT_CONFIG_RELATIVE = f"{CONFIG_ROOT}/{TARGET_SPLAT_NAME}"
SHARED_SYMBOLS_RELATIVE = f"{TARGETS_ROOT}/shared/{TARGET_SYMBOLS_NAME}"
COMPILER_FLAGS_RELATIVE = f"{CONFIG_ROOT}/compiler/object-flags.cmake"
COMPILER_GRAPH_RELATIVE = f"{CONFIG_ROOT}/compiler/graph.cmake"
COMPILER_VARIANTS_RELATIVE = f"{CONFIG_ROOT}/compiler/variants.json"
FLAG_CATALOG_RELATIVE = f"{CONFIG_ROOT}/compiler/flag-catalog.json"
SDK_MAP_RELATIVE = f"{CONFIG_ROOT}/sdk/psyq.txt"
SOURCE_ROOT = "src"
BOF3_SOURCE_ROOT = f"{SOURCE_ROOT}/bof3"
INCLUDE_ROOT = "include"
BUILD_ROOT = "build"
OUT_ROOT = "out"
TOOLS_ROOT = "tools"
THIRD_PARTY_ROOT = "third_party"
TOOLS_RUST_ROOT = f"{TOOLS_ROOT}/rust"
SDK_CONFIG_ROOT = f"{CONFIG_ROOT}/sdk"
COMPILER_CONFIG_ROOT = f"{CONFIG_ROOT}/compiler"
TOOLCHAINS_CONFIG_ROOT = f"{CONFIG_ROOT}/toolchains"
EXTRACTED_ROOT = f"{OUT_ROOT}/extracted"
SCALAR_HEADER_RELATIVE = f"{INCLUDE_ROOT}/base/types.h"
SCRATCHPAD_HEADER_RELATIVE = f"{INCLUDE_ROOT}/memory/scratchpad.h"
STDINT_HEADER_RELATIVE = f"{INCLUDE_ROOT}/stdint.h"
SYMBOL_NAMING_BASELINE_RELATIVE = f"{CONFIG_ROOT}/symbol-naming-baseline.json"
ORIGINAL_DISC_JSON_RELATIVE = f"{CONFIG_ROOT}/original-us-disc.json"


def target_config_dir(root: Path, target: str) -> Path:
    return root / TARGETS_ROOT / target


def target_manifest_path(root: Path, target: str) -> Path:
    return target_config_dir(root, target) / TARGET_MANIFEST_NAME


def target_symbols_path(root: Path, target: str) -> Path:
    return target_config_dir(root, target) / TARGET_SYMBOLS_NAME


def target_splat_path(root: Path, target: str) -> Path:
    return target_config_dir(root, target) / TARGET_SPLAT_NAME


def target_reviewed_path(root: Path, target: str) -> Path:
    return target_config_dir(root, target) / REVIEWED_OVERLAY_NAME


def target_reviewed_relative(target: str) -> str:
    return f"{TARGETS_ROOT}/{target}/{REVIEWED_OVERLAY_NAME}"


def target_manifest_relative(target: str) -> str:
    return f"{TARGETS_ROOT}/{target}/{TARGET_MANIFEST_NAME}"


def target_symbols_relative(target: str) -> str:
    return f"{TARGETS_ROOT}/{target}/{TARGET_SYMBOLS_NAME}"


def target_splat_relative(target: str) -> str:
    return f"{TARGETS_ROOT}/{target}/{TARGET_SPLAT_NAME}"


def shared_symbols_path(root: Path) -> Path:
    return root / SHARED_SYMBOLS_RELATIVE


def compiler_flags_path(root: Path) -> Path:
    return root / COMPILER_FLAGS_RELATIVE


def compiler_variants_path(root: Path) -> Path:
    return root / COMPILER_VARIANTS_RELATIVE


def extracted_path(root: Path, *relative: str) -> Path:
    return root.joinpath(EXTRACTED_ROOT, *relative)


TARGETS_PREFIX = f"{TARGETS_ROOT}/"
SOURCE_PREFIX = f"{SOURCE_ROOT}/"
BOF3_SOURCE_PREFIX = f"{BOF3_SOURCE_ROOT}/"
INCLUDE_PREFIX = f"{INCLUDE_ROOT}/"
OUT_PREFIX = f"{OUT_ROOT}/"
REVERSE_SNAPSHOTS_RELATIVE = f"{OUT_ROOT}/reverse/snapshots"
BUILD_PREFIX = f"{BUILD_ROOT}/"
COMPILER_GRAPH_PATH_RELATIVE = COMPILER_GRAPH_RELATIVE


@lru_cache(maxsize=1)
def repository_root() -> Path:
    """Resolve the repository root from this module's fixed depth."""
    return Path(__file__).resolve().parents[4]
