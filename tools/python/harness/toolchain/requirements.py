"""Shared native wrapper and reviewed PsyQ requirements for setup and diagnosis."""

from __future__ import annotations

from collections.abc import Iterable
from pathlib import Path

from harness.domain.manifests import TargetManifest

REQUIRED_TOOLS = (
    "bin/as",
    "bin/ld",
    "bin/ar",
    "bin/nm",
    "bin/objcopy",
    "bin/objdump",
    "bin/ranlib",
    "bin/strip",
)


def staged_psyq_member(root: Path, member: str) -> Path:
    path = root / "toolchains" / member
    if path.is_file() or path.suffix.upper() != ".OBJ":
        return path
    converted = path.with_name(path.stem.lower() + ".o")
    return converted if converted.is_file() else path


def psyq_members(root: Path, manifests: Iterable[TargetManifest]) -> list[Path]:
    members = {
        member
        for manifest in manifests
        for library in manifest.libraries.values()
        for member in library
        if Path(member).parts[:2] == ("psyq", "4.7")
    }
    return sorted({staged_psyq_member(root, member) for member in members})
