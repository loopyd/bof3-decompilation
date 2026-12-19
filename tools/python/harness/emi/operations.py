"""Deterministic EMI archive transfers between extracted and unpacked trees."""

from __future__ import annotations

from pathlib import Path

from harness.common.io import run_command
from harness.common.models import FrozenHarnessModel


class ArchiveTransfer(FrozenHarnessModel):
    tool_path: Path
    cwd: Path
    extracted_dir: Path
    raw_emi_dir: Path
    subcommand_prefix: tuple[str, ...] = ()

    def _run(self, operation: str, output: Path, *inputs: str) -> None:
        output.parent.mkdir(parents=True, exist_ok=True)
        run_command(
            [
                str(self.tool_path),
                *self.subcommand_prefix,
                operation,
                "--quiet",
                *inputs,
            ],
            cwd=self.cwd,
        )

    def unpack(self) -> int:
        archives = sorted(self.extracted_dir.rglob("*.EMI"))
        if not archives:
            raise RuntimeError(f"no EMI archives found under {self.extracted_dir}")
        for archive in archives:
            output = self.raw_emi_dir / archive.relative_to(
                self.extracted_dir
            ).with_suffix("")
            self._run("extract", output, "-J", "-o", str(output), str(archive))
        return len(archives)

    def pack(self) -> int:
        directories = sorted(path.parent for path in self.raw_emi_dir.rglob("emi.json"))
        if not directories:
            raise RuntimeError(
                f"no unpacked EMI manifests found under {self.raw_emi_dir}"
            )
        for directory in directories:
            relative = directory.relative_to(self.raw_emi_dir)
            output = self.extracted_dir / relative.parent / (relative.name + ".EMI")
            self._run(
                "pack",
                output,
                "-o",
                str(output),
                "-J",
                str(directory / "emi.json"),
                str(directory),
            )
        return len(directories)
