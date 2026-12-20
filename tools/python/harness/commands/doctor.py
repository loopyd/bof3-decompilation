"""Validate that the local reverse-engineering setup is ready to use."""

from __future__ import annotations

import argparse
import json
import subprocess
import tempfile
import tomllib
from pathlib import Path

from harness.common.cli import (
    Check,
    add_root_argument,
    register_check,
    render_task,
    run_main,
)

from harness.common.logging import emit_text

from ..build.compiler import load_object_compilers
from ..domain.manifests import load_target_manifests
from ..common.io import repo_layout
from ..toolchain import managed_lifecycle
from ..toolchain.bios import BiosToolchain
from ..toolchain.disc import DiscToolchain
from ..toolchain.psyq import PsyqToolchain
from ..toolchain.pcsx import PcsxReduxToolchain
from ..toolchain.sdl import SdlToolchain
from ..toolchain.requirements import REQUIRED_TOOLS, psyq_members

TASKS: list[Check[Path]] = []


def _require(root: Path, paths: tuple[Path, ...]) -> str:
    missing = [str(path.relative_to(root)) for path in paths if not path.exists()]
    if missing:
        raise FileNotFoundError(", ".join(missing))
    return f"{len(paths)} present"


@register_check("toolchain", TASKS)
def _toolchain(root: Path) -> str:
    from ..toolchain.gcc_variants import lookup_variant

    layout = repo_layout(root)
    labels = list(managed_lifecycle(layout, verify_only=True))

    # Inspect compiler variants only when BOF3_OBJCOMPILER_ selections exist.
    selections = load_object_compilers(root)
    if selections:
        verified_ids = set()
        for key, cid in selections.items():
            if cid in verified_ids:
                continue
            verified_ids.add(cid)
            variant = lookup_variant(layout, cid)
            variant.verify(layout)
            labels.append(f"compiler={variant.label} ({variant.id})")

    return ", ".join(labels)


@register_check("PsyQ 4.7", TASKS)
def _psyq(root: Path) -> str:
    layout = repo_layout(root)
    PsyqToolchain(layout).verify()
    members = psyq_members(root, load_target_manifests(root).values())
    _require(root, tuple(members))
    return f"headers, libraries, {len(members)} reviewed members"


@register_check("disc media", TASKS)
def _disc(root: Path) -> str:
    return DiscToolchain(repo_layout(root)).verify()


@register_check("US BIOS", TASKS)
def _bios(root: Path) -> str:
    return BiosToolchain(repo_layout(root)).verify()


@register_check("Redux prerequisites", TASKS)
def _redux_prerequisites(root: Path) -> str:
    tool = PcsxReduxToolchain(repo_layout(root))
    tool.prerequisites()
    identity = tool.source_identity()
    return f"dependencies and {len(identity['source_forests'])} pinned source repositories verified"


@register_check("SDL3 build", TASKS)
def _sdl(root: Path) -> str:
    return SdlToolchain(repo_layout(root)).verify()


@register_check("PCSX-Redux build", TASKS)
def _redux(root: Path) -> str:
    return PcsxReduxToolchain(repo_layout(root)).verify()


@register_check("target images", TASKS)
def _target_images(root: Path) -> str:
    manifests = load_target_manifests(root)
    missing = [
        str(manifest.binary)
        for manifest in manifests.values()
        if not (root / manifest.binary).is_file()
    ]
    if missing:
        raise FileNotFoundError(", ".join(missing))
    return f"{len(manifests)} images"


@register_check("tool wrappers", TASKS)
def _tools(root: Path) -> str:
    with tempfile.TemporaryDirectory(prefix="bof3-doctor-") as directory:
        source = Path(directory) / "probe.c"
        source.write_text("int bof3_doctor_probe;\n", encoding="ascii")
        return _verify_wrappers(root, source)


def _verify_wrappers(root: Path, source: Path) -> str:
    layout = repo_layout(root)
    commands = (
        (root / "bin" / "cc", "-x", "c", "-E", source),
        *((root / tool, "--version") for tool in REQUIRED_TOOLS),
        (root / "bin" / "harness", "analysis", "rizin", "-V"),
        (root / "bin" / "maspsx", "--help"),
        (root / "bin" / "harness", "analysis", "spimdisasm", "--version"),
        (layout.harness_disk_bin, "--help"),
        (layout.emi_ex_bin, "--help"),
        (layout.bof3_text_bin, "--help"),
    )
    failures: list[str] = []
    for command in commands:
        result = subprocess.run(
            [str(part) for part in command],
            cwd=root,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            check=False,
        )
        if result.returncode:
            failures.append(f"{' '.join(map(str, command))} exited {result.returncode}")
    if failures:
        # Report every offender rather than only the first: one stale wrapper must not hide the
        # state of the tools checked after it.
        raise RuntimeError("; ".join(failures))
    return f"{len(commands)} commands"


@register_check("textures", TASKS)
def _textures(root: Path) -> str:
    from harness.toolchain.media import MediaBuilder

    return MediaBuilder(repo_layout(root)).diagnose_textures()


@register_check("audio", TASKS)
def _audio(root: Path) -> str:
    output = root / "out/audio"
    binary = output / "release/bof3-audio"
    result = subprocess.run(
        [str(binary), "doctor", "--driver", str(output / "driver"), "--json"],
        cwd=root,
        check=False,
        capture_output=True,
        text=True,
    )
    if result.returncode:
        raise RuntimeError(
            result.stderr.strip() or "owned audio artifact validation failed"
        )
    report = json.loads(result.stdout)
    if report.get("schema") != "bof3.audio-doctor/v1":
        raise ValueError("unexpected owned audio doctor report")
    return f"owned mapping and pitch ready; image SHA256={report['driver']['image_sha256']}"


def _managed_component(root: Path, component: str) -> str:
    return ", ".join(
        managed_lifecycle(repo_layout(root), verify_only=True, component=component)
    )


def run(args: argparse.Namespace) -> int:
    root = args.root.resolve()
    tasks = (
        [Check("audio", _audio)]
        if args.component == "audio"
        else [Check("textures", _textures)]
        if args.component == "textures"
        else TASKS
        if args.component == "all"
        else [
            Check(args.component, lambda root: _managed_component(root, args.component))
        ]
    )
    failed = 0
    for task in tasks:
        try:
            render_task("PASS", task.label, task.run(root), tasks)
        except (
            OSError,
            RuntimeError,
            ValueError,
            tomllib.TOMLDecodeError,
            subprocess.SubprocessError,
        ) as exc:
            failed += 1
            render_task("FAIL", task.label, str(exc).replace("\n", "; "), tasks)
    emit_text(f"doctor: {len(tasks) - failed}/{len(tasks)} checks passed")
    return 2 if failed else 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="doctor")
    add_root_argument(parser)
    parser.add_argument(
        "--component",
        choices=("all", "psyqo", "rz-psxdec", "decomp-permuter", "textures", "audio"),
        default="all",
    )
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
