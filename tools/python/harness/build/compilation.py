"""Fresh ordinary object production with configured source settings."""

from __future__ import annotations

from harness.common.paths import BUILD_ROOT

import fcntl
from contextlib import contextmanager

import os
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess

from harness.build.arguments import read_source
from harness.build.compiler import (
    build_compiler_arguments,
    load_compiler_configuration,
    resolve_compiler_settings,
    select_configured_compiler,
)
from harness.common.process import ProcessCleanupError, run_bounded
from harness.domain.tags import require_single_function


def configured_command(
    root: Path,
    source: Path,
    output: Path,
    *,
    allow_grouped: bool = False,
    preprocess: bool = False,
) -> tuple[list[str], dict[str, str]]:
    """Mirror the configured build's ordered arguments and compiler overlay."""
    text = read_source(source)
    if not allow_grouped:
        require_single_function(text)
    flags, compilers = load_compiler_configuration(root)
    settings = resolve_compiler_settings(
        source.relative_to(root).as_posix(), text, flags, compilers
    )
    environment = dict(os.environ)
    if settings.compiler_id is not None:
        environment["PSX_GCC"] = str(
            select_configured_compiler(root, settings.compiler_id)
        )
    arguments = [
        *build_compiler_arguments(root, settings.flags),
        "-E" if preprocess else "-c",
        str(source),
        "-o",
        str(output),
    ]
    if not Path(arguments[0]).is_file():
        raise FileNotFoundError(f"missing configured compiler driver: {arguments[0]}")
    return arguments, environment


@contextmanager
def _output_lock(output: Path):
    """Serialise writers of one object path.

    Two checks of different targets may compile a shared unit into the same object, so
    the path itself is the lock: without it one reader sees a half-written object and
    reports a link failure that does not exist.
    """
    lock_path = output.with_suffix(output.suffix + ".lock")
    lock_path.parent.mkdir(parents=True, exist_ok=True)
    with open(lock_path, "w") as handle:
        fcntl.flock(handle, fcntl.LOCK_EX)
        try:
            yield
        finally:
            fcntl.flock(handle, fcntl.LOCK_UN)


def compile_object(
    root: Path, source: Path, output: Path
) -> subprocess.CompletedProcess[str]:
    """Run the guarded native driver even when an old object already exists."""
    arguments, environment = configured_command(root, source, output)
    with _output_lock(output):
        result = run_bounded(
            root, arguments, env=environment, output_limit=64 * 1024 * 1024
        )
    if result["failure"]:
        raise RuntimeError(f"object compiler failed: {result['failure']}")
    completed = subprocess.CompletedProcess(
        arguments, result["exit_code"], result["stdout"], result["stderr"]
    )
    return completed


def compile_sources(
    root: Path, sources: list[Path]
) -> subprocess.CompletedProcess[str]:
    """Produce each ordinary miss and retain per-object failure attribution."""
    failures = []
    for source in sources:
        output = root / BUILD_ROOT / source.relative_to(root).with_suffix(".o")
        try:
            result = compile_object(root, source, output)
            if result.returncode == 0:
                continue
            detail = f"{result.stdout or ''}\n{result.stderr or ''}"
        except ProcessCleanupError:
            raise
        except (OSError, RuntimeError, ValueError) as error:
            detail = str(error)
        failures.append(f"FAILED: {output}\n{detail}")
    return subprocess.CompletedProcess([], int(bool(failures)), "\n".join(failures), "")


def compiler_log(result: subprocess.CompletedProcess[str]) -> str:
    log_text = result.stdout
    if result.stderr:
        if log_text:
            log_text += "\n"
        log_text += result.stderr
    return log_text


def compile_objects_parallel(
    root: Path,
    sources: list[Path],
    *,
    jobs: int = 4,
    logs: dict[Path, str] | None = None,
) -> dict[Path, str]:
    """Produce several objects through the same guarded driver, concurrently.

    Each unit keeps its own invocation and its own gates; a wave only overlaps
    them, so the compiler's per-object accounting is unchanged. Returns the
    failure text per source that did not produce its object.
    """
    if jobs < 1:
        raise ValueError("parallel compilation requires at least one job")
    unique = list(dict.fromkeys(sources))
    if not unique:
        return {}

    def build(source: Path) -> tuple[Path, str | None, str]:
        output = root / BUILD_ROOT / source.relative_to(root).with_suffix(".o")
        try:
            result = compile_object(root, source, output)
        except ProcessCleanupError:
            raise
        except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as error:
            # A grouped unit needs its address-scoped route; the batch only warms
            # what one object can carry, so record it and keep the wave moving.
            return source, str(error), ""
        failure = None if result.returncode == 0 else (result.stderr or "failed")
        return source, failure, compiler_log(result) if logs is not None else ""

    failures = {}
    with ThreadPoolExecutor(max_workers=min(jobs, len(unique))) as pool:
        for source, error, log in pool.map(build, unique):
            if logs is not None:
                logs[source] = log
            if error is not None:
                failures[source] = error
    return failures
