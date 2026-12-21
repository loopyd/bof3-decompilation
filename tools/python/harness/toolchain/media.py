"""Build repository media binaries with their pinned host and guest tools."""

from __future__ import annotations

import os
import shlex
import shutil
import subprocess
import tomllib
from pathlib import Path

from harness.common.io import RepoLayout
from harness.common.logging import emit_error, emit_text
from harness.common.paths import ORIGINAL_DISC_JSON_RELATIVE, OUT_ROOT, SOURCE_ROOT


def _crate_inputs(root: Path) -> list[Path]:
    return [root / "Cargo.toml", *(root / SOURCE_ROOT).rglob("*.rs")]


def _current(product: Path, inputs: list[Path]) -> bool:
    if not product.is_file():
        return False
    built = product.stat().st_mtime_ns
    depfile = product.with_suffix(".d")
    checked = built
    compiled = set(inputs)
    if depfile.is_file():
        checked = max(built, depfile.stat().st_mtime_ns)
        try:
            target, *sources = shlex.split(depfile.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            return False
        if target != f"{product}:" or not sources:
            return False
        compiled = {Path(os.path.normpath(path)) for path in sources}
        if not compiled.issubset(inputs):
            return False
    for path in inputs:
        if path.suffix == ".rs" and path not in compiled:
            continue
        timestamp = checked if path.suffix in {".toml", ".lock"} else built
        if not path.is_file() or path.stat().st_mtime_ns > timestamp:
            return False
    return True


class MediaBuilder:
    def __init__(self, layout: RepoLayout) -> None:
        self.layout = layout

    def _run(self, command: list[str]) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            command, cwd=self.layout.root, check=False, capture_output=True, text=True
        )

    def _cargo(
        self, prefix: list[str], source: Path, target: Path, *, offline: bool
    ) -> subprocess.CompletedProcess[str]:
        return self._run(
            [
                *prefix,
                "cargo",
                "build",
                *(["--offline"] if offline else []),
                "--locked",
                "--release",
                "--manifest-path",
                str(source / "Cargo.toml"),
                "--target-dir",
                str(target),
            ]
        )

    def _texture_library_inputs(self) -> list[Path]:
        workspace = self.layout.bof3_textures_src
        return [
            self.layout.root / ORIGINAL_DISC_JSON_RELATIVE,
            workspace / "Cargo.toml",
            workspace / "rust-toolchain.toml",
            *_crate_inputs(workspace / "crates" / "bof3-textures"),
            *_crate_inputs(self.layout.emi_ex_src),
        ]

    def text(self) -> str | None:
        override = os.environ.get("PSX_BOF3_TEXT")
        if override:
            return override
        source, binary = self.layout.bof3_text_src, self.layout.bof3_text_bin
        inputs = [
            source / "Cargo.lock",
            *_crate_inputs(source),
            *(source / "data").rglob("*.json"),
            *self._texture_library_inputs(),
        ]
        if _current(binary, inputs):
            return str(binary)
        if shutil.which("cargo") is None:
            emit_error("Building bof3-text requires Cargo and Rust 1.98 or later.")
            return None
        result = self._cargo([], source, binary.parent.parent, offline=False)
        if result.returncode or not binary.is_file():
            emit_error(
                "bof3-text build failed. Retry with `cargo build --locked --release "
                "--manifest-path tools/rust/bof3-text/Cargo.toml "
                "--target-dir build/tools/rust/bof3-text`."
            )
            if result.stderr.strip():
                emit_error(result.stderr.strip()[-800:])
            return None
        return str(binary)

    def audio(self) -> Path | None:
        mise = shutil.which("mise")
        if mise is None:
            emit_error("bof3-audio build requires mise and the project Rust toolchain")
            return None
        source = self.layout.bof3_audio_src
        config = source / "mise.toml"
        if not config.is_file():
            emit_error(
                f"bof3-audio build requires its project toolchain config: {config}"
            )
            return None
        make = shutil.which("make")
        driver = source / "driver"
        if make is None or not (driver / "Makefile").is_file():
            emit_error(
                "bof3-audio build requires make and the authored driver Makefile"
            )
            return None
        target = self.layout.root / OUT_ROOT / "audio"
        binary = target / "release" / "bof3-audio"
        result = self._cargo(
            [mise, "-C", str(source), "exec", "--"], source, target, offline=False
        )
        if result.returncode or not binary.is_file():
            emit_text(result.stdout, end="")
            emit_error(result.stderr, end="")
            emit_error(
                "bof3-audio build failed: inspect mise/Cargo diagnostics and the project toolchain"
            )
            return None
        result = self._run([make, "-C", str(driver), "bof3-audio-driver"])
        if result.returncode or not all(
            (target / "driver" / name).is_file()
            for name in ("kernel.bin", "kernel.sym", "kernel.json")
        ):
            emit_text(result.stdout, end="")
            emit_error(result.stderr, end="")
            emit_error(
                "bof3-audio driver build failed: inspect make diagnostics and the MIPS binutils toolchain"
            )
            return None
        return binary

    def _texture_channel(self) -> str:
        config = self.layout.bof3_textures_src / "rust-toolchain.toml"
        return tomllib.loads(config.read_text(encoding="utf-8"))["toolchain"]["channel"]

    def _check_texture_products(self) -> None:
        workspace = self.layout.bof3_textures_src
        binary = self.layout.bof3_textures_bin
        capi = workspace / "crates" / "bof3-textures-capi"
        header = capi / "include" / "bof3textures.h"
        common = [workspace / "Cargo.lock", *self._texture_library_inputs()]
        products = {
            binary.parent / "libbof3_textures.rlib": common,
            binary.parent / "libbof3textures.a": [
                *common,
                *_crate_inputs(capi),
                header,
            ],
            binary: [
                *common,
                *_crate_inputs(workspace / "crates" / "bof3-textures-cli"),
            ],
        }
        issues = []
        if not header.is_file():
            issues.append(f"missing header {header.relative_to(self.layout.root)}")
        for product, inputs in products.items():
            if not product.is_file():
                issues.append(f"missing {product.name}")
            elif not _current(product, inputs):
                issues.append(f"stale {product.name}")
        if issues:
            raise RuntimeError(
                "texture build: "
                + ", ".join(issues)
                + "; run bin/harness textures build"
            )

    def textures(self) -> Path:
        rustup = shutil.which("rustup")
        if rustup is None:
            raise RuntimeError(
                "textures requires rustup and its declared installed Rust toolchain"
            )
        binary = self.layout.bof3_textures_bin
        result = self._cargo(
            [rustup, "run", self._texture_channel()],
            self.layout.bof3_textures_src,
            binary.parent.parent,
            offline=True,
        )
        if result.returncode:
            raise RuntimeError("textures build failed: " + result.stderr.strip())
        self._check_texture_products()
        return binary

    def diagnose_textures(self) -> str:
        layout = self.layout
        binary = layout.bof3_textures_bin
        self._check_texture_products()
        missing = [
            name for name in ("rustup", "zip", "unzip") if shutil.which(name) is None
        ]
        if missing:
            raise RuntimeError("missing texture prerequisites: " + ", ".join(missing))
        channel = self._texture_channel()
        for command in (
            ["rustup", "run", channel, "rustc", "--version"],
            [str(binary), "--help"],
        ):
            result = self._run(command)
            if result.returncode:
                raise RuntimeError(
                    result.stderr.strip() or "texture prerequisite check failed"
                )
        return (
            f"{binary.relative_to(layout.root)}, libbof3_textures.rlib, "
            f"libbof3textures.a, bof3textures.h, Rust {channel}, zip, unzip"
        )
