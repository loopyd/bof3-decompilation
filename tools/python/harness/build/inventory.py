"""Validate configured source topology and compiler metadata."""

from __future__ import annotations

from harness.common.paths import (
    COMPILER_VARIANTS_RELATIVE,
    BUILD_ROOT,
    COMPILER_GRAPH_RELATIVE,
)

from harness.common.paths import COMPILER_FLAGS_RELATIVE

from harness.common.paths import SOURCE_ROOT, TARGETS_ROOT

import hashlib
import json
from contextlib import closing
from dataclasses import asdict
from pathlib import Path

from harness.build.compiler import (
    parse_compiler_configuration,
    resolve_compiler_settings,
)
from harness.common.files import read_file
from harness.common.observation import PathWatch
from harness.common.paths import format_relative_path
from harness.domain import target_units
from harness.domain.cache import collect_manifest_paths
from harness.domain.tags import count_function_metadata
from harness.common.io import unique_object

_OWNERS = (
    "CMakeLists.txt",
    COMPILER_GRAPH_RELATIVE,
    "tools/python/harness/build/inventory.py",
    "tools/python/harness/build/cli.py",
    "tools/python/harness/build/compiler.py",
    "tools/python/harness/domain/functions.py",
    "tools/python/harness/domain/target_units.py",
    "tools/python/harness/domain/tags.py",
    "tools/python/harness/common/lexicon.py",
    "tools/python/harness/common/paths.py",
    "tools/python/harness/domain/cache.py",
    "tools/python/harness/common/directory.py",
    "tools/python/harness/common/files.py",
    "tools/python/harness/toolchain/gcc.py",
)
_CONFIGURATION = (
    COMPILER_FLAGS_RELATIVE,
    COMPILER_VARIANTS_RELATIVE,
)
_LIMIT = 4 * 1024 * 1024


def _list_sources(root: Path) -> list[str]:
    source_root = root / SOURCE_ROOT
    if not source_root.is_dir():
        raise ValueError("build inventory requires the source directory")
    sources = sorted(
        format_relative_path(root, path) for path in source_root.rglob("*.c")
    )
    if any(any(character in name for character in ";|\\\r\n") for name in sources):
        raise ValueError("unsupported CMake source inventory path")
    return sources


def capture_inventory(root: Path) -> dict:
    """Bind configured metadata and source classes without object reuse authority."""
    root = root.resolve()
    authored = _list_sources(root)
    manifests = collect_manifest_paths(root)
    paths = {root / name for name in [*authored, *manifests, *_OWNERS, *_CONFIGURATION]}
    paths.update((root / SOURCE_ROOT, root / TARGETS_ROOT))
    with closing(PathWatch(paths)) as watch:
        units = target_units.materialize(root)
        if units:
            watch.add_paths({root / name for name in units})
        sources = sorted(set(authored).difference(units.values()).union(units))
        configuration = {}
        configuration_text = {}
        for name in _CONFIGURATION:
            content = read_file(root, name, missing_ok=True, max_bytes=_LIMIT)
            configuration[name] = (
                hashlib.sha256(content).hexdigest() if content is not None else None
            )
            configuration_text[name] = (
                content.decode("utf-8") if content is not None else ""
            )
        flags_text = configuration_text[COMPILER_FLAGS_RELATIVE]
        flags, compilers = parse_compiler_configuration(flags_text)
        classified = {}
        profiles = {}
        for name in sources:
            content = read_file(root, name, max_bytes=_LIMIT)
            text = content.decode("utf-8")
            classified[name] = count_function_metadata(text) >= 2
            profiles[name] = asdict(
                resolve_compiler_settings(name, text, flags, compilers)
            )
        owners = {}
        for name in _OWNERS:
            owners[name] = hashlib.sha256(
                read_file(root, name, max_bytes=_LIMIT)
            ).hexdigest()
        manifest_inputs = {}
        for name in manifests:
            manifest_inputs[name] = hashlib.sha256(
                read_file(root, name, max_bytes=_LIMIT)
            ).hexdigest()
        if _list_sources(root) != authored:
            raise ValueError("build source inventory changed during classification")
        if collect_manifest_paths(root) != manifests:
            raise ValueError("build manifest inventory changed during capture")
        watch.validate()
        return {
            "schema": "bof3.build-inventory/v4",
            "sources": classified,
            "target_units": units,
            "profiles": profiles,
            "manifests": manifest_inputs,
            "configuration": configuration,
            "owners": owners,
        }


def check_inventory(root: Path, snapshot: Path, expected_sha256: str) -> None:
    """Reject stale generated topology, including restored-mtime transitions."""
    root = root.resolve()
    name = snapshot.relative_to(root).as_posix()
    with closing(PathWatch({snapshot})) as watch:
        content = read_file(root, name, max_bytes=_LIMIT)
        if hashlib.sha256(content).hexdigest() != expected_sha256:
            raise ValueError(
                "configured inventory differs from its build-graph pin; reconfigure"
            )
        try:
            document = json.loads(content, object_pairs_hook=unique_object)
        except (ValueError, RecursionError) as error:
            raise ValueError(
                "invalid configured build inventory; reconfigure"
            ) from error
        current = capture_inventory(root)
        if json.dumps(document, sort_keys=True, allow_nan=False) != json.dumps(
            current, sort_keys=True
        ):
            raise ValueError(
                "stale configured build inventory; reconfigure the build tree"
            )
        watch.validate()


def has_current_inventory(root: Path, snapshot: Path) -> bool:
    """Decide whether the frontend must regenerate its disposable configuration."""
    try:
        content = read_file(
            root, snapshot.relative_to(root).as_posix(), max_bytes=_LIMIT
        )
        check_inventory(root, snapshot, hashlib.sha256(content).hexdigest())
    except (FileNotFoundError, ValueError):
        return False
    return True


def _adapter_inventory(root: Path) -> str:
    """Run the build adapter exactly as the frontend does, and return its output."""
    import os
    import subprocess
    import sys

    environment = dict(os.environ)
    environment["PYTHONPATH"] = str(root / "tools" / "python")
    environment["PYTHONDONTWRITEBYTECODE"] = "1"
    result = subprocess.run(
        [sys.executable, "-m", "harness.build.cli", "--root", str(root), "inventory"],
        cwd=root,
        env=environment,
        text=True,
        capture_output=True,
    )
    if result.returncode != 0:
        raise RuntimeError(
            f"inventory adapter failed: {(result.stderr or result.stdout).strip()[:200]}"
        )
    return result.stdout


def refresh(root: Path, target: str | None = None) -> dict:
    """Rewrite the generated inventory, then relink one target.

    The frontend writes `build/cmake/bof3-inventory.json` at configure time. It holds
    hashes and paths rather than symbol names, so it is not what resolves a spelling;
    relinking the payload is, and this is the call that does both from current maps.
    """
    from harness.build.operations import build, cmake_target_for_directory
    from harness.domain.registry import lookup_target_manifest

    root = root.resolve()
    snapshot = root / BUILD_ROOT / "cmake" / "bof3-inventory.json"
    text = _adapter_inventory(root)
    snapshot.parent.mkdir(parents=True, exist_ok=True)
    snapshot.write_text(text if text.endswith("\n") else text + "\n", encoding="utf-8")
    linked = None
    if target is not None:
        manifest = lookup_target_manifest(root, target)
        linked = build(root, cmake_target_for_directory(manifest.source_dir)).returncode
    return {
        "snapshot": snapshot.relative_to(root).as_posix(),
        "bytes": len(text),
        "link": linked,
    }
