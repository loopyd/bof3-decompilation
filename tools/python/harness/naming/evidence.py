"""Capture naming plans and pin the inputs used for native comparisons."""

from __future__ import annotations

from harness.common.paths import OUT_ROOT, SOURCE_ROOT

import hashlib
import json
from pathlib import Path
import re
import stat

from harness.build.compiler import CONFIGURATION_PATH, sanitize_identifier
from harness.domain.ids import parse_function_id


_LIMIT = 64 * 1024 * 1024
_DISCOVERY_SAMPLE_LIMIT = 32 * 1024 * 1024


def _digest(content: bytes) -> str:
    return hashlib.sha256(content).hexdigest()


def _path(root: Path, name: str, *, evidence: bool = False) -> Path:
    path = Path(name)
    if path.is_absolute():
        path = path.relative_to(root)
    if path.as_posix() != name and not Path(name).is_absolute():
        raise ValueError("preservation paths must be canonical")
    if not path.parts or any(part in ("..", ".") for part in path.parts):
        raise ValueError("preservation path leaves repository")
    result = root / path
    if result.resolve() != result or (evidence and path.parts[0] != "out"):
        raise ValueError(
            "preservation path is outside its allowed root or is a symlink"
        )
    return result


def _read(path: Path) -> bytes:
    info = path.lstat()
    if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
        raise ValueError(f"preservation input is not a single regular file: {path}")
    if info.st_size > _LIMIT:
        raise ValueError("preservation input exceeds byte bound")
    return path.read_bytes()


def _compiler_profile(root, source, content, configuration):
    from harness.build.compiler import (
        build_compiler_arguments,
        resolve_compiler_settings,
    )
    from harness.build.dependencies import validate_include_search

    settings = resolve_compiler_settings(
        source, content.decode("utf-8"), *configuration
    )
    arguments = build_compiler_arguments(root, settings.flags)
    validate_include_search(root, arguments)
    return settings, arguments


def _profile(root, source):
    from harness.build.compiler import load_compiler_configuration

    settings, arguments = _compiler_profile(
        root, source, _read(root / source), load_compiler_configuration(root)
    )
    return _resolved_profile(root, settings, arguments)


def _resolved_profile(root, settings, arguments):
    from harness.build.compiler import select_configured_compiler

    compiler = select_configured_compiler(root, settings.compiler_id).resolve(
        strict=True
    )
    return {
        "compiler": settings.compiler_id,
        "arguments": arguments[1:],
        "compiler_path": str(compiler),
        "compiler_sha256": _digest(_read(compiler)),
    }


def _json(path: Path, content: bytes | None = None) -> dict:
    def unique(pairs):
        result = {}
        for key, value in pairs:
            if key in result:
                raise ValueError(f"duplicate preservation JSON key: {key}")
            result[key] = value
        return result

    value = json.loads(
        _read(path) if content is None else content, object_pairs_hook=unique
    )
    if not isinstance(value, dict):
        raise ValueError("preservation input must be an object")
    return value


def _selectors(values, target, *, allow_empty=False):
    if (
        not isinstance(values, (list, tuple))
        or not values
        and not allow_empty
        or any(not isinstance(value, str) for value in values)
    ):
        raise ValueError("preservation requires explicit target-qualified selectors")
    parsed = [parse_function_id(value) for value in values]
    canonical = [str(value) for value in parsed]
    if any(value.target.value != target for value in parsed) or len(
        set(canonical)
    ) != len(canonical):
        raise ValueError(
            "preservation selectors are duplicate or belong to another target"
        )
    return sorted(canonical)


def _baseline(root, name, target):
    path = _path(root, name, evidence=True)
    value = _json(path)
    if (
        value.get("operation") != "naming"
        or value.get("action") != "check"
        or value.get("scope", {}).get("target") != target
        or value.get("truncated") is not False
        or not isinstance(value.get("records"), list)
    ):
        raise ValueError(
            "preservation baseline must be a complete naming check for its target"
        )
    return path, value


def _rewrite(content: bytes, preview: dict, path: str) -> bytes:
    text = content.decode("utf-8")
    for move in preview.get("renames", ()):
        text = text.replace(move["from"], move["to"])
    scope = preview["scope"]
    pattern = re.compile(
        r"(?<![A-Za-z0-9_])" + re.escape(scope["old"]) + r"(?![A-Za-z0-9_])"
    )
    text = pattern.sub(scope["new"], text)
    if path == CONFIGURATION_PATH:
        for move in preview.get("renames", ()):
            if move["from"] == preview.get("source"):
                before = sanitize_identifier(
                    Path(move["from"]).relative_to(SOURCE_ROOT).as_posix()
                )
                after = sanitize_identifier(
                    Path(move["to"]).relative_to(SOURCE_ROOT).as_posix()
                )
                text = text.replace(before, after)
    # The writer records a weak-origin append as an edit row carrying its
    # exact appended text; the line lands at the end and is never rewritten,
    # so the reconstruction appends it after the substitutions.
    for row in preview.get("edits", ()):
        if row.get("file") == path and "append" in row:
            text += row["append"]
    return text.encode("utf-8")


def _observe(root, name, watch, inputs):
    """Pin a current file or its absence before using its bytes."""
    path = _path(root, name)
    watch.add_paths({path})
    content = _read(path) if path.exists() else None
    _merge_inputs(
        inputs, {name: None if content is None else {"sha256": _digest(content)}}
    )
    return content


def _merge_inputs(inputs, observed):
    for name, state in observed.items():
        if name in inputs and inputs[name] != state:
            raise ValueError(
                f"preservation dependency changed during discovery: {name}"
            )
        inputs[name] = state


def preview_identity(report: dict) -> dict:
    """Describe the identities and finite write plan bound by a naming apply."""
    fields = (
        "operation",
        "action",
        "scope",
        "address",
        "source",
        "target_section",
        "local_data_consumer",
        "owned_aliases",
        "alias_consumers",
        "retained_callers",
        "new",
        "edits",
        "renames",
        "foreign",
        "caller_spellings",
        "refused_foreign",
        "inserts",
        "refusals",
        "shared_with",
    )
    identity = {key: report[key] for key in fields if key in report}
    for key in ("members", "records"):
        if key in report:
            identity[key] = [preview_identity(row) for row in report[key]]
    return identity


def planned_paths(report: dict) -> set[str]:
    """Return the finite edit, rename and retained caller path set, including grouped members."""
    paths = set()
    pending = [report]
    while pending:
        row = pending.pop()
        pending.extend(row.get("members", ()))
        pending.extend(row.get("records", ()))
        paths.update(row.get("retained_callers", ()))
        paths.update(item["file"] for item in row.get("edits", ()))
        for move in row.get("renames", ()):
            paths.update((move["from"], move["to"]))
    return paths


def capture_pre(root: Path, directory: Path, report: dict) -> dict:
    """Save planned bytes once without copying or recording permission bits."""
    root = root.resolve()
    destination = directory if directory.is_absolute() else root / directory
    destination = destination.resolve()
    if not destination.is_relative_to(root / OUT_ROOT):
        raise ValueError("naming PRE capture must be under repository out/")
    if not report.get("passed") or report.get("applied"):
        raise ValueError("naming PRE capture requires a successful unapplied plan")
    captured = []
    # Validate the entire finite set before creating evidence files.
    for relative in sorted(planned_paths(report)):
        path = root / relative
        if Path(relative).is_absolute() or not path.resolve().is_relative_to(root):
            raise ValueError(f"naming PRE path leaves repository: {relative}")
        if path.is_symlink():
            raise ValueError(f"naming PRE path is a symlink: {relative}")
        if not path.exists():
            captured.append((relative, None, None))
            continue
        identity = path.stat()
        if not stat.S_ISREG(identity.st_mode) or identity.st_nlink != 1:
            raise ValueError(
                f"naming PRE path is not a single regular file: {relative}"
            )
        data = path.read_bytes()
        after = path.stat()
        if (
            identity.st_ino,
            identity.st_dev,
            identity.st_size,
            identity.st_mtime_ns,
        ) != (after.st_ino, after.st_dev, after.st_size, after.st_mtime_ns):
            raise ValueError(f"naming PRE path changed during capture: {relative}")
        captured.append((relative, data, identity))
    destination.mkdir(parents=True, exist_ok=False)
    records = []
    for index, (relative, data, identity) in enumerate(captured):
        row = {"path": relative, "exists": data is not None}
        if data is not None:
            copy = destination / f"{index:04d}.bin"
            with copy.open("xb") as stream:
                stream.write(data)
            digest = hashlib.sha256(data).hexdigest()
            if hashlib.sha256(copy.read_bytes()).hexdigest() != digest:
                raise ValueError(f"naming PRE copy does not match: {relative}")
            row.update(
                bytes=len(data),
                sha256=digest,
                copy=copy.relative_to(root).as_posix(),
                inode=identity.st_ino,
                device=identity.st_dev,
                nlink=identity.st_nlink,
                is_symlink=False,
            )
        records.append(row)
    return {"directory": destination.relative_to(root).as_posix(), "files": records}


def verify_pre(root: Path, capture: dict, report: dict) -> None:
    """Refuse incomplete, changed or damaged captured inputs before an apply."""
    paths = [row["path"] for row in capture["files"]]
    if len(paths) != len(set(paths)) or set(paths) != planned_paths(report):
        raise ValueError("naming PRE paths do not match the preview plan")
    root = root.resolve()
    for row in capture["files"]:
        path = root / row["path"]
        if not path.resolve().is_relative_to(root) or path.is_symlink():
            raise ValueError(f"naming PRE path is unsafe: {row['path']}")
        if not row["exists"]:
            if path.exists():
                raise ValueError(f"naming PRE destination now exists: {row['path']}")
            continue
        copy = root / row["copy"]
        if not copy.resolve().is_relative_to(root / OUT_ROOT) or copy.is_symlink():
            raise ValueError("naming PRE copy is outside evidence storage")
        identity = path.stat()
        if not stat.S_ISREG(identity.st_mode) or identity.st_nlink != 1:
            raise ValueError(
                f"naming PRE path is not a single regular file: {row['path']}"
            )
        if (identity.st_ino, identity.st_dev) != (row["inode"], row["device"]):
            raise ValueError(f"naming PRE identity changed: {row['path']}")
        if any(
            hashlib.sha256(item.read_bytes()).hexdigest() != row["sha256"]
            for item in (path, copy)
        ):
            raise ValueError(f"naming PRE content changed: {row['path']}")
