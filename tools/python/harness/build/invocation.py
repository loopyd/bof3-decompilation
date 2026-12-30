"""Describe and render compiler stages without executing or allocating artifacts."""

from __future__ import annotations

import os
import shutil
import sys
from dataclasses import field
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path

from harness.build.arguments import Argument, parse_arguments
from harness.build.runtime import ASSEMBLER_POLICY, GCC_POLICY, MASPSX_POLICY, Runtime
from harness.common.digests import digest
from harness.common.process import resolve_supervisor


@dataclass(frozen=True, slots=True)
class Artifact(HarnessRecord):
    name: str

    def __post_init__(self) -> None:
        if self.name not in {
            "root",
            "direct-output",
            "compiler.s",
            "partitioned.s",
            "translation.o",
        }:
            raise ValueError("unknown compiler staging artifact")

    def render(self, temporary: Path) -> str:
        if not temporary.is_absolute():
            raise ValueError("compiler staging directory must be absolute")
        return str(temporary if self.name == "root" else temporary / self.name)


def _describe_value(value: str | Artifact) -> dict:
    return (
        {"artifact": value.name} if isinstance(value, Artifact) else {"literal": value}
    )


@dataclass(frozen=True, slots=True)
class Stage(HarnessRecord):
    name: str
    arguments: tuple[str | Artifact, ...]
    environment: tuple[tuple[str, str | Artifact], ...] = field(repr=False)
    cwd: Path
    stdin: Artifact | None = None
    output: Artifact | None = None
    files: tuple[int, ...] = ()
    supervisor: tuple[str, ...] = field(default_factory=resolve_supervisor)
    runtime: Runtime | None = None

    def parse_compiler_arguments(self) -> tuple[Argument, ...]:
        """Classify compiler operands while keeping generated artifact slots opaque."""
        values = []
        artifact_index = None
        for index, argument in enumerate(self.arguments[1:]):
            if isinstance(argument, Artifact):
                if artifact_index is not None or argument != self.output:
                    raise ValueError("compiler stage contains an unexpected artifact")
                artifact_index = index
                values.append("")
            elif isinstance(argument, str):
                values.append(argument)
            else:
                raise ValueError("compiler stage contains an invalid argument value")
        parsed = parse_arguments(values, generated_output=artifact_index is not None)
        outputs = []
        offset = 0
        for argument in parsed:
            offset += len(argument.tokens)
            if argument.role == "output":
                outputs.append(offset - 1)
        if artifact_index is not None and outputs != [artifact_index]:
            raise ValueError("generated compiler output differs from its argument role")
        return parsed

    def describe(self) -> dict:
        return {
            "name": self.name,
            "arguments": [_describe_value(value) for value in self.arguments],
            "environment_fingerprint": digest(
                {name: _describe_value(value) for name, value in self.environment}
            ),
            "temporary_environment": {
                name: value.name
                for name, value in self.environment
                if isinstance(value, Artifact)
            },
            "cwd": str(self.cwd),
            "stdin": self.stdin.name if self.stdin is not None else None,
            "output": self.output.name if self.output is not None else None,
            "files": list(self.files),
            "supervisor": list(self.supervisor),
            "runtime": self.runtime.describe() if self.runtime is not None else None,
        }

    def render(self, temporary: Path) -> tuple[list[str], dict[str, str]]:
        if not temporary.is_absolute():
            raise ValueError("compiler staging directory must be absolute")
        return (
            [
                value.render(temporary) if isinstance(value, Artifact) else value
                for value in self.arguments
            ],
            {
                name: value.render(temporary) if isinstance(value, Artifact) else value
                for name, value in self.environment
            },
        )


@dataclass(frozen=True, slots=True)
class Invocation(HarnessRecord):
    mode: str
    source: Path | None
    output: Path | None
    stages: tuple[Stage, ...]

    def describe(self) -> dict:
        return {
            "schema": "bof3.compiler-invocation/v3",
            "mode": self.mode,
            "source": str(self.source) if self.source is not None else None,
            "output": str(self.output) if self.output is not None else None,
            "stages": [stage.describe() for stage in self.stages],
        }


def plan_dispatch(state: dict, environment: dict[str, str]) -> Invocation:
    """Build the same stage recipe for capture, execution and fresh verification."""
    return plan_invocation(
        Path(state["root"]),
        state["arguments"],
        sources=[Path(name) for name in state["sources"]],
        output=Path(state["output"]) if state["output"] is not None else None,
        compiler=Path(state["compiler"]),
        executable=state["executable"],
        cwd=Path(state["working_directory"]["path"]),
        environment=environment,
        candidate=state.get("candidate_path"),
    )


def _compiler_environment(
    root: Path, compiler: Path, environment: dict, cwd: Path
) -> dict:
    executable = str(compiler)
    search = os.pathsep.join(
        str(cwd / entry)
        for entry in environment.get("PATH", os.defpath).split(os.pathsep)
    )
    resolved = (
        shutil.which(executable, path=search) if "/" not in executable else executable
    )
    if resolved is None:
        raise ValueError(f"missing compiler: {compiler}")
    directory = str((cwd / resolved).parent)
    return {
        **environment,
        "GCC_EXEC_PREFIX": directory + "/",
        "COMPILER_PATH": directory,
        "PATH": os.pathsep.join(
            [
                directory,
                str(root / "toolchains/psyqo/bin"),
                environment.get("PATH", ""),
            ]
        ),
    }


def _resolve_version(arguments: tuple[str, ...], environment: dict[str, str]) -> str:
    version = environment.get("ASPSX_VERSION", "2.56")
    for argument in parse_arguments(arguments):
        if argument.role == "option" and argument.value.startswith("-Wa,"):
            for flag in argument.value[4:].split(","):
                if flag.startswith("--aspsx-version="):
                    version = flag.split("=", 1)[1]
    return version


def _replace_output(arguments: tuple[str, ...], output: Artifact) -> list:
    result = []
    position = None
    for argument in parse_arguments(arguments):
        if argument.role == "output":
            continue
        if argument.role == "delimiter":
            position = len(result)
        result.extend(argument.tokens)
    position = len(result) if position is None else position
    return [*result[:position], "-o", output, *result[position:]]


def _assembler_flags(arguments: tuple[str, ...]) -> list[str]:
    return [
        flag
        for argument in parse_arguments(arguments)
        if argument.role == "option" and argument.value.startswith("-Wa,")
        for flag in argument.value[4:].split(",")
        if flag and flag != "--expand-div" and not flag.startswith("--aspsx-version=")
    ]


def _compiler_arguments(arguments: tuple[str, ...], assembly: Artifact) -> list:
    result = []
    position = None
    for argument in parse_arguments(arguments):
        if argument.role == "output" or (
            argument.role == "option" and argument.value == "-c"
        ):
            continue
        if argument.role == "option" and argument.value.startswith("-Wa,"):
            retained = _assembler_flags(argument.tokens)
            if retained:
                result.append("-Wa," + ",".join(retained))
        else:
            if argument.role == "delimiter":
                position = len(result)
            result.extend(argument.tokens)
    position = len(result) if position is None else position
    return [*result[:position], "-S", "-o", assembly, *result[position:]]


def select_mode(
    arguments: list[str] | tuple[str, ...],
    *,
    sources: list[Path],
    output: Path | None,
    cwd: Path,
    environment: dict[str, str],
) -> tuple[str, Path | None]:
    """Validate the supported branch before allocating compiler staging."""
    options = {
        argument.value
        for argument in parse_arguments(arguments)
        if argument.role == "option"
    }
    compile_mode = "-c" in options and not any(
        flag in options for flag in ("-E", "-S", "-M", "-MM")
    )
    named = [path for path in sources if path.suffix in {".c", ".s", ".S"}]
    driver = environment.get("PSX_CC_DRIVER")
    if compile_mode and not driver and (len(named) != 1 or output is None):
        raise ValueError(
            "bin/cc expects exactly one .c/.s/.S source and a -o output for -c"
        )
    if (
        not compile_mode
        and not driver
        and not options.intersection({"-E", "-M", "-MM", "-S"})
    ):
        raise ValueError(
            "link mode is unsupported; compile with -c and link with bin/ld"
        )
    if driver or not compile_mode:
        return "direct", named[0] if len(named) == 1 else None
    return ("c" if named[0].suffix == ".c" else "assembly"), named[0]


def plan_invocation(
    root: Path,
    arguments: list[str] | tuple[str, ...],
    *,
    sources: list[Path],
    output: Path | None,
    compiler: Path,
    executable: str,
    cwd: Path,
    environment: dict[str, str],
    candidate: str | None = None,
) -> Invocation:
    """Freeze ordered stage recipes from explicit inputs, preserving branch behavior."""
    if not root.is_absolute() or not cwd.is_absolute():
        raise ValueError("compiler recipe root and working directory must be absolute")
    # PsyQ GCC ignores joined forced inputs. Pass the same operands we inspected.
    arguments = tuple(
        token
        for argument in parse_arguments(arguments)
        for token in (
            (argument.role, argument.value)
            if argument.role in {"-include", "-imacros"}
            else argument.tokens
        )
    )
    environment = dict(environment)
    mode, source = select_mode(
        arguments, sources=sources, output=output, cwd=cwd, environment=environment
    )
    if candidate is not None:
        if mode != "c" or source is None or arguments.count(str(source)) != 1:
            raise ValueError("candidate requires a single configured C compilation")
        arguments = (
            f"-I{source.parent}",
            *(candidate if arg == str(source) else arg for arg in arguments),
        )
    driver = environment.get("PSX_CC_DRIVER")
    base = {**environment, "PYTHONDONTWRITEBYTECODE": "1", "TMPDIR": Artifact("root")}
    compiler_environment = _compiler_environment(root, compiler, base, cwd)

    def stage(name, argv, values, *, stdin=None, produced=None, files=(), runtime=None):
        return Stage(
            name,
            tuple(argv),
            tuple(sorted(values.items())),
            cwd,
            stdin,
            produced,
            files,
            runtime=runtime,
        )

    if mode == "direct":
        produced = Artifact("direct-output") if output is not None else None
        argv = _replace_output(arguments, produced) if produced else list(arguments)
        return Invocation(
            "direct",
            source,
            output,
            (
                stage(
                    "direct",
                    [executable, *argv],
                    base if driver else compiler_environment,
                    produced=produced,
                    runtime=None if driver else Runtime(GCC_POLICY, root),
                ),
            ),
        )
    assembler = environment.get("PSX_AS") or str(root / "bin/as")
    produced = Artifact("translation.o")
    assembler_arguments = [assembler, *_assembler_flags(arguments), "-o", produced]
    if mode == "assembly":
        operand = next(
            argument.value
            for argument in parse_arguments(arguments)
            if argument.role == "source" and cwd / argument.value == source
        )
        return Invocation(
            "assembly",
            source,
            output,
            (
                stage(
                    "assembler",
                    [*assembler_arguments, operand],
                    base,
                    produced=produced,
                    runtime=Runtime(ASSEMBLER_POLICY, root),
                ),
            ),
        )
    assembly = Artifact("compiler.s")
    maspsx = environment.get("PSX_MASPSX") or str(root / "third_party/maspsx/maspsx.py")
    override = environment.get("MASPSX_PYTHON")
    interpreter = override or str(Path(sys.executable).resolve(strict=True))
    python_flags = ("-P",) if override else ("-P", "-S", "-B")
    # The native default uses only stdlib and the vendored package, without site
    # initialization, virtual-env hooks, or inherited Python path configuration.
    python_environment = {
        **{
            name: value for name, value in base.items() if not name.startswith("PYTHON")
        },
        "PYTHONDONTWRITEBYTECODE": "1",
        "PYTHONPATH": str(root / "third_party/maspsx"),
    }
    expand = any(
        "--expand-div" in argument.value[4:].split(",")
        for argument in parse_arguments(arguments)
        if argument.role == "option" and argument.value.startswith("-Wa,")
    )
    return Invocation(
        "c",
        source,
        output,
        (
            stage(
                "compiler",
                [executable, *_compiler_arguments(arguments, assembly)],
                compiler_environment,
                produced=assembly,
                runtime=Runtime(GCC_POLICY, root),
            ),
            stage(
                "maspsx",
                [
                    interpreter,
                    *python_flags,
                    maspsx,
                    "--aspsx-version=" + _resolve_version(arguments, environment),
                    *(["--expand-div"] if expand else []),
                ],
                python_environment,
                stdin=assembly,
                files=(1 + len(python_flags),),
                runtime=Runtime(MASPSX_POLICY, root),
            ),
            stage(
                "assembler",
                [*assembler_arguments, Artifact("partitioned.s")],
                base,
                produced=produced,
                runtime=Runtime(ASSEMBLER_POLICY, root),
            ),
        ),
    )
