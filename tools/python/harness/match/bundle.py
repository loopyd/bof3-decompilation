"""Materialize the normalized asm-differ bundle and adapter settings.

Renamed from ``asm_differ`` because the external differ tool owns
``toolchain/asm_differ.py``; this module only writes the adapter artifact.
"""

from __future__ import annotations

from harness.common.paths import SOURCE_PREFIX, OUT_ROOT

import html
import json
from pathlib import Path
import shutil
from typing import Any


def write_bundle(
    root: Path,
    payload: dict[str, Any],
    *,
    target: str | None = None,
    html_output: bool = False,
    directory: Path | None = None,
) -> Path:
    """Materialize the normalized diff and adapter settings under ``out``."""

    root = root.resolve()
    function = str(payload["function"])
    address = str(payload["address"]).removeprefix("0x")
    if target is None:
        source_path = Path(str(payload["source"]))
        from ..domain.sources import owning_manifest

        manifest = owning_manifest(root, source_path)
        if manifest is not None:
            owner = manifest.id.value
        else:
            try:
                source_parent = source_path.parent.relative_to(root).as_posix()
            except ValueError:
                source_parent = source_path.parent.name
            owner = source_parent.removeprefix(SOURCE_PREFIX)
    else:
        owner = target
    bundle = directory or root / OUT_ROOT / "matching" / owner / function / "asm-differ"
    if directory is not None and (
        not directory.is_relative_to(root / OUT_ROOT)
        or directory.resolve() != directory
    ):
        raise ValueError("adapter bundle requires a canonical out/ directory")
    bundle.mkdir(parents=True, exist_ok=True)
    outputs = payload["outputs"]
    for source_name, destination_name in (
        ("original", "original.s"),
        ("current", "current.s"),
        ("diff", "diff.txt"),
    ):
        source = Path(outputs[source_name])
        if source.is_file():
            shutil.copyfile(source, bundle / destination_name)
    settings = {
        "schema": "harness.asm-differ/v1",
        "architecture": "mipsel",
        "function": function,
        "address": f"0x{address}",
        "expected": str((bundle / "original.s").relative_to(root)),
        "current": str((bundle / "current.s").relative_to(root)),
        "build_command": "harness diff",
        "watched_sources": [payload["source"]],
    }
    (bundle / "diff_settings.py").write_text(
        "# Generated adapter settings for third_party/asm-differ.\n"
        + "SETTINGS = "
        + repr(settings)
        + "\n",
        encoding="utf-8",
    )
    (bundle / "asm-differ.json").write_text(
        json.dumps(settings, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    summary = dict(payload)
    summary["adapter"] = "asm-differ"
    summary["adapter_bundle"] = str(bundle.relative_to(root))
    (bundle / "summary.json").write_text(
        json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    if html_output:
        diff_path = bundle / "diff.txt"
        content = (
            html.escape(diff_path.read_text(encoding="utf-8"))
            if diff_path.is_file()
            else ""
        )
        (bundle / "diff.html").write_text(f"<pre>{content}</pre>\n", encoding="utf-8")
    return bundle
