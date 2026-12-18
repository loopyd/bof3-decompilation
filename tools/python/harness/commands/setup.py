"""Stage authorized BOF3 media and local reverse-engineering dependencies."""

from __future__ import annotations

from harness.common.paths import OUT_ROOT, TARGETS_ROOT, TARGET_MANIFEST_NAME

import argparse
import contextlib
import io
import subprocess
import tempfile
import tomllib
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path

from harness.common.cli import (
    Check,
    add_root_argument,
    register_check,
    render_task,
    run_main,
)

from harness.common.logging import emit_text

from ..domain.manifests import load_target_manifests
from ..emi.catalog import load_catalog
from ..emi.catalog_bootstrap import materialize_reviewed_targets
from ..emi.operations import emi_unpack
from ..common.io import RepoLayout, repo_layout
from ..toolchain import managed_lifecycle
from ..toolchain.bios import BiosToolchain
from ..toolchain.disc import DiscToolchain, find_disc_set
from ..toolchain.gcc_variants import check_host_compatible, load_variants
from ..toolchain.psyq import PsyqToolchain
from ..toolchain.pcsx import PcsxReduxToolchain
from .binaries import materialize_executables
from .compile_commands import run as write_compile_commands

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


@dataclass
class SetupState(HarnessRecord):
    root: Path
    layout: object
    args: object
    cue: Path | None = None


TASKS: list[Check[SetupState]] = []


def _run(command: list[str], *, cwd: Path, quiet: bool = False) -> None:
    result = subprocess.run(
        command,
        cwd=cwd,
        check=False,
        stdout=subprocess.PIPE if quiet else None,
        stderr=subprocess.STDOUT if quiet else None,
        text=quiet,
    )
    if result.returncode:
        output = result.stdout.strip() if quiet and result.stdout else ""
        raise RuntimeError(
            f"command failed ({result.returncode}): {' '.join(command)}"
            + (f"\n{output}" if output else "")
        )


def _build_local_tools(layout: RepoLayout) -> None:
    root = layout.root
    for source, target in (
        (layout.harness_disk_src, layout.harness_disk_bin.parent.parent),
        (layout.emi_ex_src, layout.emi_ex_bin.parent.parent),
        (layout.bof3_text_src, layout.bof3_text_bin.parent.parent),
    ):
        _run(
            [
                "cargo",
                "build",
                "--locked",
                "--release",
                "--manifest-path",
                str(source / "Cargo.toml"),
                "--target-dir",
                str(target),
            ],
            cwd=root,
            quiet=True,
        )
    from .audio import build_binary as build_audio

    if build_audio(layout.root) is None:
        raise RuntimeError("owned audio host and guest driver build failed")

    from .textures import build_binary

    build_binary(layout)


def _extract_and_materialize(root: Path, cue: Path, *, force: bool) -> None:
    _run(
        [
            str(root / "bin" / "harness"),
            "media",
            "disc",
            "extract",
            "-i",
            str(cue),
            "-o",
            "out/extracted",
        ],
        cwd=root,
        quiet=True,
    )
    emi_unpack(
        tool_path=root / "bin" / "harness",
        subcommand_prefix=("emi", "archive"),
        cwd=root,
        extracted_dir=root / OUT_ROOT / "extracted",
        raw_emi_dir=root / OUT_ROOT / "extracted",
    )
    materialize_executables(root, force=force)
    materialize_reviewed_targets(root=root, catalog=load_catalog(root))


def _staged_psyq_member(root: Path, member: str) -> Path:
    path = root / "toolchains" / member
    if path.is_file() or path.suffix.upper() != ".OBJ":
        return path
    converted = path.with_name(path.stem.lower() + ".o")
    return converted if converted.is_file() else path


def _psyq_47_members(root: Path) -> list[Path]:
    members: set[Path] = set()
    for manifest in (root / TARGETS_ROOT).rglob(TARGET_MANIFEST_NAME):
        data = tomllib.loads(manifest.read_text(encoding="utf-8"))
        for library in data.get("psyq", {}).get("libraries", {}).values():
            for member in library.get("members", []):
                path = Path(member)
                if path.parts[:2] == ("psyq", "4.7"):
                    members.add(_staged_psyq_member(root, member))
    return sorted(members)


def verify_setup(root: Path) -> None:
    layout = repo_layout(root)
    required = (
        layout.gcc272_psx_root / "gcc",
        layout.psyqo_toolchain_root / "bin" / "mipsel-none-elf-as",
        layout.psyqo_toolchain_root / "bin" / "mipsel-none-elf-ld",
        layout.psyq_include_dir / "libgpu.h",
        layout.psyq_root / "lib",
        layout.harness_disk_bin,
        layout.emi_ex_bin,
        layout.third_party_dir / "maspsx" / "maspsx.py",
        layout.toolchains_dir / "rizin" / "bin" / "rizin",
    )
    missing = [str(path.relative_to(root)) for path in required if not path.exists()]
    if missing:
        raise FileNotFoundError("missing staged files: " + ", ".join(missing))
    with tempfile.TemporaryDirectory(prefix="bof3-setup-") as directory:
        source = Path(directory) / "probe.c"
        source.write_text("int bof3_setup_probe;\n", encoding="ascii")
        _run(
            [str(root / "bin" / "cc"), "-x", "c", "-E", str(source)],
            cwd=root,
            quiet=True,
        )
    for tool in REQUIRED_TOOLS:
        _run([str(root / tool), "--version"], cwd=root, quiet=True)
    cue, tracks = find_disc_set(layout.external_inputs_dir)
    if not tracks or not all(track.is_file() for track in tracks):
        raise FileNotFoundError(f"incomplete BIN/CUE set: {cue}")
    missing_images = [
        str(manifest.binary)
        for manifest in load_target_manifests(root).values()
        if not (root / manifest.binary).is_file()
    ]
    if missing_images:
        raise FileNotFoundError("missing target images: " + ", ".join(missing_images))
    missing_members = [
        str(path.relative_to(root))
        for path in _psyq_47_members(root)
        if not path.is_file()
    ]
    if missing_members:
        raise FileNotFoundError(
            "missing PsyQ 4.7 members: " + ", ".join(missing_members)
        )
    _run(
        [str(root / "bin" / "harness"), "media", "disc", "--example"],
        cwd=root,
        quiet=True,
    )
    _run(
        [str(root / "bin" / "harness"), "emi", "archive", "--example"],
        cwd=root,
        quiet=True,
    )


@register_check("submodules", TASKS)
def _submodules(state: SetupState) -> str:
    _run(
        ["git", "submodule", "update", "--init", "--recursive"],
        cwd=state.root,
        quiet=True,
    )
    return "ready"


@register_check("disc media", TASKS)
def _disc(state: SetupState) -> str:
    disc = DiscToolchain(state.layout)
    detail = disc.run(force=state.args.force)
    state.cue = disc.cue_path
    return detail


@register_check("toolchain", TASKS)
def _toolchain(state: SetupState) -> str:
    labels = list(managed_lifecycle(state.layout, force=state.args.force))

    # Prime every host-compatible catalog candidate so all project-confirmed
    # GCC versions are staged; an invalid catalog fails setup closed. This
    # never sets PSX_GCC, adds an object override, or changes the default
    # compilation selection.
    primed = []
    skipped = []
    for variant in sorted(load_variants(state.layout), key=lambda v: v.id):
        try:
            check_host_compatible(variant.host)
        except (RuntimeError, ValueError):
            skipped.append(f"{variant.id} ({variant.host})")
            continue
        variant.install(state.layout, force=state.args.force)
        primed.append(variant.id)
    detail = ", ".join(filter(None, labels))
    if primed:
        detail += f"; primed variants: {', '.join(primed)}"
    if skipped:
        detail += f"; skipped variants: {', '.join(skipped)}"
    return detail


@register_check("PsyQ 4.7", TASKS)
def _psyq(state: SetupState) -> str:
    return PsyqToolchain(
        state.layout, archive=state.args.psyq_archive, archive_url=state.args.psyq_url
    ).run(force=state.args.force)


@register_check("local tools", TASKS)
def _tools(state: SetupState) -> str:
    _build_local_tools(state.layout)
    return "bof3-disk, emi-ex, bof3-text, bof3-audio, bof3-textures"


@register_check("compile commands", TASKS)
def _compile_commands(state: SetupState) -> str:
    with contextlib.redirect_stdout(io.StringIO()):
        write_compile_commands(argparse.Namespace(root=state.root))
    return "compile_commands.json"


@register_check("target images", TASKS)
def _images(state: SetupState) -> str:
    if state.cue is None:
        raise RuntimeError("disc media task did not provide a CUE file")
    _extract_and_materialize(state.root, state.cue, force=state.args.force)
    return f"{len(load_target_manifests(state.root))} images"


@register_check("US BIOS", TASKS)
def _bios(state: SetupState) -> str:
    return BiosToolchain(state.layout).run(force=state.args.force)


@register_check("PCSX-Redux + SDL3", TASKS)
def _pcsx(state: SetupState) -> str:
    return PcsxReduxToolchain(state.layout).run(force=state.args.force)


@register_check("verification", TASKS)
def _verification(state: SetupState) -> str:
    verify_setup(state.root)
    return "ready"


def _managed_component(state: SetupState) -> str:
    return ", ".join(
        managed_lifecycle(
            state.layout, force=state.args.force, component=state.args.component
        )
    )


def _textures(state: SetupState) -> str:
    from .textures import build_binary

    return str(build_binary(state.layout))


def _audio(state: SetupState) -> str:
    from .audio import build_binary

    binary = build_binary(state.layout.root)
    if binary is None:
        raise RuntimeError("owned audio host and guest driver build failed")
    return str(binary)


def run(args: argparse.Namespace) -> int:
    root = args.root.resolve()
    state = SetupState(root=root, layout=repo_layout(root), args=args)
    selection = {"bios": _bios, "pcsx-redux": _pcsx}
    tasks = (
        [Check("audio", _audio)]
        if args.component == "audio"
        else [Check("textures", _textures)]
        if args.component == "textures"
        else TASKS
        if args.component == "all"
        else [Check(args.component, _managed_component)]
        if args.component in {"psyqo", "rz-psxdec", "decomp-permuter"}
        else [task for task in TASKS if task.run is selection[args.component]]
    )
    for task in tasks:
        try:
            render_task("PASS", task.label, task.run(state), tasks)
        except (
            FileNotFoundError,
            RuntimeError,
            ValueError,
            tomllib.TOMLDecodeError,
            OSError,
            subprocess.SubprocessError,
        ) as exc:
            render_task("FAIL", task.label, str(exc).replace("\n", "; "), tasks)
            raise
    emit_text(f"setup: {len(tasks)}/{len(tasks)} tasks passed")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="setup",
        description="Stage authorized BOF3 media and required toolchains.",
    )
    add_root_argument(parser)
    parser.add_argument(
        "--component",
        choices=(
            "all",
            "bios",
            "pcsx-redux",
            "psyqo",
            "rz-psxdec",
            "decomp-permuter",
            "textures",
            "audio",
        ),
        default="all",
        help="prepare everything or one toolchain component",
    )
    parser.add_argument(
        "--psyq-archive", type=Path, help="PsyQ 4.7 archive under inputs/"
    )
    parser.add_argument("--psyq-url", help="explicit PsyQ 4.7 archive URL")
    parser.add_argument("--force", action="store_true")
    parser.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
