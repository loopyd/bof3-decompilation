"""Derive the complete CMake and target input closure for native checks."""

from __future__ import annotations

import json
import re
from pathlib import Path

from harness.common.inputs import file_state, relative
from harness.common.io import repo_layout, unique_object
from harness.common.paths import (
    COMPILER_CONFIG_ROOT,
    COMPILER_FLAGS_RELATIVE,
    COMPILER_VARIANTS_RELATIVE,
    INCLUDE_ROOT,
    SDK_CONFIG_ROOT,
    SOURCE_ROOT,
    SPLAT_CONFIG_RELATIVE,
    TARGETS_ROOT,
    TOOLCHAINS_CONFIG_ROOT,
    target_reviewed_relative,
)
from harness.domain.claims import manifest_source_paths
from harness.domain.includes import local_include_files
from harness.domain.manifests import load_target_manifests


def input_state(root: Path, target: str, transaction_paths: set[str]) -> dict:
    layout = repo_layout(root)
    manifest = load_target_manifests(root)[target]
    if not manifest.has_explicit_sources or manifest.companions:
        raise ValueError(
            "native postapply requires explicit sources and no companion overlays"
        )
    paths = transaction_paths | {
        manifest.binary,
        manifest.splat,
        target_reviewed_relative(target),
        "CMakeLists.txt",
        "out/catalog/emi.json",
        SPLAT_CONFIG_RELATIVE,
        COMPILER_FLAGS_RELATIVE,
        COMPILER_VARIANTS_RELATIVE,
        manifest.psyq_source,
    }
    # CMake enumerates all source claims, sources, shared headers and compiler
    # inputs. Capturing those sets also detects new/deleted glob dependencies.
    for directory, suffixes in (
        (SOURCE_ROOT, {".c", ".s", ".S", ".h", ".inc"}),
        (INCLUDE_ROOT, {".h", ".inc"}),
        (TARGETS_ROOT, {".toml", ".txt"}),
        (SDK_CONFIG_ROOT, {".txt"}),
        (COMPILER_CONFIG_ROOT, {".json", ".cmake"}),
        (
            layout.psyq_include_dir.relative_to(layout.root).as_posix(),
            {".h", ".inc"},
        ),
        ("tools/python/harness", {".py"}),
        ("third_party/splat", {".py"}),
        ("third_party/spimdisasm", {".py"}),
        (TOOLCHAINS_CONFIG_ROOT, {".toml", ".json"}),
    ):
        paths.update(
            p.relative_to(root).as_posix()
            for p in (root / directory).rglob("*")
            if p.suffix in suffixes
        )
    paths.update(
        p.relative_to(root).as_posix() for p in (root / "bin").iterdir() if p.is_file()
    )
    for directory in ("toolchains/gcc-2.7.2-psx", "toolchains/psyqo/bin"):
        paths.update(
            p.relative_to(root).as_posix()
            for p in (root / directory).iterdir()
            if p.is_file()
        )
    paths.update(
        p.relative_to(root).as_posix()
        for p in (root / "third_party/maspsx").rglob("*.py")
    )
    # CMake resolves every configured variant, even outside the selected target.
    # Refuse missing installs before build can auto-install an opted-in variant.
    variants = json.loads(
        (root / COMPILER_VARIANTS_RELATIVE).read_bytes(),
        object_pairs_hook=unique_object,
    )["candidates"]
    # ponytail: literal, single-line sets and line comments only; extend this
    # declarative ceiling explicitly, never silently ignore executable CMake.
    text = (root / COMPILER_FLAGS_RELATIVE).read_text()
    if re.search(r"#\[=*\[", text):
        raise ValueError("unsupported object-flags CMake bracket comment")
    configured = set()
    for line in text.split("\n"):
        code = line.partition("#")[0].strip(" \t")
        if not code:
            continue
        assignment = re.fullmatch(
            r"set\(BOF3_OBJ(FLAGS|COMPILER)_[A-Za-z0-9_]+[ \t]+"
            r"([^()]+)\)",
            code,
        )
        if assignment is None:
            raise ValueError("unsupported object-flags CMake assignment")
        kind, value = assignment.groups()
        pattern = (
            r"[A-Za-z0-9][A-Za-z0-9._-]*"
            if kind == "COMPILER"
            else r"-[A-Za-z0-9_,=.+-]+(?:[ \t]+-[A-Za-z0-9_,=.+-]+)*"
        )
        value = value.strip(" \t")
        if re.fullmatch(pattern, value) is None:
            raise ValueError("unsupported object-flags CMake literal")
        if kind == "COMPILER":
            configured.add(value)
    for identifier in sorted(configured):
        entries = [v for v in variants if v["id"] == identifier]
        if len(entries) != 1:
            raise ValueError("unsupported configured compiler variant")
        directory = root / "toolchains/gcc-variants" / relative(identifier)
        executable = directory / relative(entries[0]["executable_relpath"])
        if file_state(executable) is None:
            raise ValueError("configured compiler variant must already be installed")
        paths.update(
            p.relative_to(root).as_posix() for p in directory.rglob("*") if p.is_file()
        )
    import yaml

    options = yaml.safe_load((root / manifest.splat).read_text())["options"]
    maps = options.get("symbol_addrs_path", [])
    paths.update([maps] if isinstance(maps, str) else maps)
    if options.get("target_path") != manifest.binary:
        raise ValueError("Splat target binary differs from manifest")
    seeds = [root / relative(p) for p in paths if p]
    paths.update(
        p.relative_to(root).as_posix() for p in local_include_files(root, seeds)
    )
    paths.discard("")
    for p in manifest_source_paths(root, manifest):
        if file_state(p) is None:
            raise ValueError(f"missing claimed source: {p}")
    return {p: file_state(root / relative(p)) for p in sorted(paths)}
