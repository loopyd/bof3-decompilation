"""Measure pinned C variants through the native compiler and restore the source."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shlex
import shutil
import signal
import subprocess
import sys
import tempfile
from pathlib import Path
from threading import current_thread, main_thread
from time import perf_counter_ns, time

from harness.analysis.coordination import sweep_slot
from harness.match.sweep_receipts import token_fingerprint
from harness.common import profiling
from harness.common.cli import run_main
from harness.common.process import ProcessCleanupError, run_bounded
from harness.common.io import repo_layout
from harness.common.logging import emit_error, emit_json, emit_warning
from harness.common.models import FrozenHarnessModel
from harness.repository.memory import InMemoryCache
from typing import Any

USAGE = (
    "usage: bin/harness lift sweep SELECTOR SOURCE_PATH "
    "[--keep-best] [--subprocess] VARIANT1.c [VARIANT2.c ...]"
)
EXAMPLE = "bin/harness lift sweep exe/logo@0xADDRESS src/x.c a.c b.c"

_SUBPROCESS_COMPARE = """
import json
import os
import sys
from harness.cli import main
from harness.common.process import ProcessCleanupError

try:
    code = main(sys.argv[2:])
except ProcessCleanupError as error:
    os.write(int(sys.argv[1]), b"1")
    payload = {"message": str(error), "observed": error.observed}
    os.write(int(sys.argv[1]), json.dumps(payload).encode("utf-8"))
    raise
raise SystemExit(code)
"""


def _run_owned(command: list[str], directory: str | Path) -> dict:
    result = run_bounded(
        Path(directory), command, output_limit=64 * 1024 * 1024, errors="strict"
    )
    if result["failure"]:
        raise RuntimeError(f"sweep command aborted: {result['failure']}")
    return result


def _measure(selector: str) -> dict:
    with tempfile.TemporaryFile() as cleanup:
        command = [
            sys.executable,
            "-c",
            _SUBPROCESS_COMPARE,
            str(cleanup.fileno()),
            "lift",
            "asm-diff",
            selector,
            "--detail",
            "full",
        ]
        try:
            result = run_bounded(
                Path(repo_layout().root),
                command,
                output_limit=64 * 1024 * 1024,
                errors="strict",
                pass_fds=(cleanup.fileno(),),
            )
        finally:
            cleanup.seek(0)
            retained = cleanup.read()
            if retained:
                error = ProcessCleanupError(
                    "isolated comparison cleanup is unconfirmed"
                )
                try:
                    payload = json.loads(retained[1:])
                    error = ProcessCleanupError(payload["message"])
                    error.observed = payload["observed"]
                except (KeyError, TypeError, ValueError):
                    error.add_note("comparison cleanup details could not be decoded")
                raise error
    if result["failure"]:
        raise RuntimeError(f"sweep comparison aborted: {result['failure']}")
    if result["exit_code"] not in (0, 1):
        raise RuntimeError(
            (result["stderr"] or result["stdout"])[-400:] or "comparison failed"
        )
    response = json.loads(result["stdout"])
    return _diagnostics(response["result"])


class _FastContext(FrozenHarnessModel):
    repo: Any
    request: Any
    resolved: dict[str, Any]
    commands: list[list[str]]
    directory: str
    manifests: dict[str, Any]


def _ninja_compile_commands(
    repo, object_path: Path, source: Path
) -> tuple[list[list[str]], str] | None:
    """Return ninja's own compile command for one object without running the graph.

    ``ninja -t commands`` prints the recipe ninja would execute; it does not run
    CMake, re-verify globs, refresh the pinned inventory or walk the graph, so it
    gives the exact compiler invocation for the price of a ninja lookup.
    """

    build_tree = Path(repo.root) / "build" / "cmake"
    if not (build_tree / "build.ninja").is_file():
        return None
    # Ninja reports object targets by their absolute path in this generated tree.
    target = str(object_path.resolve())
    result = subprocess.run(
        ["ninja", "-C", str(build_tree), "-t", "commands", target],
        check=False,
        capture_output=True,
        text=True,
    )
    if result.returncode != 0:
        relative = os.path.relpath(object_path, build_tree)
        result = subprocess.run(
            ["ninja", "-C", str(build_tree), "-t", "commands", relative],
            check=False,
            capture_output=True,
            text=True,
        )
    if result.returncode != 0:
        return None
    for line in result.stdout.splitlines():
        if " -c " not in line or source.name not in line:
            continue
        # Ninja recipes here are ``cd DIR && mkdir ... && <compiler> ...``.  Run the
        # segments directly (no shell) so the measurement costs one compiler
        # invocation instead of the whole per-invocation pipeline.
        working = str(repo.root)
        body = line
        match = re.match(r"cd\s+(\S+)\s+&&\s+(.*)$", line)
        if match:
            working = match.group(1)
            body = match.group(2)
        segments = [
            segment.strip() for segment in body.split(" && ") if segment.strip()
        ]
        commands: list[list[str]] = []
        for segment in segments:
            if any(character in segment for character in "|;<>$`*"):
                return None
            commands.append(shlex.split(segment))
        if not any("-c" in command for command in commands):
            return None
        return commands, working
    return None


def _prepare_fast(source: Path) -> _FastContext | None:
    """Resolve the comparison and compile command once, or return None.

    Any missing input (no compile database entry, unresolved selector, no
    ownership) simply declines the fast path; the caller falls back to the
    subprocess route rather than reporting a new failure mode.
    """

    try:
        from harness.match._asm_diff_payload import AsmDiffRequest
        from harness.match._asm_diff_run import _asm_diff_resolve
        from harness.match.flag_search import _compile_command

        repo = repo_layout()
        request = AsmDiffRequest(source_path=source)
        from harness.domain.manifests import load_target_manifests

        manifests = load_target_manifests(repo.root)
        resolved = _asm_diff_resolve(repo, request, manifests=manifests)
        command_and_cwd = _ninja_compile_commands(repo, resolved["object_path"], source)
        if command_and_cwd is None:
            single, directory = _compile_command(repo, source)
            commands, directory = [single], str(directory)
        else:
            commands, directory = command_and_cwd
    except ProcessCleanupError:
        raise
    except Exception:
        return None
    if not commands:
        return None
    return _FastContext(
        repo=repo,
        request=request,
        resolved=resolved,
        commands=commands,
        directory=directory,
        manifests=manifests,
    )


class CompileFailure(RuntimeError):
    pass


def _measure_compiled(context: _FastContext) -> dict:
    """Compile the installed variant with the canonical command and compare."""

    from harness.match._asm_diff_run import _asm_diff_compare

    started = perf_counter_ns()
    if work := profiling.active:
        work.add("sweep_compiles")
    for command in context.commands:
        compile_result = _run_owned(command, context.directory)
        if compile_result["exit_code"] != 0:
            raise CompileFailure(
                (compile_result["stdout"] + compile_result["stderr"]).strip()[-400:]
            )
    if work:
        work.elapsed("sweep_compile_ns", started)
    started = perf_counter_ns()
    payload = _asm_diff_compare(
        context.repo, context.request, context.resolved, manifests=context.manifests
    )
    if work:
        work.elapsed("sweep_compare_ns", started)
    return _diagnostics(payload)


def _diagnostics(payload):
    return {
        "instruction_count": payload["instruction_count"],
        "first_mismatch": payload["first_mismatch"],
        "original_size": payload["original_size"],
        "current_size": payload["current_size"],
        "byte_match": payload["byte_match"],
        "patch": Path(payload["outputs"]["diff"]).read_text(encoding="utf-8"),
    }


def _run(args: argparse.Namespace) -> int:
    deadline = args.probe_deadline
    if deadline is not None and time() + len(args.variants) >= deadline:
        emit_error("shape-sweep: insufficient probe window before admission")
        return 2
    started = perf_counter_ns()
    with sweep_slot(repo_layout().root):
        if work := profiling.active:
            work.elapsed("sweep_admission_ns", started)
        cancelled = False

        def cancel(signum, frame):
            nonlocal cancelled
            cancelled = True

        previous = {}
        try:
            if current_thread() is main_thread():
                for sig in (signal.SIGTERM, signal.SIGHUP):
                    previous[sig] = signal.signal(sig, cancel)
            return _run_sweep(args, lambda: cancelled)
        finally:
            for sig, handler in previous.items():
                signal.signal(sig, handler)


def _run_sweep(args: argparse.Namespace, cancelled) -> int:
    selector = args.selector
    source = args.source
    variants = list(args.variants)
    keep_best = args.keep_best
    if not source.is_file():
        emit_error(f"shape-sweep: source path does not exist: {source}")
        return 2

    if not variants or any(not Path(path).is_file() for path in variants):
        emit_error("shape-sweep: expected a nonempty list of existing variant files")
        return 2
    started = perf_counter_ns()
    context = None if args.subprocess else _prepare_fast(source)
    if work := profiling.active:
        work.elapsed("sweep_prepare_ns", started)
    measured = InMemoryCache("sweep.measurements", maxsize=128)
    records = []
    route = "in-process" if context is not None else "subprocess"

    best_file: Path | None = None
    best_insn = -1
    backup: Path | None = None
    cleanup_unconfirmed = False
    completed = False
    ready = False
    try:
        descriptor, name = tempfile.mkstemp()
        os.close(descriptor)
        backup = Path(name)
        baseline = source.read_bytes()
        backup.write_bytes(baseline)
        if backup.read_bytes() != baseline:
            raise RuntimeError(f"shape-sweep: invalid PRE backup {backup}")
        baseline_hash = hashlib.sha256(baseline).hexdigest()
        if args.baseline_sha256 and args.baseline_sha256 != baseline_hash:
            ready = False
            emit_error("shape-sweep: baseline SHA-256 changed before admission")
            return 2
        scored = 0
        failed = 0
        ready = True
        started = perf_counter_ns()
        for variant_name in variants:
            estimate = max(1.0, (perf_counter_ns() - started) / 1e9 / max(scored, 1))
            if cancelled() or (
                args.probe_deadline is not None
                and time() + estimate * (len(variants) - scored) >= args.probe_deadline
            ):
                emit_error(
                    f"shape-sweep: cancelled or insufficient time; scored={scored} unrun={len(variants) - scored}"
                )
                return 2
            variant = Path(variant_name)
            shutil.copyfile(variant, source)
            content = source.read_bytes()
            diagnostics = None
            if (cached := measured.get(content)) is not None:
                if work:
                    work.add("sweep_reused")
                diagnostics = cached
            elif context is not None:
                try:
                    diagnostics = _measure_compiled(context)
                    measured.set(content, diagnostics)
                except ProcessCleanupError:
                    raise
                except CompileFailure as error:
                    failed = 1
                    emit_error(f"shape-sweep: {variant.name}: {error}")
                    return 2
                except Exception as error:
                    emit_warning(f"fast route declined: {error}")
                    route = "subprocess"
                    context = None
                    measured.clear()
                    diagnostics = _measure(selector)
            else:
                diagnostics = _measure(selector)
            matched = diagnostics["instruction_count"]["matching"]
            if not isinstance(matched, int) or diagnostics["current_size"] is None:
                failed = 1
                emit_error(f"unscored:{variant.name}")
                return 2
            records.append(
                dict(
                    selector=selector,
                    variant=variant_name,
                    source_sha256=hashlib.sha256(content).hexdigest(),
                    tokens_sha256=token_fingerprint(content.decode()),
                    **diagnostics,
                )
            )
            scored += 1
            if int(matched) > best_insn:
                best_insn = int(matched)
                best_file = variant
        if cancelled():
            emit_error(f"shape-sweep: cancelled; scored={scored} unrun=0")
            return 2
        completed = True
        return 0
    except ProcessCleanupError as error:
        cleanup_unconfirmed = True
        recovery = f"source={source}; PRE={backup}"
        error.add_note(f"sweep recovery retained; {recovery}")
        emit_error(f"shape-sweep: cleanup unconfirmed; retained {recovery}")
        raise
    finally:
        if not cleanup_unconfirmed:
            if completed and keep_best and best_file is not None:
                shutil.copyfile(best_file, source)
            elif ready:
                source.write_bytes(baseline)
                if source.read_bytes() != baseline:
                    raise RuntimeError(f"shape-sweep: restore failed; PRE={backup}")
            if backup is not None:
                backup.unlink(missing_ok=True)
            if ready:
                emit_json(
                    dict(
                        route=route,
                        variants=records,
                        batch=dict(
                            id=args.batch_id,
                            baseline_sha256=baseline_hash,
                            submitted=len(variants),
                            scored=scored,
                            failed=failed,
                            unrun=len(variants) - scored - failed,
                        ),
                        retained=str(best_file)
                        if completed and keep_best and best_file
                        else None,
                    )
                )


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness lift sweep", description=__doc__)
    parser.add_argument("selector", help="TARGET@0xADDRESS")
    parser.add_argument("source", type=Path, help="source file the variants replace")
    parser.add_argument("variants", nargs="+", help="candidate clean-C files")
    parser.add_argument(
        "--baseline-sha256", help="require this source digest after admission"
    )
    parser.add_argument(
        "--batch-id", help="emit a sweep_batch accounting row with this producer ID"
    )
    parser.add_argument(
        "--probe-deadline",
        type=int,
        help="Unix seconds reserved boundary for ending probes and restoring source",
    )
    parser.add_argument(
        "--keep-best", action="store_true", help="leave the best variant installed"
    )
    parser.add_argument(
        "--subprocess",
        action="store_true",
        help="force the legacy per-variant subprocess measurement route",
    )
    parser.set_defaults(handler=_run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)
