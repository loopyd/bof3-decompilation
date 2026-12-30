"""Integration checks for repository media builds, dispatch and source packages."""

from __future__ import annotations

import hashlib
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import zipfile

import pytest

from harness import cli
from harness.commands import audio, doctor, setup
from harness.common.io import repo_layout
from harness.toolchain import media

ROOT = Path(__file__).resolve().parents[4]
COMPONENTS = ("audio", "text", "textures", "objects")


def write_input(path: Path, content: str = "input") -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content)
    return path


def prepare(tmp_path, monkeypatch, component="audio"):
    root = tmp_path / "repository with spaces"
    layout = repo_layout(root)
    paths = layout.media(component)
    tool = f"bof3-{component}"
    source = root / "tools/rust" / tool
    target = root / "build/tools/rust" / tool
    assert paths.source == source and paths.target == target
    assert paths.binary == target / "release" / tool
    assert paths.library == target / "release" / f"libbof3_{component}.rlib"
    assert paths.archive == target / "release" / f"libbof3{component}.a"
    assert paths.header == source / f"crates/{tool}-capi/include/bof3{component}.h"
    write_input(source / "rust-toolchain.toml", '[toolchain]\nchannel = "1.98.1"\n')
    write_input(source / "Cargo.toml")
    write_input(source / "Cargo.lock")
    write_input(layout.emi_ex_src / "Cargo.toml")
    for suffix in ("", "-cli", "-capi"):
        write_input(source / f"crates/{tool}{suffix}/Cargo.toml")
    shared = [
        write_input(layout.emi_ex_src / "src/lib.rs"),
        write_input(source / f"crates/{tool}/src/lib.rs"),
        write_input(root / "config/original-us-disc.json"),
    ]
    cli_inputs = [
        write_input(source / f"crates/{tool}-cli/src/main.rs"),
        write_input(source.parent / "media_package.rs"),
    ]
    if component in {"text", "textures", "objects"}:
        geometry = layout.media("textures").source / "crates/bof3-geometry"
        write_input(geometry / "Cargo.toml")
        shared.append(write_input(geometry / "src/lib.rs"))
    if component in {"text", "objects"}:
        textures = layout.media("textures").source
        write_input(textures / "Cargo.toml")
        write_input(textures / "crates/bof3-textures/Cargo.toml")
        shared.append(write_input(textures / "crates/bof3-textures/src/lib.rs"))
        if component == "text":
            shared.append(write_input(source / "data/payload-inventory.json"))
        cli_inputs.append(
            write_input(textures / "crates/bof3-textures-cli/src/source_package.rs")
        )
    if component == "audio":
        write_input(source / "driver/audio/tick.s")
        write_input(source / "driver/kernel/layout.ld")
        shared.extend(
            [
                write_input(source / "driver/Makefile"),
                write_input(source / "crates/bof3-audio/build.rs"),
                write_input(source / "crates/bof3-audio/src/catalog/music.json"),
                source / "driver/audio",
                source / "driver/kernel",
            ]
        )
        for name in ("as", "ld", "nm", "objcopy"):
            shared.append(
                write_input(
                    layout.psyqo_toolchain_root / "bin" / f"mipsel-none-elf-{name}"
                )
            )
        kernel = target / "release/build/bof3-audio-1234/out"
        shared.extend(
            write_input(kernel / f"kernel.{ext}") for ext in ("bin", "sym", "json")
        )
    inputs = {
        paths.library: shared,
        paths.binary: [*shared, *cli_inputs],
        paths.archive: [
            *shared,
            write_input(source / f"crates/{tool}-capi/src/lib.rs"),
            write_input(paths.header),
        ],
    }
    from harness.media import cli as commands

    monkeypatch.setattr(commands, "repo_layout", lambda: layout)
    monkeypatch.setattr(audio, "repo_layout", lambda: layout)
    monkeypatch.setattr(
        media.shutil,
        "which",
        lambda name: str(name) if "/" in str(name) else f"/tools/{name}",
    )
    monkeypatch.delenv("PSX_BOF3_TEXT", raising=False)
    calls, launches = [], []

    def run(command, **kwargs):
        calls.append((command, kwargs))
        stdout = ""
        if "build" in command:
            for product, deps in inputs.items():
                write_input(
                    product, "command" if product == paths.binary else "!<arch>\n"
                )
                rule = " ".join(str(path).replace(" ", "\\ ") for path in deps)
                write_input(product.with_suffix(".d"), f"{product}: {rule}\n")
        elif "doctor" in command:
            digest = hashlib.sha256(b"input").hexdigest()
            stdout = json.dumps(
                {
                    "schema": "bof3.audio-doctor/v1",
                    "driver": {
                        "schema": "bof3.audio-startup/v1",
                        "abi": "mips1-le-o32",
                        "image_bytes": len(b"input"),
                        "image_sha256": digest,
                        "symbols_sha256": digest,
                        "manifest_sha256": digest,
                    },
                }
            )
        elif "rustc" in command:
            stdout = "rustc 1.98.1"
        elif "cargo" in command:
            stdout = "cargo 1.98.1"
        elif "bof3-audio-driver" in command:
            for ext in ("bin", "sym", "json"):
                write_input(layout.out_dir / f"audio/driver/kernel.{ext}")
        return subprocess.CompletedProcess(command, 0, stdout, "compiler progress")

    monkeypatch.setattr(media.subprocess, "run", run)
    monkeypatch.setattr(
        commands, "exec_tool", lambda path, args: launches.append((path, args)) or 0
    )
    return layout, calls, launches


def cli_output(capsys, exit_code=0):
    captured = capsys.readouterr()
    assert not captured.err
    output = json.loads(captured.out)
    assert output["exit_code"] == exit_code
    assert output["status"] == ("error" if exit_code else "ok")
    return output


@pytest.mark.parametrize("component", COMPONENTS)
def test_component_build_uses_owned_pinned_workspace_and_reuses_it(
    tmp_path, monkeypatch, capsys, component
):
    layout, calls, launches = prepare(tmp_path, monkeypatch, component)
    paths = layout.media(component)
    assert cli.main([component, "build"]) == 0
    assert cli_output(capsys)["result"] == {"products": list(map(str, paths.products))}
    command, options = calls[0]
    assert command == [
        "/tools/rustup",
        "run",
        "1.98.1",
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
    assert options["cwd"] == layout.root
    assert (
        cli.main(
            [
                component,
                "package",
                "path with spaces.zip",
                "--source-root",
                "another root",
            ]
        )
        == 0
    )
    assert launches == [
        (
            str(paths.binary),
            ["package", "path with spaces.zip", "--source-root", "another root"],
        )
    ]
    assert len(calls) == 1
    assert cli_output(capsys) == {"exit_code": 0, "status": "ok", "result": {}}


@pytest.mark.parametrize(
    "operation",
    (
        "index",
        "query",
        "map",
        "extract",
        "render",
        "pack",
        "compile",
        "verify",
        "doctor",
    ),
)
def test_direct_operations_build_and_forward_without_legacy_arguments(
    tmp_path, monkeypatch, capsys, operation
):
    layout, calls, launches = prepare(tmp_path, monkeypatch)
    arguments = [
        "--mode",
        "music",
        "--archive",
        "bank with spaces.EMI",
        "--archive",
        "b.EMI",
    ]
    assert cli.main(["audio", operation, *arguments]) == 0
    assert launches == [
        (str(layout.media("audio").binary), [operation, *arguments, "--json"])
    ]
    assert len(calls) == 1 and "cargo" in calls[0][0]
    assert not (layout.out_dir / "audio/driver").exists()
    assert cli_output(capsys) == {"exit_code": 0, "status": "ok", "result": {}}


def test_explicit_build_runs_requested_operation_and_export_is_separate(
    tmp_path, monkeypatch, capsys
):
    layout, calls, launches = prepare(tmp_path, monkeypatch)
    assert audio.build_main([]) == 0
    assert str(layout.media("audio").binary) in capsys.readouterr().out
    assert audio.build_main(["verify", "--mode", "audio", "--archive", "a.EMI"]) == 0
    assert len(calls) == 2 and all("cargo" in command for command, _ in calls)
    assert launches[0][1] == [
        "verify",
        "--mode",
        "audio",
        "--archive",
        "a.EMI",
        "--json",
    ]
    assert cli.main(["audio", "export-driver"]) == 0
    assert "bof3-audio-driver" in calls[-1][0]
    assert (layout.out_dir / "audio/driver/kernel.bin").is_file()


def test_missing_cargo_does_not_launch_stale_binary(tmp_path, monkeypatch, capsys):
    _, calls, launches = prepare(tmp_path, monkeypatch)
    monkeypatch.setattr(media.shutil, "which", lambda name: None)
    assert audio.build_main([]) == 2
    assert "rustup" in capsys.readouterr().err
    assert not calls and not launches


def test_failed_build_does_not_launch_stale_binary(tmp_path, monkeypatch, capsys):
    layout, _, launches = prepare(tmp_path, monkeypatch)
    assert audio.build_main([]) == 0
    capsys.readouterr()
    (layout.media("audio").source / "driver/kernel/layout.ld").write_text("changed")
    monkeypatch.setattr(
        media.subprocess,
        "run",
        lambda command, **kwargs: subprocess.CompletedProcess(
            command, 1, "build output\n", "build error\n"
        ),
    )
    assert cli.main(["audio", "index", "--help"]) == 2
    output = cli_output(capsys, 2)
    assert output["result"] == {}
    assert "build error" in output["error"]["message"]
    assert "build output" in output["error"]["message"]
    assert cli.main(["audio", "export-driver"]) == 2
    assert "build error" in cli_output(capsys, 2)["error"]["message"]
    assert not launches


def test_missing_project_pin_does_not_use_global_toolchain(
    tmp_path, monkeypatch, capsys
):
    layout, calls, launches = prepare(tmp_path, monkeypatch)
    (layout.media("audio").source / "rust-toolchain.toml").unlink()
    assert audio.build_main([]) == 2
    assert "rust-toolchain.toml" in capsys.readouterr().err
    assert not calls and not launches


@pytest.mark.parametrize("component", COMPONENTS)
def test_focused_setup_and_read_only_doctor(tmp_path, monkeypatch, capsys, component):
    layout, calls, launches = prepare(tmp_path, monkeypatch, component)
    monkeypatch.setenv("PSX_BOF3_TEXT", "foreign-command")
    args = ["--root", str(layout.root), "--component", component]
    assert setup.main(args) == 0
    paths = layout.media(component)
    setup_output = capsys.readouterr().out
    assert all(str(path) in setup_output for path in paths.products)
    assert doctor.main(args) == 0
    report = capsys.readouterr().out
    for output in (paths.binary, paths.library, paths.archive, paths.header):
        assert output.name in report
    if component == "audio":
        assert hashlib.sha256(b"input").hexdigest() in report
    assert sum("build" in command for command, _ in calls) == 1
    assert not launches
    paths.header.unlink()
    assert doctor.main(args) == 2
    report = capsys.readouterr().out
    assert paths.header.name in report and "build" in report
    assert not paths.header.exists()


@pytest.mark.parametrize(
    ("component", "input_path", "affected"),
    [
        ("audio", "bof3-audio/driver/kernel/layout.ld", "libbof3_audio.rlib"),
        ("audio", "bof3-audio/driver/audio/tick.s", "bof3-audio"),
        (
            "audio",
            "bof3-audio/crates/bof3-audio/src/catalog/music.json",
            "libbof3audio.a",
        ),
        ("audio", "bof3-audio/Cargo.lock", "libbof3audio.a"),
        ("audio", "config/original-us-disc.json", "libbof3_audio.rlib"),
        ("audio", "media_package.rs", "bof3-audio"),
        ("text", "media_package.rs", "bof3-text"),
        (
            "objects",
            "bof3-textures/crates/bof3-textures/src/lib.rs",
            "libbof3_objects.rlib",
        ),
        ("objects", "bof3-textures/crates/bof3-geometry/Cargo.toml", "bof3-objects"),
        ("textures", "media_package.rs", "bof3-textures"),
        ("text", "bof3-text/data/payload-inventory.json", "libbof3_text.rlib"),
        (
            "text",
            "bof3-textures/crates/bof3-textures-cli/src/source_package.rs",
            "bof3-text",
        ),
        ("text", "bof3-textures/crates/bof3-textures/src/lib.rs", "libbof3_text.rlib"),
        ("text", "bof3-text/crates/bof3-text-cli/Cargo.toml", "bof3-text"),
        (
            "textures",
            "bof3-textures/crates/bof3-textures-capi/include/bof3textures.h",
            "libbof3textures.a",
        ),
        ("textures", "emi-ex/src/lib.rs", "libbof3_textures.rlib"),
        ("textures", "bof3-textures/crates/bof3-geometry/Cargo.toml", "bof3-textures"),
        ("text", "bof3-textures/crates/bof3-geometry/src/lib.rs", "libbof3_text.rlib"),
    ],
)
def test_changed_dependency_requires_repair_before_reuse(
    tmp_path, monkeypatch, capsys, component, input_path, affected
):
    layout, calls, _ = prepare(tmp_path, monkeypatch, component)
    builder = media.MediaBuilder(layout)
    builder.build(component)
    parent = (
        layout.root if input_path.startswith("config/") else layout.root / "tools/rust"
    )
    source = parent / input_path
    source.write_text("changed")
    args = ["--root", str(layout.root), "--component", component]
    assert doctor.main(args) == 2
    assert f"stale {affected}" in capsys.readouterr().out
    assert len(calls) == 1
    assert cli.main([component, "index"]) == 0
    assert len(calls) == 2
    assert doctor.main(args) == 0


@pytest.mark.parametrize(
    "damage",
    ["absent", "wrong-target", "incomplete", "missing-archive", "invalid-archive"],
)
def test_missing_or_inconsistent_dependency_information_blocks_diagnosis(
    tmp_path, monkeypatch, capsys, damage
):
    layout, _, _ = prepare(tmp_path, monkeypatch)
    media.MediaBuilder(layout).build("audio")
    paths = layout.media("audio")
    dependency = paths.binary.with_suffix(".d")
    if damage == "absent":
        dependency.unlink()
    elif damage == "wrong-target":
        dependency.write_text("other: dependency")
    elif damage == "incomplete":
        dependency.write_text(f"{paths.binary}: {paths.header}\n")
    elif damage == "invalid-archive":
        paths.archive.write_text("bad library")
    else:
        paths.archive.unlink()
    assert doctor.main(["--root", str(layout.root), "--component", "audio"]) == 2
    product = paths.archive if damage.endswith("-archive") else paths.binary
    assert product.name in capsys.readouterr().out


def test_only_direct_text_dispatch_honors_reported_override(
    tmp_path, monkeypatch, capsys
):
    layout, calls, launches = prepare(tmp_path, monkeypatch, "text")
    monkeypatch.setenv("PSX_BOF3_TEXT", "path with spaces")
    assert cli.main(["text", "query"]) == 0
    assert launches == [("path with spaces", ["query", "--json"])]
    assert "PSX_BOF3_TEXT" in cli_output(capsys)["logs"][0]["message"]
    assert not calls
    assert cli.main(["text", "build"]) == 0
    assert str(layout.media("text").binary) in cli_output(capsys)["result"]["products"]
    assert len(calls) == 1


def run_batch(monkeypatch, capsys, request):
    monkeypatch.setattr(sys, "stdin", io.StringIO(request))
    result = cli.main([])
    return result, json.loads(capsys.readouterr().out)


@pytest.mark.parametrize(
    "invalid",
    [
        '{"audio package":{"output":"old.zip"}}',
        '{"text package":{"arguments":"archive.zip"}}',
        '{"text package":{"arguments":["one"],"arguments":["two"]}}',
        '{"textures archive":{}}',
        '{"audio index":{"arguments":[42]}}',
        '{"audio build":{"arguments":["verify",42]}}',
    ],
)
def test_batch_rejects_every_item_before_a_side_effect(
    tmp_path, monkeypatch, capsys, invalid
):
    _, calls, launches = prepare(tmp_path, monkeypatch)
    result, error = run_batch(
        monkeypatch, capsys, '[{"audio build":{}},' + invalid + "]"
    )
    assert result == error["exit_code"] == 2
    assert error["status"] == "error" and error["result"] == {}
    assert error["error"]["code"] == "invalid_request"
    assert not calls and not launches


def test_ordered_batch_keeps_arguments_streams_and_first_failure(monkeypatch, capsys):
    from harness.media import cli as commands

    monkeypatch.delenv("PSX_BOF3_TEXT", raising=False)
    monkeypatch.setattr(
        media.MediaBuilder, "executable", lambda self, component: Path(component)
    )
    launches = []

    def execute(binary, args):
        launches.append((binary, args))
        print(binary)
        print(args[0], file=sys.stderr)
        return {"text": 0, "audio": 7, "textures": 3}[binary]

    monkeypatch.setattr(commands, "exec_tool", execute)
    args = ["--archive", "a b.EMI", "--archive", "b.EMI"]
    request = [
        {"text package": {"arguments": ["text.zip"]}},
        {"audio query": {"arguments": args}},
        {"textures package": {"arguments": ["textures.zip"]}},
    ]
    result, outputs = run_batch(monkeypatch, capsys, json.dumps(request))
    assert result == 7
    assert launches == [
        ("text", ["package", "text.zip"]),
        ("audio", ["query", *args, "--json"]),
        ("textures", ["package", "textures.zip"]),
    ]
    assert [output["exit_code"] for output in outputs] == [0, 7, 3]
    for output, (binary, arguments) in zip(outputs, launches, strict=True):
        logs = [{"level": "info", "message": binary}]
        if output["exit_code"]:
            assert output["error"] == {"code": "action_failed", "message": arguments[0]}
        else:
            logs.insert(0, {"level": "error", "message": arguments[0]})
        assert output["logs"] == logs
        assert output["result"] == {}


def run_package(component, output, *args):
    arguments = [str(output), *map(str, args)]
    request = [{f"{component} package": {"arguments": arguments}}]
    result = subprocess.run(
        [str(ROOT / "bin/harness")],
        input=json.dumps(request),
        cwd=ROOT,
        capture_output=True,
        text=True,
        env={k: v for k, v in os.environ.items() if k != "PSX_BOF3_TEXT"},
    )
    assert not result.stderr
    (response,) = json.loads(result.stdout)
    assert result.returncode == response["exit_code"]
    assert response["status"] == ("error" if result.returncode else "ok")
    return response


@pytest.mark.parametrize("component", COMPONENTS)
def test_package_reproduces_cli_bytes_and_excludes_private_inputs(tmp_path, component):
    first, second = tmp_path / "first.zip", tmp_path / "another name.zip"
    response = run_package(component, first)
    assert response["exit_code"] == 0, response
    binary = repo_layout(ROOT).media(component).binary
    direct = subprocess.run(
        [str(binary), "package", str(second)], cwd=ROOT, capture_output=True, text=True
    )
    assert direct.returncode == 0, direct.stderr
    assert first.read_bytes() == second.read_bytes()
    with zipfile.ZipFile(first) as archive:
        assert archive.testzip() is None
        names = archive.namelist()
        assert names == sorted(set(names), key=Path)
        root = f"bof3-{component}"
        tool = f"{root}/tools/rust/{root}"
        assert response["result"] == {
            "output": str(first),
            "source_files": len(names),
        }
        assert json.loads(direct.stdout) == {
            "output": str(second),
            "source_files": len(names),
        }
        assert f"{root}/config/original-us-disc.json" in names
        assert f"{root}/tools/rust/media_package.rs" in names
        assert f"{root}/tools/rust/emi-ex/src/lib.rs" in names
        assert f"{tool}/Cargo.lock" in names
        assert f"{tool}/crates/{root}-capi/include/bof3{component}.h" in names
        assert f"{tool}/crates/{root}/src/lib.rs" in names
        assert f"{tool}/crates/{root}-cli/src/main.rs" in names
        assert f"{tool}/rust-toolchain.toml" in names
        assert f"{tool}/LICENSE" in names
        if component == "audio":
            for item in (
                "driver/Makefile",
                "driver/README.md",
                "driver/kernel/layout.ld",
                "driver/kernel/startup.s",
            ):
                assert f"{tool}/{item}" in names
            assert not any("/driver/kernel." in name for name in names)
        assert not any(
            "/target/" in name
            or "/inputs/" in name
            or name.endswith((".py", ".bin", ".o"))
            for name in names
        )


@pytest.fixture(scope="module")
def audio_package(tmp_path_factory):
    output = tmp_path_factory.mktemp("audio-package") / "source.zip"
    response = run_package("audio", output)
    assert response["exit_code"] == 0, response
    return output


@pytest.fixture
def source_fixture(tmp_path, audio_package):
    root = tmp_path / "unpacked with spaces"
    with zipfile.ZipFile(audio_package) as archive:
        archive.extractall(root)
    return root / "bof3-audio"


def test_package_rejection_matches_the_cli_and_preserves_outputs(
    tmp_path, source_fixture
):
    source = source_fixture / "tools/rust/emi-ex/src/lib.rs"
    copy = source.read_bytes()
    source.with_name("link.rs").symlink_to(source)
    output = tmp_path / "source.zip"
    before = set(tmp_path.iterdir())
    binary = repo_layout(ROOT).media("audio").binary
    arguments = ["--source-root", str(source_fixture)]
    direct = subprocess.run(
        [str(binary), "package", str(output), *arguments],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    response = run_package("audio", output, *arguments)
    assert direct.returncode == response["exit_code"] != 0
    assert direct.stderr.rstrip("\n") == response["error"]["message"] != ""
    assert not direct.stdout and response["result"] == {}
    assert "logs" not in response
    assert source.read_bytes() == copy
    assert set(tmp_path.iterdir()) == before
    output.write_bytes(b"prior package")
    response = run_package("audio", output, *arguments)
    assert response["exit_code"] and response["error"]["message"]
    assert output.read_bytes() == b"prior package"
    assert set(tmp_path.iterdir()) == before | {output}


def test_source_package_builds_and_tests_without_proprietary_media(
    tmp_path, audio_package, source_fixture
):
    with zipfile.ZipFile(audio_package) as archive:
        names = archive.namelist()
        assert not any(
            "inputs/" in name or "tools/c/" in name or "/target/" in name
            for name in names
        )
        assert "bof3-audio/tools/rust/bof3-audio/THIRD_PARTY_LICENSES.txt" in names
    source = source_fixture / "tools/rust/bof3-audio"
    environment = dict(
        os.environ, CROSS_COMPILE=str(ROOT / "toolchains/psyqo/bin/mipsel-none-elf-")
    )
    common = [
        "--locked",
        "--offline",
        "--workspace",
        "--manifest-path",
        str(source / "Cargo.toml"),
        "--target-dir",
        str(tmp_path / "cargo-target"),
    ]
    for arguments in (["build", "--release"], ["test"]):
        result = subprocess.run(
            ["rustup", "run", "1.98.1", "cargo", *arguments, *common],
            env=environment,
            capture_output=True,
            text=True,
            timeout=600,
        )
        assert result.returncode == 0, result.stdout + result.stderr
    result = subprocess.run(
        [str(tmp_path / "cargo-target/release/bof3-audio"), "--help"],
        capture_output=True,
        text=True,
        timeout=10,
    )
    assert result.returncode == 0 and "--mode audio|music" in result.stdout
    driver = source / "driver"
    command = ["make", "-C", str(driver), "bof3-audio-driver"]
    for variable, name in (
        ("AS", "as"),
        ("LD", "ld"),
        ("OBJCOPY", "objcopy"),
        ("NM", "nm"),
    ):
        command.append(
            f"{variable}={ROOT / 'toolchains/psyqo/bin' / ('mipsel-none-elf-' + name)}"
        )
    result = subprocess.run(command, capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, result.stdout + result.stderr
    artifacts = source.parents[2] / "out/audio/driver"
    manifest = json.loads((artifacts / "kernel.json").read_text())
    assert manifest["schema"] == "bof3.audio-driver/v1"
    assert manifest["abi"] == "mips1-le-o32"
    assert (
        manifest["image_sha256"]
        == hashlib.sha256((artifacts / "kernel.bin").read_bytes()).hexdigest()
    )
    assert (
        manifest["symbols_sha256"]
        == hashlib.sha256((artifacts / "kernel.sym").read_bytes()).hexdigest()
    )


def test_retired_analysis_and_audio_artifacts_are_untracked_and_absent():
    retired = [
        "bin/analysis-sequence",
        "bin/psx-audio-bin",
        "tools/c/psx-audio/psx-audio",
        "psx-audio.zip",
        "tools/python/harness/commands/analysis_sequence.py",
        "tools/python/tests/test_analysis_sequence.py",
    ]
    tracked = subprocess.run(
        ["git", "ls-files", "--", *retired],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
    )
    deleted = subprocess.run(
        ["git", "ls-files", "--deleted", "--", *retired],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
    )
    assert set(tracked.stdout.splitlines()) <= set(deleted.stdout.splitlines())
    assert all(not (ROOT / path).exists() for path in retired)
