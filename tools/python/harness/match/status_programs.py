"""Observe ordinary status producers through their configured native bootstrap."""

from __future__ import annotations

from harness.common.paths import BUILD_ROOT

from concurrent.futures import ThreadPoolExecutor
from functools import partial
from io import StringIO
import json
import os
from pathlib import Path
import sys

from harness.build.compilation import (
    ProducedObject,
    configured_command,
    configured_inputs,
)
from harness.build.compiler import COMPILER_INPUTS
from harness.build.dispatch import compiler_environment, inspect_compiler
from harness.build.invocation import Invocation, Stage

from harness.build.programs import ProgramSnapshot, describe_inputs
from harness.common.digests import digest

from harness.common.inputs import InputBatch
from harness.common.observation import PathWatch
from harness.common.process import run_bounded
from harness.common.resources import compile_jobs
from harness.common.io import file_sha256, repo_layout, unique_object

_SUPPORTED_CC_SHA256 = (
    "03beb440f6788826c8e8b1bba6ecd5718f1c41d24db25d76482f1fa4e2e489de"
)

_PYTHON_ENV_SHA256 = "04eee0b601b47d438b012a33dada20d8dfbd1e31ea6377fbc061ea843a6e75bc"

_INPUTS = (
    *COMPILER_INPUTS,
    ".venv/pyvenv.cfg",
    "tools/python/harness/__init__.py",
    "tools/python/harness/build/__init__.py",
    "tools/python/harness/common/__init__.py",
    "tools/python/harness/domain/__init__.py",
    "tools/python/harness/toolchain/__init__.py",
    "tools/python/harness/match/__init__.py",
    "tools/python/harness/decomp/__init__.py",
    "tools/python/harness/common/cli.py",
    "tools/python/harness/common/artifacts.py",
    "tools/python/harness/domain/policy.py",
    "tools/python/harness/match/_asm_diff_payload.py",
    "tools/python/harness/match/_asm_diff_run.py",
    "tools/python/harness/match/_asm_disasm.py",
    "tools/python/harness/match/_asm_link.py",
    "tools/python/harness/match/_asm_resolve.py",
    "tools/python/harness/match/asm_diff.py",
    "tools/python/harness/match/images.py",
    "tools/python/harness/match/grouped.py",
    "tools/python/harness/match/members.py",
    "tools/python/harness/match/extraction.py",
    "tools/python/harness/match/callsites.py",
    "tools/python/harness/build/support.py",
    "tools/python/harness/match/support.py",
    "tools/python/harness/match/storage.py",
    "tools/python/harness/match/status_cache.py",
    "tools/python/harness/match/status_programs.py",
    "tools/python/harness/decomp/preflight.py",
    "tools/python/harness/decomp/status.py",
)


def _helper_inputs(root: Path) -> dict:
    with InputBatch(root) as batch:
        result = {
            name: batch.read(root / name, max_bytes=4 << 20, single_link=True)[0]
            for name in _INPUTS
        }
    if any(value is None for value in result.values()):
        raise ValueError("status compiler helper is missing")
    if (
        result["bin/cc"]["sha256"] != _SUPPORTED_CC_SHA256
        or result["bin/python-env"]["sha256"] != _PYTHON_ENV_SHA256
    ):
        raise ValueError("unsupported status compiler bootstrap")
    return result


class _CompilerLog(StringIO):
    """Bound the retained diagnostic tail even for a noisy compiler."""

    def __init__(self, peer: _CompilerLog | None = None) -> None:
        super().__init__()
        self._peer = peer
        self._written = 0

    def write(self, text: str) -> int:
        counter = self._peer if self._peer is not None else self
        counter._written += len(text.encode("utf-8"))
        if counter._written > 64 * 1024 * 1024:
            raise ValueError("object compiler failed: output limit")
        limit = 64 * 1024
        if self.tell() + len(text) > limit:
            tail = (self.getvalue() + text[-limit:])[-limit:]
            self.seek(0)
            self.truncate()
            super().write("[earlier compiler output truncated]\n")
            super().write(tail)
            return len(text)
        return super().write(text)


def _local_driver(
    root: Path, arguments: list[str], environment: dict[str, str]
) -> bool:
    interpreter = str(root / ".venv/bin/python")
    return (
        Path.cwd() == root
        and sys.executable == interpreter
        and sys.flags.safe_path
        and environment == dict(os.environ)
        and environment.get("PYTHON") == interpreter
        and (environment.get("PSX_PYTHON") or interpreter) == interpreter
        and environment.get("PYTHONPATH") == str(root / "tools/python")
        and Path(arguments[0]) == root / "bin/cc"
        and Path(__file__).resolve().parents[4] == root
    )


def _inspection(root: Path, source: Path) -> dict:
    output = root / BUILD_ROOT / source.relative_to(root).with_suffix(".o")
    arguments, environment = configured_command(
        root, source, output, allow_grouped=True
    )
    if _local_driver(root, arguments, environment):
        raw = json.dumps(inspect_compiler(root, arguments[1:]))
        if len(raw.encode()) > 1 << 20:
            raise ValueError(f"compiler inspection exceeds output limit: {source}")
    else:
        result = run_bounded(
            root,
            [arguments[0], "--bof3-inspect", *arguments[1:]],
            env=environment,
            output_limit=1 << 20,
        )
        if result["failure"] or result["exit_code"] != 0:
            raise ValueError(f"configured compiler inspection failed for {source}")
        raw = result["stdout"]
    value = json.loads(raw, object_pairs_hook=unique_object)
    if (
        not isinstance(value, dict)
        or set(value) != {"schema", "interpreter", "recipe", "program_inputs"}
        or value["schema"] != "bof3.compiler-inspection/v1"
        or value["interpreter"] != sys.executable
        or value["interpreter"] != str(root / ".venv/bin/python")
        or value["recipe"]["mode"] != "c"
        or value["recipe"]["source"] != str(source)
        or value["recipe"]["output"] != str(output)
    ):
        raise ValueError("unsupported status compiler inspection")
    return value


def _comparison_inputs(root: Path) -> dict:
    environment = tuple(dict(os.environ).items())
    tools = repo_layout(root).psyqo_toolchain_root / "bin"
    stages = [
        Stage(
            "bootstrap-shell",
            ("/bin/sh", str(root / "bin/cc")),
            environment,
            root,
            files=(1,),
        ),
        Stage(
            "bootstrap-dirname", ("dirname", str(root / "bin/cc")), environment, root
        ),
        *(
            Stage(name, (str(tools / f"mipsel-none-elf-{name}"),), environment, root)
            for name in ("ld", "nm", "objcopy", "objdump")
        ),
    ]
    return describe_inputs(Invocation("status-tools", None, None, tuple(stages)))


def _supported(description: dict) -> None:
    for request in description["requests"]:
        files = [lookup for lookup in request["lookups"] if lookup["status"] == "file"]
        if request["role"] in {"executable", "script", "supervisor"} and not files:
            raise ValueError("status program is missing")
        if (
            request["role"] == "runtime-source"
            and request["spelling"].endswith("/specs")
            and files
        ):
            raise ValueError("external compiler specs disable status reuse")
    if any(edge["status"] != "candidate-only" for edge in description["runtime_edges"]):
        raise ValueError("unsupported status compiler runtime policy")


class StatusPrograms:
    """Keep deduplicated program observations alive through a complete status pass."""

    def __init__(self, root: Path, inspections: object | None = None):
        self.root = root
        self.inspections = inspections
        self.environment = dict(os.environ)
        self._environment_digest = digest(self.environment)
        self._prepared: dict[Path, str] = {}
        self.snapshots: dict[str, tuple[dict, ProgramSnapshot, dict]] = {}
        self.watch = PathWatch({root / name for name in _INPUTS})
        try:
            self.helpers = _helper_inputs(root)
            self.common = self._capture(_comparison_inputs(root))
            self._tool_key = digest({"helpers": self.helpers, "common": self.common})
            self.validate()
        except BaseException:
            self.close()
            raise

    def _capture(self, inputs: dict) -> dict:
        key = digest(inputs)
        if key not in self.snapshots:
            snapshot = ProgramSnapshot.from_inputs(self.root, inputs, watch=self.watch)
            try:
                description = snapshot.describe()
                _supported(description)
            except BaseException:
                snapshot.close()
                raise
            self.snapshots[key] = (inputs, snapshot, description)
        return self.snapshots[key][2]

    def _inspection_key(self, source: Path) -> str:
        output = (
            self.root / BUILD_ROOT / source.relative_to(self.root).with_suffix(".o")
        )
        arguments, environment = configured_command(
            self.root, source, output, allow_grouped=True
        )
        return digest(
            {
                "source": source.relative_to(self.root).as_posix(),
                "source_sha256": file_sha256(source),
                "arguments": arguments,
                "tools": self._tool_key,
                "environment": self._environment_digest
                if environment == self.environment
                else digest(environment),
            }
        )

    def prefetch(self, sources: list[Path]) -> None:
        self.watch.validate()
        keys = {source: self._inspection_key(source) for source in sources}
        self.inspections.prefetch_inspections(keys.values())
        self._prepared = keys

    def _inspection(self, source: Path) -> dict:
        key = self._prepared.pop(source, None) or self._inspection_key(source)
        cached = (
            self.inspections.get_inspection(key)
            if self.inspections is not None
            else None
        )
        if cached is not None:
            self.watch.validate()
            return cached
        if getattr(self.inspections, "cached_inspections_only", False):
            raise ValueError("missing cached compiler inspection")
        value = _inspection(self.root, source)
        if self.inspections is not None:
            self.inspections.put_inspection(key, value)
        return value

    def observe_sources(self, sources: dict[Path, bool], jobs: int) -> None:
        """Overlap fresh driver queries, retaining program watches in source order."""
        self.watch.validate()
        if jobs < 1:
            raise ValueError("jobs must be positive")
        ordinary = [path for path, grouped in sources.items() if not grouped]
        with ThreadPoolExecutor(max_workers=compile_jobs(len(ordinary), jobs)) as pool:
            inspections = pool.map(partial(_inspection, self.root), ordinary)
            for source, grouped in sources.items():
                if grouped:
                    self.observe_grouped(source)
                else:
                    self._capture(next(inspections)["program_inputs"])
                self.watch.validate()

    def compile_isolated(
        self, source: Path, generation
    ) -> tuple[str, ProducedObject] | None:
        """Compile in a single-threaded private worker with the verified bootstrap."""
        from contextlib import redirect_stderr, redirect_stdout
        from threading import active_count
        from harness.build.driver import execute_compiler

        output = (
            self.root / BUILD_ROOT / source.relative_to(self.root).with_suffix(".o")
        )
        arguments, environment = configured_command(self.root, source, output)
        if active_count() != 1 or not _local_driver(self.root, arguments, environment):
            return None
        if output.exists() or output.is_symlink():
            raise ValueError(f"expected a fresh native output: {output}")
        output.parent.mkdir(parents=True, exist_ok=True)
        self.watch.validate()
        inputs = configured_inputs(self.root, source, output)
        stdout = _CompilerLog()
        stderr = _CompilerLog(stdout)
        with redirect_stdout(stdout), redirect_stderr(stderr):
            status, _ = execute_compiler(
                self.root, arguments[1:], generation=generation
            )
        self.watch.validate()
        if status or not output.is_file() or not output.stat().st_size:
            detail = stderr.getvalue().strip() or stdout.getvalue().strip()
            raise ValueError(f"compiler failed for {source}: {detail[-2000:]}")
        log = "\n".join(filter(None, (stdout.getvalue(), stderr.getvalue())))
        return log, ProducedObject.capture(self.root, source, output, inputs)

    def observe_grouped(self, source: Path) -> dict:
        """Hold the configured grouped producer's programs without caching a member."""
        from harness.build.dispatch import (
            prepare_configured_dispatch,
        )

        output = (
            self.root / BUILD_ROOT / source.relative_to(self.root).with_suffix(".o")
        )
        dispatch = prepare_configured_dispatch(self.root, source, output)
        try:
            if not dispatch.state["grouped"]:
                raise ValueError(f"expected a grouped source: {source}")
            description = self._capture(describe_inputs(dispatch.invocation))
            if not dispatch.programs.matches(description):
                raise ValueError(f"grouped compiler inputs changed: {source}")
            dispatch.validate()
            return {
                "recipe": dispatch.invocation.describe(),
                "program_inputs": describe_inputs(dispatch.invocation),
                "interpreter": sys.executable,
            }
        finally:
            dispatch.close()

    def fingerprint(self, source: Path, *, for_handoff: bool = False) -> str:
        self.watch.validate()
        from harness.domain.tags import count_function_metadata

        if (
            for_handoff
            and count_function_metadata(source.read_text(encoding="utf-8")) > 1
        ):
            inspection = self.observe_grouped(source)
        else:
            inspection = self._inspection(source)
        programs = self._capture(inspection["program_inputs"])
        self.watch.validate()
        environment = dict(os.environ)
        if for_handoff:
            output = (
                self.root / BUILD_ROOT / source.relative_to(self.root).with_suffix(".o")
            )
            _, configured = configured_command(
                self.root, source, output, allow_grouped=True
            )
            environment = {
                **compiler_environment(configured),
                **{
                    key: value
                    for key, value in configured.items()
                    if key.startswith(("LD_", "LC_", "PYTHON"))
                    or key in {"LANG", "SOURCE_DATE_EPOCH", "LIBRARY_PATH", "TZ"}
                },
            }
            recipe = inspection["recipe"]
            stages = [
                {
                    key: value
                    for key, value in stage.items()
                    if key != "environment_fingerprint"
                }
                for stage in recipe["stages"]
            ]
            inspection = {**inspection, "recipe": {**recipe, "stages": stages}}
        return digest(
            {
                "helpers": self.helpers,
                "inspection": inspection,
                "programs": programs,
                "comparison": self.common,
                "environment": digest(environment),
            }
        )

    def validate(self) -> None:
        self.watch.validate()
        if dict(os.environ) != self.environment:
            raise ValueError("status process environment changed")
        if _helper_inputs(self.root) != self.helpers:
            raise ValueError("status implementation inputs changed")
        for inputs, snapshot, _ in self.snapshots.values():
            snapshot.validate_inputs(inputs)
        self.watch.validate()

    def close(self) -> None:
        for _, snapshot, _ in self.snapshots.values():
            snapshot.close()
        self.watch.close()
