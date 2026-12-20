"""Build repository media binaries with their pinned host and guest tools."""

from __future__ import annotations

import os
import shutil
import subprocess
import tomllib
from pathlib import Path

from harness.common.io import RepoLayout
from harness.common.logging import emit_error, emit_text
from harness.common.paths import ORIGINAL_DISC_JSON_RELATIVE, OUT_ROOT, SOURCE_ROOT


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

    def text(self) -> str | None:
        override = os.environ.get("PSX_BOF3_TEXT")
        if override:
            return override
        source, binary = self.layout.bof3_text_src, self.layout.bof3_text_bin
        if binary.is_file():
            built = binary.stat().st_mtime_ns
            inputs = [
                source / "Cargo.toml",
                source / "Cargo.lock",
                self.layout.root / ORIGINAL_DISC_JSON_RELATIVE,
            ]
            inputs.extend((source / SOURCE_ROOT).rglob("*.rs"))
            inputs.extend((source / "data").rglob("*.json"))
            if all(
                path.is_file() and path.stat().st_mtime_ns <= built for path in inputs
            ):
                return str(binary)
        if shutil.which("cargo") is None:
            emit_error(
                "cargo: command not found; install a Rust toolchain, or run `just setup`"
            )
            return None
        result = self._cargo([], source, binary.parent.parent, offline=False)
        if result.returncode or not binary.is_file():
            emit_error(
                "bof3-text build failed: run `just setup`, or `cargo build --release --manifest-path tools/rust/bof3-text/Cargo.toml`, then retry"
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
        if result.returncode or not binary.is_file():
            raise RuntimeError("textures build failed: " + result.stderr.strip())
        return binary

    def diagnose_textures(self) -> str:
        layout = self.layout
        binary = layout.bof3_textures_bin
        if not binary.is_file():
            raise RuntimeError(
                "missing texture executable; run bin/harness textures build"
            )
        built = binary.stat().st_mtime_ns
        inputs = [layout.root / ORIGINAL_DISC_JSON_RELATIVE]
        for root in (layout.bof3_textures_src, layout.emi_ex_src):
            inputs.extend((root / SOURCE_ROOT).rglob("*.rs"))
            inputs.extend(
                root / name
                for name in ("Cargo.toml", "Cargo.lock", "rust-toolchain.toml")
                if (root / name).is_file()
            )
        if any(path.stat().st_mtime_ns > built for path in inputs):
            raise RuntimeError(
                "texture sources are newer than the executable; run bin/harness textures build"
            )
        missing = [
            name
            for name in ("rustup", "ffmpeg", "zip", "unzip")
            if shutil.which(name) is None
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
        return f"{binary.relative_to(layout.root)}, Rust {channel}, ffmpeg, zip, unzip"
