"""Run the GCC, maspsx and assembler pipeline under one guarded invocation."""

from __future__ import annotations

from contextlib import contextmanager
import hashlib
import os
import shutil
import sys
import tempfile
from pathlib import Path

from harness.build.arguments import inspect_arguments
from harness.build.dispatch import (
    Dispatch,
    prepare_configured_dispatch,
    prepare_dispatch,
)
from harness.build.execution import Execution, capture_stage, complete_stage
from harness.build.invocation import Stage, select_mode
from harness.build.runtime import qualify_assembler_inspection
from harness.build.translation import prepare_translation
from harness.common.files import atomic_write, read_file
from harness.common.process import ProcessCleanupError, run_bounded
from harness.common.logging import emit_error

_STAGING_PREFIX = ".bof3-cc-"


def select_staging_directory() -> Path:
    """Select a POSIX staging directory without tempfile's write probe."""
    if tempfile.tempdir is not None:
        return Path(os.fsdecode(tempfile.tempdir)).absolute()
    candidates = [os.environ.get(name) for name in ("TMPDIR", "TEMP", "TMP")]
    candidates.extend(("/tmp", "/var/tmp", "/usr/tmp", str(Path.cwd())))
    for candidate in candidates:
        if candidate:
            directory = Path(candidate).absolute()
            if directory.is_dir() and os.access(directory, os.W_OK | os.X_OK):
                return directory
    raise ValueError("no accessible compiler staging directory")


def protect_staging(dispatch: Dispatch, *, inputs: tuple[Path, ...] = ()) -> Path:
    """Check compiler staging families without allocating or publishing files."""
    directory = select_staging_directory()
    dispatch.programs.protect_temporary(
        directory,
        _STAGING_PREFIX,
        inputs=(*[Path(name) for name in dispatch.state["observations"]], *inputs),
    )
    return directory


class CompilerFailure(RuntimeError):
    def __init__(self, status: int) -> None:
        super().__init__(f"compiler stage exited {status}")
        self.status = status


def _execute(
    arguments: list[str],
    environment: dict[str, str],
    *,
    cwd: Path,
    input_text: str | None = None,
    supervisor: tuple[str, ...] | None = None,
) -> str:
    result = run_bounded(
        cwd,
        arguments,
        input_data=input_text.encode() if input_text is not None else None,
        output_limit=64 * 1024 * 1024,
        env=environment,
        supervisor=supervisor,
    )
    failed = result["exit_code"] != 0 or result["failure"]
    status = result["exit_code"] or 2
    status = 128 - status if status < 0 else status
    try:
        if result["stderr"]:
            emit_error(result["stderr"], end="")
        if failed:
            if result["stdout"]:
                emit_error(result["stdout"][-512:])
            if result["failure"]:
                emit_error(f"compiler stage failure: {result['failure']}")
    except BrokenPipeError as error:
        if failed:
            raise CompilerFailure(status) from error
        raise
    if failed:
        raise CompilerFailure(status)
    return result["stdout"]


def _execute_stage(stage: Stage, temporary: Path, execution: Execution) -> str:
    entry, arguments, environment, input_text = capture_stage(stage, temporary)
    execution.check_stage(stage, entry)
    rendered = _execute(
        arguments,
        environment,
        cwd=stage.cwd,
        input_text=input_text,
        supervisor=stage.supervisor,
    )
    execution.events.append(complete_stage(entry, stage, temporary, rendered))
    return rendered


def inspect_assembler_input(
    root: Path, source: Path, output: Path
) -> tuple[bytes, bytes, dict]:
    """Run the build's guarded GCC and maspsx stages without assembling or publishing."""
    if any(
        os.environ.get(name)
        for name in (
            "PSX_CC_DRIVER",
            "PSX_GCC",
            "PSX_AS",
            "PSX_MASPSX",
            "MASPSX_PYTHON",
            "LD_PRELOAD",
            "LD_LIBRARY_PATH",
            "LD_AUDIT",
        )
    ):
        raise ValueError(
            "assembler dependency inspection requires the configured native programs"
        )
    if any(
        os.environ.get(name)
        for name in (
            "CPATH",
            "C_INCLUDE_PATH",
            "CPLUS_INCLUDE_PATH",
            "OBJC_INCLUDE_PATH",
            "DEPENDENCIES_OUTPUT",
            "SUNPRO_DEPENDENCIES",
        )
    ):
        raise ValueError("unsupported compiler include or dependency environment")
    dispatch = prepare_configured_dispatch(root, source, output)
    with _inspection(dispatch) as (temporary, execution):
        invocation = dispatch.invocation
        if invocation.mode != "c" or tuple(
            stage.name for stage in invocation.stages
        ) != ("compiler", "maspsx", "assembler"):
            raise ValueError(
                "assembler dependency inspection requires the configured C pipeline"
            )
        compiler, translator, assembler = invocation.stages
        if any(
            value not in ("-G0", "-EL", "-mips1") for value in assembler.arguments[1:-3]
        ):
            raise ValueError("unsupported assembler flags for dependency inspection")
        description = dispatch.state["programs"]
        qualify_assembler_inspection(description)
        _execute_stage(compiler, temporary, execution)
        dispatch.validate()
        translated = _execute_stage(translator, temporary, execution).encode("utf-8")
        generated = read_file(temporary, "compiler.s", max_bytes=64 * 1024 * 1024)
        execution.check_publication(generated, "compiler.s")
        dispatch.validate()
        return generated, translated, description


LATE_PASSES = ("cse2", "combine", "sched", "lreg", "greg", "sched2", "dbr")


def inspect_compiler_passes(
    root: Path, source: Path, *, stage_name: str | None = None
) -> tuple[dict, dict[str, str]]:
    if stage_name == "diagnose":
        stages = ("combine", "greg", "sched2")
    elif stage_name is None:
        stages = ("rtl", "cse")
    elif stage_name in LATE_PASSES:
        stages = (stage_name,)
    else:
        raise ValueError("unknown compiler inspection stage")
    output = (
        root / "out/assembly-inspection" / source.relative_to(root).with_suffix(".o")
    )
    dispatch = prepare_configured_dispatch(root, source, output)
    with _inspection(dispatch) as (temporary, execution):
        stage = dispatch.invocation.stages[0]
        if stage.name != "compiler" or dispatch.invocation.mode != "c":
            raise ValueError("compiler pass inspection requires a configured C source")
        qualify_assembler_inspection(dispatch.state["programs"])
        entry, arguments, environment, text = capture_stage(stage, temporary)
        execution.check_stage(stage, entry)
        if str(source) not in arguments or any(
            arg.startswith("-I") and not Path(arg[2:]).is_absolute()
            for arg in arguments
        ):
            raise ValueError(
                "pass inspection requires absolute source and include paths"
            )
        _execute(
            [arguments[0], "-da", *arguments[1:]],
            environment,
            cwd=temporary,
            input_text=text,
            supervisor=stage.supervisor,
        )
        dumps = {
            name: read_file(
                temporary, f"{source.name}.{name}", max_bytes=64 << 20
            ).decode("utf-8")
            for name in stages
        }
        dispatch.validate()
        return {
            "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
            "compiler_sha256": hashlib.sha256(
                Path(arguments[0]).read_bytes()
            ).hexdigest(),
            "profile_sha256": hashlib.sha256(
                b"\0".join(
                    os.fsencode(arg)
                    for arg in dispatch.arguments
                    if arg not in (str(source), str(output))
                )
            ).hexdigest(),
            "invocation": dispatch.fingerprint,
        }, dumps


def inspect_preprocessor_input(root: Path, arguments: list[str]) -> tuple[bytes, dict]:
    """Read the configured preprocessing stage directly from private staging."""
    dispatch = prepare_dispatch(root, arguments, configured=True)
    with _inspection(dispatch) as (temporary, execution):
        invocation = dispatch.invocation
        if (
            invocation.mode != "direct"
            or "-E" not in arguments
            or invocation.output is None
            or len(invocation.stages) != 1
        ):
            raise ValueError("expected a configured preprocessing command")
        rendered = _execute_stage(invocation.stages[0], temporary, execution)
        dispatch.validate()
        content = read_file(temporary, "direct-output", max_bytes=64 * 1024 * 1024)
        execution.check_publication(content, "direct-output")
        if rendered:
            print(rendered, end="", flush=True)
        return content, dispatch.state["programs"]


@contextmanager
def _inspection(dispatch: Dispatch):
    """Bind unpublished compiler products to their stages and live program inputs."""
    temporary = None
    cleanup = True
    try:
        invocation = dispatch.invocation
        temporary = Path(
            tempfile.mkdtemp(prefix=_STAGING_PREFIX, dir=protect_staging(dispatch))
        )
        execution = Execution(
            invocation, dispatch.fingerprint, dispatch.state["grouped"], temporary
        )
        dispatch.validate()
        yield temporary, execution
    except ProcessCleanupError:
        cleanup = False
        emit_error(f"compiler cleanup unconfirmed; staging retained: {temporary}")
        raise
    finally:
        try:
            if cleanup and temporary is not None:
                shutil.rmtree(temporary)
                if sys.exc_info()[0] is None:
                    dispatch.validate()
        finally:
            dispatch.close()


def _publish(output: Path, content: bytes, original: bytes | None) -> None:
    quarantine = atomic_write(output.parent, output.name, content, expected=original)
    if quarantine is not None:
        retained = output.parent / quarantine
        if (
            read_file(retained.parent, retained.name, max_bytes=64 * 1024 * 1024)
            == original
        ):
            retained.unlink()


def _publish_recorded(
    execution: Execution,
    output: Path,
    content: bytes,
    original: bytes | None,
    artifact: str,
) -> None:
    execution.check_publication(content, artifact)
    _publish(output, content, original)
    execution.record_publication(output, content, artifact)


def _run(
    root: Path,
    arguments: list[str],
    *,
    dispatch: Dispatch | None = None,
    generation=None,
) -> Execution:
    owns_dispatch = dispatch is None
    if dispatch is not None:
        if dispatch.root != root or dispatch.arguments != tuple(arguments):
            raise ValueError("borrowed compiler dispatch differs from the invocation")
        dispatch.validate()
    cwd = Path.cwd()
    operands = inspect_arguments(arguments, cwd=cwd)
    sources, output = list(operands.sources), operands.output
    select_mode(
        arguments, sources=sources, output=output, cwd=cwd, environment=dict(os.environ)
    )
    temporary = None
    cleanup = True
    publication_started = False
    try:
        if owns_dispatch:
            dispatch = prepare_dispatch(root, arguments)
        temporary_parent = protect_staging(dispatch)
        temporary = Path(tempfile.mkdtemp(prefix=_STAGING_PREFIX, dir=temporary_parent))
        if dispatch.state["working_directory"]["path"] != str(cwd):
            raise ValueError("compiler working directory changed during preparation")
        invocation = dispatch.invocation
        execution = Execution(
            invocation, dispatch.fingerprint, dispatch.state["grouped"], temporary
        )
        dispatch.validate()
        if invocation.mode == "direct":
            original = (
                read_file(
                    output.parent,
                    output.name,
                    missing_ok=True,
                    max_bytes=64 * 1024 * 1024,
                )
                if output
                else None
            )
            staged_output = temporary / "direct-output"
            if original is not None:
                (temporary / "previous-object").write_bytes(original)
            rendered = _execute_stage(invocation.stages[0], temporary, execution)
            dispatch.validate()
            if output:
                publication_started = True
                _publish_recorded(
                    execution,
                    output,
                    read_file(
                        temporary, staged_output.name, max_bytes=64 * 1024 * 1024
                    ),
                    original,
                    "direct-output",
                )
            dispatch.validate()
            print(rendered, end="", flush=True)
            dispatch.validate()
            return execution
        source = invocation.source
        original = read_file(
            output.parent, output.name, missing_ok=True, max_bytes=64 * 1024 * 1024
        )
        if original is not None:
            (temporary / "previous-object").write_bytes(original)
        if invocation.mode == "assembly":
            rendered = _execute_stage(invocation.stages[0], temporary, execution)
        else:
            retained_assembly = output.with_name(output.name + ".s")
            original_assembly = read_file(
                retained_assembly.parent,
                retained_assembly.name,
                missing_ok=True,
                max_bytes=64 * 1024 * 1024,
            )
            if original_assembly is not None:
                (temporary / "previous-assembly").write_bytes(original_assembly)
            _execute_stage(invocation.stages[0], temporary, execution)
            dispatch.validate()
            translated = _execute_stage(invocation.stages[1], temporary, execution)
            unpartitioned = translated
            translated = prepare_translation(
                root, source, translated, dispatch=dispatch, generation=generation
            )
            dispatch.validate()
            partitioned = temporary / "partitioned.s"
            partitioned.write_text(translated)
            execution.record_partition(
                unpartitioned,
                read_file(temporary, "partitioned.s", max_bytes=64 * 1024 * 1024),
            )
            rendered = _execute_stage(invocation.stages[2], temporary, execution)

        dispatch.validate()
        content = read_file(temporary, "translation.o", max_bytes=64 * 1024 * 1024)
        if dispatch.state["grouped"] and not content:
            raise ValueError("grouped assembler produced an empty object")
        dispatch.validate()
        if source.suffix == ".c":
            publication_started = True
            _publish_recorded(
                execution,
                retained_assembly,
                read_file(temporary, "compiler.s", max_bytes=64 * 1024 * 1024),
                original_assembly,
                "compiler.s",
            )
        dispatch.validate()
        publication_started = True
        _publish_recorded(execution, output, content, original, "translation.o")
        dispatch.validate()
        print(rendered, end="", flush=True)
        dispatch.validate()
        return execution
    except ProcessCleanupError:
        cleanup = False
        emit_error(
            f"compiler process cleanup unconfirmed; staging retained: {temporary}"
        )
        raise
    except BaseException:
        if publication_started:
            cleanup = False
            emit_error(
                f"compiler publication failed; inspect output {output} and diagnostic; staging retained: {temporary}"
            )
        raise
    finally:
        try:
            if cleanup and temporary is not None:
                shutil.rmtree(temporary)
                if dispatch is not None and sys.exc_info()[0] is None:
                    dispatch.validate()
        except BaseException:
            emit_error(
                f"compiler cleanup or terminal check failed; inspect output {output}; staging may have been removed: {temporary}"
            )
            raise
        finally:
            if owns_dispatch and dispatch is not None:
                dispatch.close()


def execute_compiler(
    root: Path,
    arguments: list[str],
    *,
    dispatch: Dispatch | None = None,
    generation=None,
) -> tuple[int, dict | None]:
    """Return checked execution evidence; a supplied dispatch remains caller-owned."""
    try:
        execution = _run(
            root.resolve(), arguments, dispatch=dispatch, generation=generation
        )
        evidence = execution.finish()
        return 0, evidence
    except CompilerFailure as error:
        return error.status, None
    except BrokenPipeError:
        return 1, None


def run_compiler(root: Path, arguments: list[str]) -> int:
    """Preserve the compiler CLI exit-status interface without dropping its gates."""
    status, _ = execute_compiler(root, arguments)
    return status
