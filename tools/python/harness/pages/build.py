"""Build a static page using an isolated checkout's fresh reverse index."""

from __future__ import annotations

import gzip
import hashlib
import json
import re
import shutil
from pathlib import Path

from harness.analysis.index import rebuild
from harness.analysis.index_snapshot import snapshot_for
from harness.analysis.project import analyze_project
from harness.analysis.snapshot import snapshot_path
from harness.domain.manifests import load_target_manifests
from harness.common.logging import emit_text
from harness.pages.export import write_snapshot

ASSETS = ("index.html", "style.css", "binary-map.js", "app.js", "bof3-logo.webp")


def prepare_index(root: Path, cache: Path) -> None:
    for target, manifest in sorted(load_target_manifests(root).items()):
        binary = root / manifest.binary
        original = cache / manifest.binary
        if not original.is_file():
            raise ValueError(
                f"missing local binary: {manifest.binary}; run just binaries"
            )
        binary.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(original, binary)
        snapshot = snapshot_path(root, target)
        original_snapshot = snapshot_path(cache, target)
        if original_snapshot.is_file():
            snapshot.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(original_snapshot, snapshot)
        try:
            snapshot_for(root, target, binary, manifest=manifest)
        except (ValueError, FileNotFoundError):
            emit_text(f"pages: refreshing snapshot {target}", flush=True)
            analyze_project(root, target)
    emit_text("pages: rebuilding reverse index for pushed commit", flush=True)
    rebuild(root)


def build_site(
    root: Path,
    output: Path,
    revision: str,
    cache: Path | None = None,
    *,
    public_inputs: str | None = None,
) -> None:
    if cache is not None:
        prepare_index(root, cache)
    output.mkdir(parents=True, exist_ok=True)
    if public_inputs is None:
        write_snapshot(root, output / "status.json", revision, media_root=cache)
    else:
        if not re.fullmatch(r"[0-9a-f]{40}", revision) or not re.fullmatch(
            r"[0-9a-f]{64}", public_inputs
        ):
            raise ValueError("invalid publication revision or input digest")
        with gzip.open(root / "web/public-status.json.gz", "rb") as stream:
            limit = 32 * 1024 * 1024
            raw = stream.read(limit + 1)
            if len(raw) > limit:
                raise ValueError("oversized public export")
            payload = json.loads(raw)
        if payload["inputs"] != public_inputs:
            raise ValueError(
                "stale public export: refresh with pages export from the source commit"
            )
        snapshot = payload["snapshot"]
        if snapshot["schema"] != "bof3.decomp-status/v3" or not snapshot["targets"]:
            raise ValueError("invalid public snapshot")
        api = payload["api"]
        if (
            api["schema"] != "bof3.api/v1"
            or api["revision"] != snapshot["revision"]
            or len(api["functions"]) != snapshot["counts"]["total"]
        ):
            raise ValueError("API catalog does not match the public snapshot")
        api["revision"] = revision
        (output / "api.json").write_text(
            json.dumps(api, separators=(",", ":")) + "\n", encoding="utf-8"
        )
        snapshot["revision"] = revision
        (output / "status.json").write_text(
            json.dumps(snapshot, separators=(",", ":")) + "\n", encoding="utf-8"
        )
    for name in ASSETS:
        shutil.copyfile(root / "web" / name, output / name)
    index = output / "index.html"
    html = index.read_text(encoding="utf-8")
    for name in ASSETS:
        if name == "index.html":
            continue
        digest = hashlib.sha256((output / name).read_bytes()).hexdigest()[:16]
        html = html.replace(f'"{name}"', f'"{name}?v={digest}"')
    index.write_text(html, encoding="utf-8")
    (output / ".nojekyll").touch()
