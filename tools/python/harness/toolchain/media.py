"""Build and diagnose the repository's pinned, offline Rust media workspaces."""

from __future__ import annotations

import json
import os
from pathlib import Path
import shlex
import shutil
import stat
import subprocess
import tomllib

from harness.common.io import MediaPaths, RepoLayout, file_sha256
from harness.common.paths import ORIGINAL_DISC_JSON_RELATIVE

RUST_CHANNEL = "1.98.1"
GUEST_FILES = {
    "image_sha256": "kernel.bin",
    "symbols_sha256": "kernel.sym",
    "manifest_sha256": "kernel.json",
}


def _read_dependencies(product: Path) -> set[Path]:
    depfile = product.with_suffix(".d")
    if not depfile.is_file() or depfile.is_symlink():
        raise ValueError(f"missing or unsafe dependency file {depfile.name}")
    target, _, sources = depfile.read_text(encoding="utf-8").partition(": ")
    if target.replace("\\ ", " ") != str(product) or not sources.strip():
        raise ValueError(f"inconsistent dependency file {depfile.name}")
    names = (
        shlex.split(sources)
        if any(char in sources for char in "\\\"'")
        else sources.split()
    )
    return {Path(os.path.normpath(name)) for name in names}


def _require_current(
    product: Path, expected: set[Path], manifests: set[Path]
) -> set[Path]:
    compiled = _read_dependencies(product)
    if missing := expected - compiled:
        raise ValueError(f"incomplete dependencies, missing {min(missing)}")
    built = product.stat().st_mtime_ns
    checked = product.with_suffix(".d").stat().st_mtime_ns
    for path in manifests:
        if not path.is_file() or path.stat().st_mtime_ns > checked:
            raise ValueError(f"changed or missing {path}")
    for path in compiled:
        if not path.is_absolute():
            raise ValueError(f"changed or missing {path}")
        try:
            observed = path.stat()
        except (FileNotFoundError, NotADirectoryError) as error:
            raise ValueError(f"changed or missing {path}") from error
        if observed.st_mtime_ns > built:
            raise ValueError(f"changed or missing {path}")
        if stat.S_ISDIR(observed.st_mode):
            if path.name not in {"audio", "kernel"} or path.parent.name != "driver":
                raise ValueError(f"unexpected dependency directory {path}")
            for source in path.iterdir():
                if source.suffix in {".s", ".ld"} and source.stat().st_mtime_ns > built:
                    raise ValueError(f"changed {source}")
    return compiled


def _read_guest_inputs(paths: MediaPaths, dependencies: set[Path]) -> Path:
    directories = {
        path.parent
        for path in dependencies
        if path.name == "kernel.bin"
        and path.is_relative_to(paths.binary.parent / "build")
    }
    if len(directories) != 1:
        raise ValueError("missing or ambiguous embedded driver inputs")
    directory = directories.pop()
    if any(directory / name not in dependencies for name in GUEST_FILES.values()):
        raise ValueError("incomplete embedded driver inputs")
    return directory


def _require_tool(name: str) -> str:
    tool = shutil.which(name)
    if tool is None:
        raise RuntimeError(f"missing prerequisite {name}")
    return tool


class MediaBuilder:
    def __init__(self, layout: RepoLayout) -> None:
        self.layout = layout

    def _run(self, command: list[str]) -> str:
        result = subprocess.run(
            command, cwd=self.layout.root, check=False, capture_output=True, text=True
        )
        if result.returncode:
            diagnostics = "\n".join(
                item.strip() for item in (result.stdout, result.stderr) if item.strip()
            )
            raise RuntimeError(
                f"{command[0]} failed ({result.returncode}): {diagnostics}"
            )
        return result.stdout

    def _toolchain(self, paths: MediaPaths) -> list[str]:
        config = paths.source / "rust-toolchain.toml"
        pin = tomllib.loads(config.read_text(encoding="utf-8")).get("toolchain")
        if not isinstance(pin, dict) or pin.get("channel") != RUST_CHANNEL:
            raise ValueError(f"expected installed Rust {RUST_CHANNEL} in {config}")
        return [_require_tool("rustup"), "run", RUST_CHANNEL]

    def _check_products(self, paths: MediaPaths) -> Path | None:
        workspace = paths.source
        library = workspace / "crates" / workspace.name
        cli = library.with_name(f"{workspace.name}-cli")
        capi = library.with_name(f"{workspace.name}-capi")
        manifests = {
            workspace / "Cargo.toml",
            workspace / "Cargo.lock",
            workspace / "rust-toolchain.toml",
            library / "Cargo.toml",
            self.layout.emi_ex_src / "Cargo.toml",
        }
        common = {
            library / "src/lib.rs",
            self.layout.emi_ex_src / "src/lib.rs",
            self.layout.root / ORIGINAL_DISC_JSON_RELATIVE,
        }
        binary = {cli / "src/main.rs", workspace.parent / "media_package.rs"}
        if workspace.name == "bof3-audio":
            common.update(
                {
                    library / "build.rs",
                    library / "src/catalog/music.json",
                    workspace / "driver/Makefile",
                    workspace / "driver/kernel",
                    workspace / "driver/audio",
                }
            )
        if workspace.name in {"bof3-text", "bof3-textures", "bof3-objects"}:
            geometry = self.layout.media("textures").source / "crates/bof3-geometry"
            manifests.add(geometry / "Cargo.toml")
            common.add(geometry / "src/lib.rs")
        if workspace.name in {"bof3-text", "bof3-objects"}:
            textures = self.layout.media("textures").source
            classifier = textures / "crates/bof3-textures"
            manifests.update({textures / "Cargo.toml", classifier / "Cargo.toml"})
            common.add(classifier / "src/lib.rs")
            if workspace.name == "bof3-text":
                common.add(workspace / "data/payload-inventory.json")
            binary.add(textures / "crates/bof3-textures-cli/src/source_package.rs")
        products = {
            paths.library: (common, manifests),
            paths.archive: (
                common | {capi / "src/lib.rs", paths.header},
                manifests | {capi / "Cargo.toml"},
            ),
            paths.binary: (common | binary, manifests | {cli / "Cargo.toml"}),
        }
        issues = []
        if not paths.header.is_file() or paths.header.is_symlink():
            issues.append(f"missing or unsafe header {paths.header}")
        guest = None
        library_inputs = set()
        for product, (inputs, metadata) in products.items():
            if not product.is_file() or product.is_symlink():
                issues.append(f"missing or unsafe {product.name}")
                continue
            try:
                if product != paths.binary:
                    with product.open("rb") as stream:
                        if stream.read(8) != b"!<arch>\n":
                            raise ValueError("invalid library archive")
                deps = _require_current(product, inputs | library_inputs, metadata)
                if product == paths.library:
                    library_inputs = deps
                if workspace.name == "bof3-audio":
                    directory = _read_guest_inputs(paths, deps)
                    if guest is not None and directory != guest:
                        raise ValueError("inconsistent embedded driver inputs")
                    guest = directory
            except (OSError, ValueError) as exc:
                issues.append(f"stale {product.name} ({exc})")
        if issues:
            component = workspace.name.removeprefix("bof3-")
            raise RuntimeError(
                f'{", ".join(issues)}. Run bin/harness with [{{"{component} build":{{}}}}]'
            )
        return guest

    def build(self, component: str) -> MediaPaths:
        paths = self.layout.media(component)
        self._run(
            [
                *self._toolchain(paths),
                "cargo",
                "build",
                "--offline",
                "--locked",
                "--release",
                "--workspace",
                "--manifest-path",
                str(paths.source / "Cargo.toml"),
                "--target-dir",
                str(paths.target),
            ]
        )
        self._check_products(paths)
        return paths

    def executable(self, component: str) -> Path:
        paths = self.layout.media(component)
        try:
            self._check_products(paths)
        except RuntimeError:
            paths = self.build(component)
        return paths.binary

    def _guest_tools(self, driver: Path) -> dict[str, str]:
        prefix = os.environ.get(
            "CROSS_COMPILE",
            str(self.layout.psyqo_toolchain_root / "bin/mipsel-none-elf-"),
        )
        tools = {}
        for tool in ("as", "ld", "nm", "objcopy"):
            name = tool.upper()
            path = os.environ.get(name, prefix + tool)
            if "/" in path and not Path(path).is_absolute():
                path = str(driver / path)
            tools[name] = _require_tool(path)
        return tools

    def export_driver(self) -> Path:
        driver = self.layout.media("audio").source / "driver"
        output = self.layout.out_dir / "audio/driver"
        tools = self._guest_tools(driver)
        self._run(
            [
                _require_tool("make"),
                "-C",
                str(driver),
                "--always-make",
                "bof3-audio-driver",
                f"OUT={output}",
                *(f"{key}={value}" for key, value in tools.items()),
            ]
        )
        if any(not (output / name).is_file() for name in GUEST_FILES.values()):
            raise RuntimeError(f"audio guest export incomplete at {output}")
        return output

    def _diagnose_guest(self, paths: MediaPaths, guest: Path) -> str:
        _require_tool("make")
        _require_tool("sha256sum")
        self._guest_tools(paths.source / "driver")
        report = json.loads(self._run([str(paths.binary), "doctor", "--json"]))
        if (
            not isinstance(report, dict)
            or report.get("schema") != "bof3.audio-doctor/v1"
        ):
            raise ValueError("unexpected audio doctor report")
        driver = report.get("driver")
        if (
            not isinstance(driver, dict)
            or driver.get("schema") != "bof3.audio-startup/v1"
            or driver.get("abi") != "mips1-le-o32"
            or driver.get("image_bytes") != (guest / "kernel.bin").stat().st_size
        ):
            raise ValueError("invalid embedded driver identity")
        identities = []
        for key, name in GUEST_FILES.items():
            digest = file_sha256(guest / name)
            if driver.get(key) != digest:
                raise ValueError(f"embedded driver {name} identity mismatch")
            identities.append(f"{name} SHA256={digest}")
        return ", ".join(identities)

    def diagnose(self, component: str) -> str:
        paths = self.layout.media(component)
        guest = self._check_products(paths)
        toolchain = self._toolchain(paths)
        for name in ("zip", "unzip"):
            _require_tool(name)
        for name in ("rustc", "cargo"):
            version = self._run([*toolchain, name, "--version"])
            if not version.startswith(f"{name} {RUST_CHANNEL}"):
                raise RuntimeError(f"{name} does not match Rust {RUST_CHANNEL}")
        self._run([str(paths.binary), "--help"])
        details = [
            *(str(path.relative_to(self.layout.root)) for path in paths.products),
            f"Rust {RUST_CHANNEL}",
            "zip",
            "unzip",
        ]
        if guest is not None:
            details.append(self._diagnose_guest(paths, guest))
        return ", ".join(details)
