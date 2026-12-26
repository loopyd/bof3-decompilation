"""Fresh ordinary object production with configured source settings."""

from __future__ import annotations

from harness.common.paths import BUILD_ROOT
from harness.common.digests import json_sha256
from harness.common.inputs import InputBatch
from harness.common.models import HarnessRecord, dataclass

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
from harness.common.resources import compile_jobs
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


def _file_identity(root: Path, path: Path, *, batch=None) -> str:
    if batch is None:
        with InputBatch(root) as inputs:
            return _file_identity(root, path, batch=inputs)
    state, content = batch.read(
        path, max_bytes=64 << 20, include_metadata=True, single_link=True
    )
    if not content:
        raise ValueError(f"missing or empty compiler artifact: {path}")
    return json_sha256(state)


def configured_inputs(root, source, output, *, batch=None):
    arguments, environment = configured_command(root, source, output)
    return json_sha256(
        [arguments, environment, _file_identity(root, source, batch=batch)]
    )


@dataclass(frozen=True)
class ProducedObject(HarnessRecord):
    source: Path
    output: Path
    inputs: str
    identity: str

    @classmethod
    def capture(cls, root, source, output, inputs):
        with InputBatch(root) as batch:
            if configured_inputs(root, source, output, batch=batch) != inputs:
                raise ValueError(f"compiler inputs changed: {source}")
            return cls(
                source, output, inputs, _file_identity(root, output, batch=batch)
            )

    def verify(self, root, source, output):
        if self != self.capture(root, source, output, self.inputs):
            raise ValueError(f"compiler output changed before comparison: {output}")


def compile_object(
    root: Path, source: Path, output: Path, *, produced=None
) -> subprocess.CompletedProcess[str]:
    """Run the guarded native driver even when an old object already exists."""
    with _output_lock(output):
        arguments, environment = configured_command(root, source, output)
        inputs = json_sha256([arguments, environment, _file_identity(root, source)])
        before = output.lstat() if output.exists() else None
        result = run_bounded(
            root, arguments, env=environment, output_limit=64 * 1024 * 1024
        )
        if not result["failure"] and result["exit_code"] == 0:
            if before is not None and os.path.samestat(before, output.lstat()):
                raise RuntimeError(f"compiler did not publish a fresh object: {output}")
            proof = ProducedObject.capture(root, source, output, inputs)
            if produced is not None:
                produced[source] = proof
    if result["failure"]:
        raise RuntimeError(f"object compiler failed: {result['failure']}")
    completed = subprocess.CompletedProcess(
        arguments, result["exit_code"], result["stdout"], result["stderr"]
    )
    return completed


def compile_sources(root: Path, sources: list[Path]) -> dict[Path, ProducedObject]:
    """Return only fresh successes; missing sources require individual diagnosis."""
    produced = {}
    jobs = min(9, compile_jobs(len(sources)))
    compile_objects_parallel(root, sources, jobs=jobs, produced=produced)
    return produced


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
    produced: dict[Path, ProducedObject] | None = None,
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

    if produced is not None:
        for source in unique:
            produced.pop(source, None)

    def build(source: Path) -> tuple[Path, str | None, str]:
        output = root / BUILD_ROOT / source.relative_to(root).with_suffix(".o")
        try:
            result = compile_object(root, source, output, produced=produced)
        except ProcessCleanupError:
            raise
        except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as error:
            # A grouped unit needs its address-scoped route; the batch only warms
            # what one object can carry, so record it and keep the wave moving.
            return source, str(error), ""
        failure = None if result.returncode == 0 else (result.stderr or "failed")
        return source, failure, compiler_log(result) if logs is not None else ""

    failures = {}
    with ThreadPoolExecutor(max_workers=compile_jobs(len(unique), jobs)) as pool:
        for source, error, log in pool.map(build, unique):
            if logs is not None:
                logs[source] = log
            if error is not None:
                failures[source] = error
    return failures
