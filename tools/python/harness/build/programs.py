"""Bind declared stage programs and scripts to watched physical lookup generations."""

from __future__ import annotations

import copy
import json
import os
from contextlib import ExitStack
from functools import lru_cache
from pathlib import Path

from harness.build.invocation import Invocation
from harness.build.observations import MAX_CANDIDATES, validate_description
from harness.build.runtime import derive_candidates, describe_seeds
from harness.common.digests import json_sha256
from harness.common.lookups import LookupBatch
from harness.common.observation import PathWatch
from harness.common.paths import is_path_within
from harness.common.process import resolve_supervisor
from harness.common.quarantine import QUARANTINE_DIRECTORY

_SCHEMA = "bof3.program-inputs/v3"


def describe_requests(invocation: Invocation) -> list[dict]:
    """Derive lookup roles from the same operands and environments used by execution."""
    requests = []
    count = 0
    for stage in invocation.stages:
        environment = dict(stage.environment)
        if stage.supervisor != resolve_supervisor():
            raise ValueError("compiler supervisor command changed")
        if not stage.arguments or not isinstance(stage.arguments[0], str):
            raise ValueError("compiler program must be a literal operand")
        if (
            not isinstance(stage.files, tuple)
            or len(set(stage.files)) != len(stage.files)
            or any(
                type(index) is not int or not 0 < index < len(stage.arguments)
                for index in stage.files
            )
        ):
            raise ValueError("compiler script roles differ from their operands")
        roles = [
            ("executable", 0, stage.arguments[0], None),
            ("supervisor", None, stage.supervisor[0], list(stage.supervisor)),
            *(("script", index, stage.arguments[index], None) for index in stage.files),
        ]
        for role, operand, spelling, command in roles:
            if not isinstance(spelling, str) or not spelling or "\0" in spelling:
                raise ValueError("compiler program/script operand is invalid")
            candidates = (
                [spelling]
                if role == "script" or "/" in spelling
                else [
                    os.path.join(entry, spelling)
                    for entry in os.get_exec_path(environment)
                ]
            )
            count += len(candidates)
            if count > MAX_CANDIDATES:
                raise ValueError("compiler executable candidate budget exceeded")
            requests.append(
                {
                    "stage": stage.name,
                    "role": role,
                    "operand": operand,
                    "spelling": spelling,
                    "command": command,
                    "cwd": str(stage.cwd),
                    "candidates": candidates,
                }
            )
    return requests


def describe_inputs(invocation: Invocation) -> dict:
    """Bind direct requests and runtime-policy causes in one configured cache key."""
    return {
        "requests": describe_requests(invocation),
        "runtime_seeds": describe_seeds(invocation),
    }


def _capture(root: Path, inputs: dict) -> dict:
    requests, seeds = inputs["requests"], inputs["runtime_seeds"]
    with LookupBatch() as batch:
        repository = batch.observe(str(root), cwd=root)
        if repository["status"] != "directory" or repository["terminal"] != str(root):
            raise ValueError("program observation root is not a canonical directory")
        observations = []
        for request in requests:
            lookups = [
                batch.observe(name, cwd=Path(request["cwd"]))
                for name in request["candidates"]
            ]
            if request["role"] == "script" and lookups[0]["status"] != "file":
                raise ValueError("compiler script is missing or not a regular file")
            observations.append({**request, "lookups": lookups})
        derived, edges = derive_candidates(root, seeds, observations, batch.describe())
        if (
            sum(len(request["candidates"]) for request in [*requests, *derived])
            > MAX_CANDIDATES
        ):
            raise ValueError("combined program candidate budget exceeded")
        for request in derived:
            observations.append(
                {
                    **request,
                    "lookups": [
                        batch.observe(name, cwd=Path(request["cwd"]))
                        for name in request["candidates"]
                    ],
                }
            )
        nodes = batch.describe()
    result = {
        "schema": _SCHEMA,
        "roots": {
            "repository": {"path": str(root), "identity": nodes[str(root)]["identity"]},
            "external": {
                "path": "/",
                "identity": nodes["/"]["identity"],
                "policy": "declared-lookups-only",
                "write_authorized": False,
            },
        },
        "requests": observations,
        "runtime_seeds": seeds,
        "runtime_edges": edges,
        "nodes": {
            name: {
                "root": "repository"
                if is_path_within(Path(name), root)
                else "external",
                **node,
            }
            for name, node in nodes.items()
        },
        "complete": False,
    }
    validate_description(result)
    return result


_worker_graphs: dict[tuple[Path, str], tuple[dict, str]] | None = None


def initialize_inspection_worker() -> None:
    """Reuse lookup plans only in a dedicated, single-generation pool process."""
    global _worker_graphs
    _worker_graphs = {}


def _inspection_graph(root, inputs):
    if _worker_graphs is None:
        return _capture(root, inputs), None
    key = root, json_sha256(inputs)
    if key not in _worker_graphs:
        if len(_worker_graphs) >= 8:
            _worker_graphs.clear()
        graph = _capture(root, inputs)
        # Each dispatch needs a private copy of the validated JSON record.
        _worker_graphs[key] = graph, json.dumps(graph, allow_nan=False)
    # ProgramSnapshot reopens and verifies every node under fresh watches.
    # Drift invalidates the inspection instead of replacing its baseline.
    return _worker_graphs[key]


@lru_cache(maxsize=8)
def _program_paths(entries: tuple[tuple[str, str], ...]):
    """Share immutable path components only. Every dispatch opens fresh watches."""
    paths = tuple((Path(name), kind) for name, kind in entries)
    programs = tuple((path, path.parent, kind) for path, kind in paths)
    lookups = tuple((path, parent) for path, parent, _ in programs[1:])
    return tuple(path for path, _ in lookups), programs, lookups


class ProgramSnapshot:
    """Retain one pass generation under live path watches until explicitly closed."""

    def __init__(
        self,
        root: Path,
        invocation: Invocation,
        *,
        expected: dict | None = None,
        pin_lookups: bool = False,
    ) -> None:
        self._initialize(root, describe_inputs(invocation), expected, pin_lookups)

    @classmethod
    def from_inputs(
        cls, root: Path, inputs: dict, *, watch: PathWatch | None = None
    ) -> ProgramSnapshot:
        """Observe a recipe inspected inside the compiler's actual bootstrap."""
        if not isinstance(inputs, dict) or set(inputs) != {"requests", "runtime_seeds"}:
            raise ValueError("compiler program input fields differ")
        snapshot = cls.__new__(cls)
        snapshot._initialize(root, copy.deepcopy(inputs), None, watch=watch)
        return snapshot

    def _initialize(
        self,
        root: Path,
        inputs: dict,
        expected: dict | None,
        pin_lookups: bool = False,
        *,
        watch: PathWatch | None = None,
    ) -> None:
        self.root = root
        self._inputs = inputs
        self._watch: PathWatch | None = None
        self._owns_watch = watch is None
        self._batch: LookupBatch | None = None
        self._stack = ExitStack()
        self._failed = False
        self._closed = False
        try:
            self._encoded = None
            if expected is None and pin_lookups:
                self._description, self._encoded = _inspection_graph(root, self._inputs)
            elif expected is None:
                self._description = _capture(root, self._inputs)
            else:
                self._description = copy.deepcopy(expected)
                validate_description(self._description)
                if self._description["schema"] != _SCHEMA or self._description["roots"][
                    "repository"
                ]["path"] != str(root):
                    raise ValueError("program verification baseline differs")
            if (
                self._description["runtime_seeds"] != inputs["runtime_seeds"]
                or [
                    {key: value for key, value in row.items() if key != "lookups"}
                    for row in self._description["requests"]
                    if not row["role"].startswith("runtime-")
                ]
                != inputs["requests"]
            ):
                raise ValueError("compiler program inputs changed")
            self._nodes = {
                name: {key: value for key, value in node.items() if key != "root"}
                for name, node in self._description["nodes"].items()
            }
            # The validated lookup graph is deterministic for these requests,
            # runtime seeds and nodes. Re-observe the entire graph without
            # resolving the same candidate trails and runtime edges again.
            self._paths, self._program_paths, self._lookups = _program_paths(
                tuple((name, self._nodes[name]["kind"]) for name in sorted(self._nodes))
            )
            self._checked_paths = None
            self._quarantine = self.root / QUARANTINE_DIRECTORY
            self._working_directories = {
                Path(request["cwd"]) for request in self._description["requests"]
            }
            if watch is None:
                self._watch = PathWatch(set(self._paths))
            else:
                watch.add_paths(set(self._paths))
                self._watch = watch
            # A short compiler dispatch can retain its parent directories.
            # Long-lived snapshots release their descriptors between checks.
            if pin_lookups:
                self._batch = self._stack.enter_context(LookupBatch())
                self._batch.verify_nodes(self._nodes, self._lookups)
            self.validate_inputs(inputs)
        except BaseException:
            self.close()
            raise

    def _require_active(self) -> None:
        try:
            if self._closed or self._failed:
                raise ValueError("program snapshot is closed or failed")
        except BaseException:
            self._failed = True
            raise

    def describe(self) -> dict:
        self._require_active()
        if self._encoded is not None:
            return json.loads(self._encoded)
        return copy.deepcopy(self._description)

    def matches(self, description: dict) -> bool:
        self._require_active()
        return self._description == description

    def validate(self, invocation: Invocation) -> None:
        self.validate_inputs(describe_inputs(invocation))

    def validate_inputs(self, inputs: dict) -> None:
        """Recheck declared program lookups while retaining their original watches."""
        try:
            if self._closed or self._failed or self._watch is None:
                raise ValueError("program snapshot is closed or failed")
            self._watch.validate()
            if inputs != self._inputs or any(
                cwd.resolve() != cwd for cwd in self._working_directories
            ):
                raise ValueError("compiler program inputs changed")
            if self._batch is None:
                with LookupBatch() as batch:
                    batch.verify_nodes(self._nodes, self._lookups)
            else:
                self._batch.revalidate()
            self._watch.validate()
        except BaseException:
            self._failed = True
            raise

    def protect_outputs(
        self, outputs: list[Path], *, inputs: tuple[Path, ...] = ()
    ) -> None:
        try:
            self._require_active()
            input_paths = frozenset(
                candidate for path in inputs for candidate in {path, path.resolve()}
            )
            if not outputs:
                return
            artifacts = frozenset(
                artifact
                for output in outputs
                for artifact in {output, output.resolve()}
            )
            # Only the lexical comparisons are stable. Resolve every path on each call.
            if self._checked_paths is not None:
                checked_inputs, checked_artifacts = self._checked_paths
                if input_paths <= checked_inputs and artifacts <= checked_artifacts:
                    return
            paths = self._program_paths + tuple(
                (path, path.parent, "input") for path in input_paths
            )
            if any(is_path_within(path, self._quarantine) for path, _, _ in paths):
                raise ValueError("compiler artifact collides with a program dependency")
            for artifact in artifacts:
                parent = artifact.parent
                prefix = f".{artifact.name}.transaction-"
                quarantine = parent / QUARANTINE_DIRECTORY
                for path, input_parent, kind in paths:
                    if (
                        is_path_within(path, artifact)
                        or (input_parent == parent and path.name.startswith(prefix))
                        or is_path_within(path, quarantine)
                        or (kind != "directory" and is_path_within(artifact, path))
                    ):
                        raise ValueError(
                            "compiler artifact collides with a program dependency"
                        )
            # The staging directory check has no inputs and must not displace
            # the wider output set checked at dispatch creation.
            if input_paths or self._checked_paths is None:
                self._checked_paths = input_paths, artifacts
        except BaseException:
            self._failed = True
            raise

    def protect_temporary(
        self, directory: Path, prefix: str, *, inputs: tuple[Path, ...] = ()
    ) -> None:
        """Reject dependencies in the prospective allocation family before creation."""
        try:
            self.protect_outputs([directory / prefix])
            paths = {Path("/"), *self._paths}
            paths.update(path.absolute() for path in inputs)
            paths.update(path.resolve() for path in inputs)
            parents = {directory.absolute(), directory.resolve()}
            for path in paths:
                for parent in parents:
                    if is_path_within(path, parent) and path != parent:
                        if path.relative_to(parent).parts[0].startswith(prefix):
                            raise ValueError(
                                "compiler staging family collides with a dependency"
                            )
        except BaseException:
            self._failed = True
            raise

    def close(self) -> None:
        self._closed = True
        try:
            self._stack.close()
        finally:
            if self._owns_watch and self._watch is not None:
                self._watch.close()


def capture_description(
    root: Path, invocation: Invocation, *, expected: dict | None = None
) -> dict:
    """Freshly capture a generation, optionally checking a known baseline under watches."""
    snapshot = ProgramSnapshot(root, invocation, expected=expected)
    try:
        return snapshot.describe()
    finally:
        snapshot.close()
