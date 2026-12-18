"""Variant catalog schema, validator, and resolver for per-object compiler profiles."""

from __future__ import annotations

from harness.common.paths import compiler_variants_path

import json
from collections.abc import Mapping
import platform as _platform
import re
import subprocess
import sys
from pathlib import Path
from typing import Any
from ..common.io import RepoLayout
from .gcc_archive import (
    install_archive,
    verify_installed,
)


class CompilerVariant:
    """A single historical GCC compiler variant entry.

    Plain attributes mirror the validated catalog fields; install and verify
    behavior is shared by every concrete variant.
    """

    def __init__(self, entry: Mapping[str, str]) -> None:
        self.id = entry["id"]
        self.label = entry["label"]
        self.url = entry["url"]
        self.checksum = entry["checksum"]
        self.archive_name = entry["archive_name"]
        self.host = entry["host"]
        self.identity = entry["identity"]
        self.executable_relpath = entry["executable_relpath"]

    def install(self, layout: RepoLayout, *, force: bool = False) -> str:
        """Download, verify digest, and install this variant."""
        check_host_compatible(self.host)
        return install_archive(
            layout,
            archive_name=self.archive_name,
            url=self.url,
            checksum=self.checksum,
            dest=self.install_path(layout),
            executable_relpath=self.executable_relpath,
            expected_identity=self.identity,
            label=f"variant {self.id}",
            force=force,
        )

    def install_path(self, layout: RepoLayout) -> Path:
        """Where this variant installs relative to the toolchains directory."""
        return layout.gcc_variants_root / self.id

    def verify(self, layout: RepoLayout) -> str:
        """Verify the installed variant: file exists, within root, identity matches."""
        check_host_compatible(self.host)
        return verify_installed(
            dest=self.install_path(layout),
            executable_relpath=self.executable_relpath,
            expected_identity=self.identity,
            label=self.label,
        )

    def verify_identity(self, layout: RepoLayout) -> str:
        """Verify the installed binary's --version output contains expected text."""
        exe = self.install_path(layout) / self.executable_relpath
        if not exe.is_file():
            raise FileNotFoundError(f"missing {self.id}: {exe} not found")
        result = subprocess.run(
            [str(exe), "--version"],
            capture_output=True,
            text=True,
        )
        if result.returncode != 0:
            raise RuntimeError(f"{self.id}: gcc --version exited {result.returncode}")
        return result.stdout.strip()


class EmptyCatalog(CompilerVariant):
    """Sentinel indicating no valid candidates exist in the catalog."""

    id = "none"
    label = "No variant"
    url = ""
    checksum = ""
    archive_name = ""
    host = ""
    identity = ""
    executable_relpath = ""

    def __init__(self) -> None:
        """The sentinel has no catalog entry."""

    def install(self, layout: RepoLayout, *, force: bool = False) -> str:
        raise RuntimeError("empty catalog has no package to install")

    def install_path(self, layout: RepoLayout) -> Path:
        return Path("/dev/null")

    def verify(self, layout: RepoLayout) -> str:
        return "empty catalog"

    def verify_identity(self, layout: RepoLayout) -> str:
        raise RuntimeError("empty catalog has no binary to verify")


_SCHEMA = "harness.compiler-variants/v1"
_ALLOWED_ROOT_KEYS = {"schema", "note", "candidates"}
_REQUIRED_FIELDS = {
    "id",
    "label",
    "url",
    "checksum",
    "archive_name",
    "license",
    "source",
    "host",
    "identity",
    "assembler",
    "executable_relpath",
}
_SAFE_ID_RE = re.compile(r"^[a-zA-Z0-9][a-zA-Z0-9._-]*$")
_SAFE_RELPATH_RE = re.compile(r"^[a-zA-Z0-9_][-a-zA-Z0-9_./]*$")
_HOST_RE = re.compile(r"^(linux|darwin|win32)-(x86_64|i686|aarch64|arm64|amd64)$")


def _reject_extra_keys(obj: dict[str, Any], allowed: set[str], label: str) -> None:
    extras = set(obj.keys()) - allowed
    if extras:
        raise ValueError(f"{label}: unexpected keys: {sorted(extras)}")


def _validate_entry(entry: dict[str, Any]) -> None:
    missing = _REQUIRED_FIELDS - set(entry.keys())
    if missing:
        raise ValueError(f"variant entry missing required fields: {sorted(missing)}")
    _reject_extra_keys(entry, _REQUIRED_FIELDS, "variant entry")
    if not isinstance(entry["id"], str) or not entry["id"]:
        raise ValueError("variant 'id' must be a non-empty string")
    if not _SAFE_ID_RE.match(entry["id"]):
        raise ValueError(
            f"variant 'id' {entry['id']!r} contains unsafe characters; "
            f"use only [a-zA-Z0-9._-]"
        )
    if not isinstance(entry["label"], str) or not entry["label"]:
        raise ValueError("variant 'label' must be a non-empty string")
    if not isinstance(entry["url"], str) or not entry["url"]:
        raise ValueError("variant 'url' must be a non-empty string")
    if not entry["url"].startswith("https://"):
        raise ValueError("variant 'url' must start with https://")
    if not isinstance(entry["checksum"], str) or not entry["checksum"]:
        raise ValueError("variant 'checksum' must be a non-empty string")
    if not entry["checksum"].startswith("sha256:"):
        raise ValueError("variant 'checksum' must start with 'sha256:'")
    hex_part = entry["checksum"][len("sha256:") :]
    if not re.match(r"^[0-9a-f]{64}$", hex_part):
        raise ValueError(
            "variant 'checksum' must contain exactly 64 lowercase hex digits"
        )
    if not isinstance(entry["archive_name"], str) or not entry["archive_name"]:
        raise ValueError("variant 'archive_name' must be a non-empty string")
    if "/" in entry["archive_name"] or entry["archive_name"] in (".", ".."):
        raise ValueError("variant 'archive_name' must be a plain basename")
    if not isinstance(entry.get("license", ""), str) or not entry["license"]:
        raise ValueError("variant 'license' must be a non-empty string")
    if not isinstance(entry.get("source", ""), str) or not entry["source"]:
        raise ValueError("variant 'source' must be a non-empty string")
    if not entry["source"].startswith("https://"):
        raise ValueError("variant 'source' must start with https://")
    if not isinstance(entry.get("host", ""), str) or not entry["host"]:
        raise ValueError("variant 'host' must be a non-empty string")
    if not _HOST_RE.match(entry["host"]):
        raise ValueError(f"invalid host format {entry['host']!r}; expected <os>-<arch>")
    if not isinstance(entry.get("identity", ""), str) or not entry["identity"]:
        raise ValueError("variant 'identity' must be a non-empty string")
    if not isinstance(entry.get("assembler", ""), str) or not entry["assembler"]:
        raise ValueError("variant 'assembler' must be a non-empty string")
    if (
        not isinstance(entry.get("executable_relpath", ""), str)
        or not entry["executable_relpath"]
    ):
        raise ValueError("variant 'executable_relpath' must be a non-empty string")
    if entry["executable_relpath"].startswith("/"):
        raise ValueError("variant 'executable_relpath' must be relative (no leading /)")
    if ".." in Path(entry["executable_relpath"]).parts:
        raise ValueError("variant 'executable_relpath' must not contain '..'")
    if not _SAFE_RELPATH_RE.match(entry["executable_relpath"]):
        raise ValueError(
            f"variant 'executable_relpath' {entry['executable_relpath']!r} contains "
            f"unsafe characters; use only [-a-zA-Z0-9_./]"
        )


def check_host_compatible(host: str) -> None:
    """Verify the declared host matches the running platform (OS and arch).

    Normalizes obvious aliases (amd64 == x86_64, arm64 == aarch64) before
    comparing; rejects any OS or architecture mismatch.
    """
    if not _HOST_RE.match(host):
        raise ValueError(f"invalid host format {host!r}; expected <os>-<arch>")
    sys_os = {"linux": "linux", "darwin": "darwin", "win32": "win32"}.get(sys.platform)
    if sys_os is None:
        raise RuntimeError(f"unsupported platform: {sys.platform}")
    arch_alias = {"amd64": "x86_64", "arm64": "aarch64"}
    machine = _platform.machine().lower()
    sys_arch = arch_alias.get(machine, machine)
    declared_os, declared_arch = host.split("-", 1)
    declared_arch = arch_alias.get(declared_arch, declared_arch)
    if sys_os != declared_os or sys_arch != declared_arch:
        raise RuntimeError(
            f"host mismatch: declared {host!r}, running {sys_os}-{sys_arch}"
        )


def resolve_variant(layout: RepoLayout, variant: CompilerVariant) -> str:
    """Resolve a verified installed GCC without downloading or installing it."""
    check_host_compatible(variant.host)
    dest = variant.install_path(layout)
    exe = dest / variant.executable_relpath
    if exe.is_file():
        variant.verify(layout)
        return str(exe.resolve())
    if dest.exists():
        raise RuntimeError(
            f"{variant.id}: existing installation at {dest} is corrupt or "
            f"incomplete; run `bin/harness build variants install --force {variant.id}`"
        )
    raise FileNotFoundError(
        f"missing compiler variant {variant.id}; "
        f"explicit installation required: bin/harness build variants install {variant.id}"
    )


def lookup_variant(layout: RepoLayout, compiler_id: str) -> CompilerVariant:
    """Look up a specific compiler ID from the catalog.

    Returns the matching variant or raises ValueError if not found.
    """
    return select_variant(load_variants(layout, validate=True), compiler_id)


def select_variant(
    variants: list[CompilerVariant], compiler_id: str
) -> CompilerVariant:
    """Select an explicit compiler ID from supplied variants without file access."""
    for variant in variants:
        if variant.id == compiler_id:
            return variant
    raise ValueError(f"compiler variant {compiler_id!r} not found in catalog")


def load_variants(
    layout: RepoLayout, *, validate: bool = True
) -> list[CompilerVariant]:
    """Load and validate the variant catalog.

    Returns an empty list when the catalog is valid but has no candidates.
    Raises ValueError on schema violation.
    """
    path = compiler_variants_path(layout.root)
    if not path.is_file():
        return []
    return parse_variants(path.read_text(encoding="utf-8"), validate=validate)


def parse_variants(text: str, *, validate: bool = True) -> list[CompilerVariant]:
    """Parse the supplied catalog using the file loader's validation policy."""
    payload = json.loads(text)
    if not isinstance(payload, dict):
        raise ValueError("catalog root must be a JSON object")
    _reject_extra_keys(payload, _ALLOWED_ROOT_KEYS, "catalog root")
    if payload.get("schema") != _SCHEMA:
        raise ValueError(f"expected schema {_SCHEMA}, got {payload.get('schema')}")
    note = payload.get("note")
    if note is not None:
        if not isinstance(note, list):
            raise ValueError("catalog 'note' must be a list")
        for index, item in enumerate(note):
            if not isinstance(item, str):
                raise ValueError(f"catalog 'note[{index}]' must be a string")
    entries = payload.get("candidates", [])
    if not isinstance(entries, list):
        raise ValueError("catalog 'candidates' must be a list")
    if validate:
        seen_ids: set[str] = set()
        for entry in entries:
            _validate_entry(entry)
            compiler_id = entry["id"]
            if compiler_id in seen_ids:
                raise ValueError(f"duplicate variant ID: {compiler_id!r}")
            seen_ids.add(compiler_id)
    return [CompilerVariant(entry) for entry in entries]
