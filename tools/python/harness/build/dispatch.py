"""Bind compiler invocations to stable sources and current configured profiles."""

from __future__ import annotations

from harness.common.paths import BOF3_SOURCE_ROOT, OUT_ROOT, SOURCE_ROOT

from harness.common.paths import COMPILER_FLAGS_RELATIVE

from harness.common.paths import compiler_flags_path, compiler_variants_path

import hashlib
import os
import shutil
from harness.common.models import HarnessRecord, dataclass
from functools import lru_cache
from pathlib import Path

from harness.build.arguments import inspect_arguments, observe_input
from harness.build.compilation import configured_command
from harness.build.compiler import (
    build_compiler_arguments,
    has_compiler_annotations,
    parse_compiler_configuration,
    resolve_compiler_settings,
    select_configured_compiler,
)
from harness.build.invocation import Invocation, plan_dispatch, plan_invocation
from harness.build.programs import ProgramSnapshot
from harness.common.digests import json_sha256
from harness.build.compiler import select_compiler
from harness.common.files import read_file
from harness.common.observation import PathWatch
from harness.domain.tags import count_function_metadata

_LIMIT = 16 * 1024 * 1024
_ENVIRONMENT = (
    "PSX_CC_DRIVER",
    "PSX_GCC",
    "PSX_AS",
    "PSX_MASPSX",
    "MASPSX_PYTHON",
    "PSX_PYTHON",
    "ASPSX_VERSION",
    "CPATH",
    "C_INCLUDE_PATH",
    "CPLUS_INCLUDE_PATH",
    "OBJC_INCLUDE_PATH",
    "DEPENDENCIES_OUTPUT",
    "SUNPRO_DEPENDENCIES",
    "GCC_EXEC_PREFIX",
    "COMPILER_PATH",
    "BOF3_COMPILER_TRIAL",
    "PATH",
)


def _resolve_executable(name: str) -> Path:
    resolved = shutil.which(name) if "/" not in name else name
    if resolved is None:
        raise ValueError(f"missing compiler executable: {name}")
    path = Path(resolved).resolve(strict=True)
    if not path.is_file():
        raise ValueError(f"compiler executable is not a file: {path}")
    return path


def close_dispatch(dispatch: Dispatch) -> None:
    """Release the invocation-owned directory event fence after terminal checks."""
    try:
        dispatch.watch.close()
    finally:
        dispatch.programs.close()


def _select_profile_compiler(root, arguments, operands, grouped, *, configured=False):
    sources, output = operands.sources, operands.output
    if configured and (
        len(sources) != 1 or sources[0].suffix != ".c" or output is None
    ):
        raise ValueError("configured dispatch requires one C source and object output")
    trial = os.environ.get("BOF3_COMPILER_TRIAL")
    if configured and trial:
        raise ValueError("configured dispatch cannot use compiler trials")
    if trial:
        directory = Path(trial)
        if (
            grouped
            or len(sources) != 1
            or output is None
            or directory.resolve() != directory
            or not directory.is_dir()
            or not directory.name.startswith("harness-flags-")
            or output.parent != directory
            or output.suffix != ".o"
            or (
                directory.is_relative_to(root)
                and not directory.is_relative_to(root / OUT_ROOT)
            )
        ):
            raise ValueError("compiler trials require one ungrouped scratch output")
    annotated = [
        source
        for source in sources
        if source.suffix == ".c"
        and (
            configured
            or grouped
            or has_compiler_annotations(operands.source_text(source))
        )
    ]
    if not annotated:
        return None, set()
    if len(sources) != 1 or output is None or os.environ.get("PSX_CC_DRIVER"):
        raise ValueError(
            "annotated compilation requires one configured C source and native driver"
        )
    source = annotated[0]
    paths = {
        compiler_flags_path(root),
        compiler_variants_path(root),
        *(
            root / name
            for name in (
                "tools/python/harness/build/compiler.py",
                "tools/python/harness/build/compilation.py",
                "tools/python/harness/build/dispatch.py",
                "tools/python/harness/domain/functions.py",
                "tools/python/harness/domain/tags.py",
                "tools/python/harness/common/lexicon.py",
                "tools/python/harness/toolchain/gcc.py",
                "tools/python/harness/toolchain/gcc_variants.py",
            )
        ),
    }
    configuration = read_file(
        root / COMPILER_FLAGS_RELATIVE, missing_ok=True, max_bytes=_LIMIT
    )
    text = configuration.decode("utf-8") if configuration is not None else ""
    flags, compilers = parse_compiler_configuration(text, max_bytes=_LIMIT)
    settings = resolve_compiler_settings(
        source.relative_to(root).as_posix(),
        operands.source_text(source),
        flags,
        compilers,
    )
    compiler = select_configured_compiler(root, settings.compiler_id)
    if trial:
        return select_compiler(root) if os.environ.get("PSX_GCC") else compiler, paths
    explicit = os.environ.get("PSX_GCC")
    if not configured and explicit and Path(explicit) != compiler:
        raise ValueError("explicit compiler differs from attached function metadata")
    expected = [
        *build_compiler_arguments(root, settings.flags)[1:],
        "-E" if "-E" in arguments else "-c",
        str(source),
        "-o",
        str(output),
    ]
    if arguments != expected:
        raise ValueError(
            "compiler arguments differ from the ordered metadata profile; use configured commands or explicit flag-search trials"
        )
    return compiler, paths


@dataclass(frozen=True)
class Dispatch(HarnessRecord):
    root: Path
    arguments: tuple[str, ...]
    compiler: Path
    source: Path | None
    output: Path | None
    state: dict
    fingerprint: str
    watch: PathWatch
    invocation: Invocation
    programs: ProgramSnapshot


def _observe_working_directory() -> dict:
    cwd = Path.cwd()
    return {"path": str(cwd), "identity": observe_input(cwd)}


def plan_compiler(root, arguments, operands, grouped, cwd, *, configured=False):
    """Resolve the native recipe without creating outputs or staging artifacts."""
    sources, output = list(operands.sources), operands.output
    annotated_compiler, metadata_paths = _select_profile_compiler(
        root, arguments, operands, grouped, configured=configured
    )
    compiler = (
        annotated_compiler if annotated_compiler is not None else select_compiler(root)
    )
    executable = _resolve_executable(os.environ.get("PSX_CC_DRIVER") or str(compiler))
    invocation = plan_invocation(
        root,
        arguments,
        sources=sources,
        output=output,
        compiler=compiler,
        executable=str(executable),
        cwd=cwd,
        environment=dict(os.environ),
    )
    return compiler, executable, metadata_paths, invocation


def prepare_configured_dispatch(root: Path, source: Path, output: Path) -> Dispatch:
    """Bind canonical source settings directly without changing the environment."""
    root = root.resolve(strict=True)
    if (
        source.resolve() != source
        or source.suffix != ".c"
        or not source.is_relative_to(root / SOURCE_ROOT)
        or output.resolve() != output
        or output.suffix != ".o"
        or not any(output.is_relative_to(root / name) for name in ("build", "out"))
    ):
        raise ValueError(
            "configured dispatch requires canonical source and object paths"
        )
    arguments, _environment = configured_command(
        root, source, output, allow_grouped=True
    )
    return prepare_dispatch(root, arguments[1:], configured=True)


def prepare_dispatch(
    root: Path, arguments: list[str], *, configured: bool = False
) -> Dispatch:
    """Bind an invocation to its current source, configuration and program inputs."""
    root = root.resolve()
    working_directory = _observe_working_directory()
    operands = inspect_arguments(arguments, cwd=Path(working_directory["path"]))
    sources = list(operands.sources)
    grouped = [
        path
        for path in sources
        if count_function_metadata(operands.source_text(path)) >= 2
    ]
    if type(configured) is not bool:
        raise ValueError("compiler selection mode must be a boolean")
    return _prepare_invocation(
        root, arguments, operands, grouped, working_directory, configured
    )


def _prepare_invocation(
    root, arguments, operands, grouped, working_directory, configured
) -> Dispatch:
    sources, output = list(operands.sources), operands.output
    compiler, executable, metadata_paths, invocation = plan_compiler(
        root,
        arguments,
        operands,
        grouped,
        Path(working_directory["path"]),
        configured=configured,
    )
    source = sources[0] if len(sources) == 1 else None
    preprocessing = invocation.mode == "direct" and "-E" in arguments
    if grouped and (
        len(sources) != 1
        or source.resolve() != source
        or not source.is_relative_to(root / BOF3_SOURCE_ROOT)
        or output is None
        or output.resolve() != output
        or output.suffix != (".i" if preprocessing else ".o")
        or not any(output.is_relative_to(root / name) for name in ("build", "out"))
    ):
        raise ValueError(
            "grouped compilation requires one canonical source and a build/ or out/ object or preprocessed source"
        )
    paths = {*operands.inputs, executable, *metadata_paths}
    cwd = Path(working_directory["path"])
    if cwd.parent != cwd:
        paths.add(cwd)
    environment = dict(os.environ)
    programs = ProgramSnapshot(root, invocation, pin_lookups=True)
    watch = None
    try:
        programs.protect_outputs(
            [
                output,
                output.with_name(output.name + ".s"),
                output.with_name(output.name + ".producer.json"),
            ]
            if output
            else [],
            inputs=[path for path in paths if not path.is_dir()],
        )
        if output is not None:
            output.parent.mkdir(parents=True, exist_ok=True)
        directories = {
            parent for path in paths for parent in path.parents if parent.is_dir()
        }
        directories.add(cwd)
        watch = PathWatch(paths)
        return _capture_dispatch(
            root,
            arguments,
            compiler,
            executable,
            source,
            output,
            grouped,
            sources,
            operands.describe_forced(),
            paths,
            directories,
            watch,
            working_directory,
            environment,
            invocation,
            programs,
            configured,
        )
    except BaseException:
        try:
            if watch is not None:
                watch.close()
        finally:
            programs.close()
        raise


def _capture_dispatch(
    root,
    arguments,
    compiler,
    executable,
    source,
    output,
    grouped,
    sources,
    forced,
    paths,
    directories,
    watch,
    working_directory,
    environment,
    invocation,
    programs,
    configured,
) -> Dispatch:
    observations = {
        str(parent): observe_input(parent) for parent in sorted(directories)
    }
    contents = {}
    for path in sorted(paths):
        observations[str(path)] = observe_input(path)
        if path.is_file():
            contents[str(path)] = hashlib.sha256(
                read_file(path.parent, path.name, max_bytes=64 * 1024 * 1024)
            ).hexdigest()
    state = {
        "working_directory": working_directory,
        "root": str(root),
        "arguments": arguments,
        "compiler": str(compiler),
        "executable": str(executable),
        "source": str(source) if source else None,
        "output": str(output) if output else None,
        "grouped": bool(grouped),
        "compiler_selection": "configured" if configured else "invocation",
        "sources": [str(path) for path in sources],
        "forced_inputs": forced,
        "observations": observations,
        "contents": contents,
        "environment": {name: environment.get(name) for name in _ENVIRONMENT},
        "environment_fingerprint": json_sha256(environment),
        "programs": programs.describe(),
    }
    if invocation.describe() != plan_dispatch(state, environment).describe():
        raise ValueError("compiler stage recipe changed during capture")
    state["recipe"] = invocation.describe()
    dispatch = Dispatch(
        root,
        tuple(arguments),
        compiler,
        source,
        output,
        state,
        json_sha256(state),
        watch,
        invocation,
        programs,
    )
    validate_dispatch(dispatch)
    return dispatch


@lru_cache(maxsize=256)
def _input_path(name: str) -> Path:
    """Reuse lexical paths while checking their identities and content afresh."""
    return Path(name)


def validate_dispatch(dispatch: Dispatch) -> None:
    """Reject source, configuration or argument drift through a live invocation."""
    dispatch.watch.validate()
    dispatch.programs.validate(dispatch.invocation)
    if json_sha256(dispatch.state) != dispatch.fingerprint:
        raise ValueError("compiler invocation binding changed")
    state = dispatch.state
    if not dispatch.programs.matches(state["programs"]):
        raise ValueError("compiler program generation binding changed")
    if state["working_directory"] != _observe_working_directory():
        raise ValueError("compiler working directory changed during dispatch")
    dispatch.programs.protect_outputs(
        [dispatch.output] if dispatch.output else [],
        inputs=[_input_path(name) for name in state["contents"]],
    )
    operands = inspect_arguments(
        list(dispatch.arguments), cwd=Path(state["working_directory"]["path"])
    )
    sources, output = list(operands.sources), operands.output
    if state["compiler_selection"] not in ("configured", "invocation"):
        raise ValueError("compiler selection mode changed")
    grouped = [
        source
        for source in sources
        if count_function_metadata(operands.source_text(source)) >= 2
    ]
    annotated_compiler, _ = _select_profile_compiler(
        dispatch.root,
        list(dispatch.arguments),
        operands,
        grouped,
        configured=state["compiler_selection"] == "configured",
    )
    selected = sources[0] if len(sources) == 1 else None
    if (
        state["sources"] != [str(path) for path in sources]
        or state.get("forced_inputs") != operands.describe_forced()
        or dispatch.source != selected
        or state["source"] != (str(selected) if selected else None)
        or dispatch.output != output
        or state["output"] != (str(output) if output else None)
    ):
        raise ValueError("compiler source or output binding changed")
    if dispatch.compiler != (
        annotated_compiler
        if annotated_compiler is not None
        else select_compiler(dispatch.root)
    ) or state["executable"] != str(
        _resolve_executable(os.environ.get("PSX_CC_DRIVER") or str(dispatch.compiler))
    ):
        raise ValueError("compiler selection changed")
    if (
        state["arguments"] != list(dispatch.arguments)
        or state["compiler"] != str(dispatch.compiler)
        or state["root"] != str(dispatch.root)
    ):
        raise ValueError("compiler invocation differs from its binding")
    if state.get("environment_fingerprint") != json_sha256(dict(os.environ)):
        raise ValueError("compiler environment changed during dispatch")
    if (
        dispatch.invocation.describe() != state["recipe"]
        or plan_dispatch(state, dict(os.environ)).describe() != state["recipe"]
    ):
        raise ValueError("compiler stage recipe changed")
    for name, observation in state["observations"].items():
        if observe_input(_input_path(name)) != observation:
            raise ValueError(f"compiler input or ancestor changed: {name}")
    for name, checksum in state["contents"].items():
        path = _input_path(name)
        if (
            hashlib.sha256(
                read_file(path.parent, path.name, max_bytes=64 * 1024 * 1024)
            ).hexdigest()
            != checksum
        ):
            raise ValueError(f"compiler input changed: {name}")
    if bool(grouped) != state["grouped"]:
        raise ValueError("compiler source grouping changed")
    for name, observation in state["observations"].items():
        if observe_input(_input_path(name)) != observation:
            raise ValueError(f"compiler input or ancestor changed: {name}")
    dispatch.watch.validate()
    dispatch.programs.validate(dispatch.invocation)
    if state["working_directory"] != _observe_working_directory():
        raise ValueError("compiler working directory changed during validation")
    if state.get("environment_fingerprint") != json_sha256(dict(os.environ)):
        raise ValueError("compiler environment changed during validation")
