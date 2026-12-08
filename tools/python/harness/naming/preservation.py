"""Verify captured naming PRE/POST code; retain isolated outputs on success or failure."""

from __future__ import annotations

from contextlib import closing
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import stat
import sys
import tempfile

from harness.build.compiler import CONFIGURATION_PATH, sanitize_identifier
from harness.common.lease import acquire_writer
from harness.common.observation import PathWatch
from harness.common.process import run_bounded
from harness.domain.ids import normalize_target_id, parse_function_id
from harness.naming.evidence import planned_paths, preview_identity

_LIMIT = 64 * 1024 * 1024
_CHECKER_INPUTS = (
    "tools/python/harness/naming/preservation.py",
    "tools/python/harness/naming/evidence.py",
    "tools/python/harness/naming/cli.py",
)


def _digest(content: bytes) -> str:
    return hashlib.sha256(content).hexdigest()


def _path(root: Path, name: str, *, evidence: bool = False) -> Path:
    path = Path(name)
    if path.is_absolute():
        path = path.relative_to(root)
    if path.as_posix() != name and not Path(name).is_absolute():
        raise ValueError("preservation paths must be canonical")
    if not path.parts or any(part in ("..", ".") for part in path.parts):
        raise ValueError("preservation path leaves repository")
    result = root / path
    if result.resolve() != result or (evidence and path.parts[0] != "out"):
        raise ValueError(
            "preservation path is outside its allowed root or is a symlink"
        )
    return result


def _read(path: Path) -> bytes:
    info = path.lstat()
    if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
        raise ValueError(f"preservation input is not a single regular file: {path}")
    if info.st_size > _LIMIT:
        raise ValueError("preservation input exceeds byte bound")
    return path.read_bytes()


def _json(path: Path) -> dict:
    def unique(pairs):
        result = {}
        for key, value in pairs:
            if key in result:
                raise ValueError(f"duplicate preservation JSON key: {key}")
            result[key] = value
        return result

    value = json.loads(_read(path), object_pairs_hook=unique)
    if not isinstance(value, dict):
        raise ValueError("preservation input must be an object")
    return value


def _rewrite(content: bytes, preview: dict, path: str) -> bytes:
    text = content.decode("utf-8")
    for move in preview.get("renames", ()):
        text = text.replace(move["from"], move["to"])
    scope = preview["scope"]
    pattern = re.compile(
        r"(?<![A-Za-z0-9_])" + re.escape(scope["old"]) + r"(?![A-Za-z0-9_])"
    )
    text = pattern.sub(scope["new"], text)
    if path == CONFIGURATION_PATH:
        for move in preview.get("renames", ()):
            if move["from"] == preview.get("source"):
                before = sanitize_identifier(
                    Path(move["from"]).relative_to("src").as_posix()
                )
                after = sanitize_identifier(
                    Path(move["to"]).relative_to("src").as_posix()
                )
                text = text.replace(before, after)
    return text.encode("utf-8")


def _transactions(root: Path, plan: dict, target: str):
    initial = {}
    state = {}
    inputs = set()
    names = []
    for entry in plan["transactions"]:
        preview_path = _path(root, entry["preview"], evidence=True)
        apply_path = _path(root, entry["apply"], evidence=True)
        preview, applied = _json(preview_path), _json(apply_path)
        inputs.update((preview_path, apply_path))
        if (
            preview.get("operation") != "naming"
            or preview.get("action") != "rename"
            or preview.get("passed") is not True
            or preview.get("applied") is not False
            or applied.get("passed") is not True
            or applied.get("applied") is not True
            or preview.get("scope", {}).get("target") != target
            or preview_identity(preview) != preview_identity(applied)
            or applied.get("preview", {}).get("sha256") != _digest(_read(preview_path))
            or _path(root, applied["preview"]["path"]) != preview_path
        ):
            raise ValueError(
                "preservation transaction is refused, unbound or belongs to another target"
            )
        scope = preview["scope"]
        if not all(
            isinstance(scope.get(key), str)
            and re.fullmatch(r"[A-Za-z_]\w*", scope[key])
            for key in ("old", "new")
        ):
            raise ValueError("preservation transaction requires identifier spellings")
        if any(
            preview.get(key)
            for key in (
                "foreign",
                "refused_foreign",
                "refusals",
                "inserts",
                "owned_aliases",
                "alias_consumers",
            )
        ):
            raise ValueError(
                "preservation requires target-local spelling-only transactions"
            )
        capture = preview["pre_capture"]["files"]
        if len(capture) != len({row["path"] for row in capture}) or {
            row["path"] for row in capture
        } != planned_paths(preview):
            raise ValueError("preservation PRE does not cover the complete transaction")
        for row in capture:
            name = row["path"]
            _path(root, name)
            if not (
                name.startswith(("src/bof3/", "include/", f"config/targets/{target}/"))
                or name == "config/compiler/object-flags.cmake"
            ):
                raise ValueError(
                    "preservation transaction path is outside source/config scope"
                )
            content = None
            if row["exists"]:
                copied = _path(root, row["copy"], evidence=True)
                content = _read(copied)
                inputs.add(copied)
                if len(content) != row["bytes"] or _digest(content) != row["sha256"]:
                    raise ValueError("preservation PRE copy is damaged")
            if name in state and state[name] != content:
                raise ValueError(
                    "preservation transaction order or PRE content changed"
                )
            initial.setdefault(name, content)
            state[name] = content
        for row in preview["edits"]:
            name = row["file"]
            if state[name] is None:
                raise ValueError("preservation edit has no PRE content")
            state[name] = _rewrite(state[name], preview, name)
        for move in preview.get("renames", ()):
            if state[move["to"]] is not None:
                raise ValueError("preservation rename destination was not absent")
            state[move["to"]] = state[move["from"]]
            state[move["from"]] = None
        closure = applied.get("owned_spelling_check", {})
        expected = {row["file"] for row in preview["edits"]}
        for move in preview.get("renames", ()):
            expected.discard(move["from"])
            expected.add(move["to"])
        if (
            closure.get("checked") is not True
            or closure.get("unreadable")
            or closure.get("old_spelling_remaining")
            or {row["file"] for row in closure.get("files", ())} != expected
            or any(
                row.get("checked") is not True or row.get("old_spelling_remaining")
                for row in closure["files"]
            )
        ):
            raise ValueError(
                "preservation transaction has incomplete spelling coverage"
            )
        names.append((preview["scope"]["old"], preview["scope"]["new"]))
    for name, content in state.items():
        path = _path(root, name)
        inputs.add(path)
        actual = _read(path) if path.exists() else None
        if actual != content:
            raise ValueError(
                f"preservation POST differs from captured transaction: {name}"
            )
    return initial, inputs, names


def _profile(root, source):
    from harness.build.compiler import (
        build_compiler_arguments,
        load_compiler_configuration,
        resolve_compiler_settings,
        select_configured_compiler,
    )

    flags, compilers = load_compiler_configuration(root)
    settings = resolve_compiler_settings(
        source, (root / source).read_text(), flags, compilers
    )
    compiler = select_configured_compiler(root, settings.compiler_id).resolve(
        strict=True
    )
    return {
        "compiler": settings.compiler_id,
        "arguments": build_compiler_arguments(root, settings.flags)[1:],
        "compiler_path": str(compiler),
        "compiler_sha256": _digest(_read(compiler)),
    }


def _program_facts(descriptions: list[dict], root: Path) -> list[dict]:
    """Compare programs while retaining separate private-workspace identities."""
    values = json.loads(json.dumps(descriptions))
    for value in values:
        for container, key in (
            (value["roots"], "repository"),
            (value["nodes"], str(root)),
        ):
            # The sandbox root is deliberately a fresh directory in each phase.
            # Every program/input node below it retains its full identity/content.
            container[key].pop("identity")
    return values


def _worker(request_path: Path) -> None:
    from harness.build.dependencies import IncludeSnapshot
    from harness.domain.manifests import load_target_manifests
    from harness.domain.registry import resolve_function
    from harness.match.asm_diff import match_target_source
    from harness.match.members import capture_members
    from harness.match.status_programs import StatusPrograms

    request = _json(request_path)
    environment = dict(os.environ)
    environment.pop("_", None)
    root = Path(request["root"])
    manifests = load_target_manifests(root)
    manifest = manifests[request["target"]]
    results = []
    captured_inputs = {}
    inspection_unavailable = []
    with acquire_writer(root), closing(StatusPrograms(root)) as programs:
        for selector in request["selectors"]:
            function = parse_function_id(selector)
            resolved = resolve_function(root, function, manifests=manifests)
            if resolved.source is None:
                raise ValueError(
                    f"preservation member has no authored source: {selector}"
                )
            member_inputs = capture_members(
                root, resolved.source.relative_to(root).as_posix()
            )
            captured_inputs.update(member_inputs["inputs"])
            if any(
                member["selector"] not in request["selectors"]
                for member in member_inputs["functions"]
            ):
                raise ValueError(
                    "preservation check omits a compiled translation-unit member"
                )
            if len(member_inputs["functions"]) == 1:
                programs.fingerprint(resolved.source)
            else:
                # --bof3-inspect supports ordinary sources only. Grouped production
                # still binds its configured dispatch, dependencies and fresh image.
                inspection_unavailable.append(
                    {
                        "selector": str(function),
                        "source": str(resolved.source),
                        "reason": "ordinary compiler inspection does not accept grouped sources",
                    }
                )
            with closing(IncludeSnapshot(root, resolved.source)) as includes:
                captured_inputs.update(
                    {
                        path.relative_to(root).as_posix(): {"sha256": _digest(content)}
                        for path, content in includes.content.items()
                    }
                )
                payload = match_target_source(
                    root,
                    manifest,
                    function.address,
                    resolved.source,
                    image_evidence=True,
                )
                includes.validate()
            if "function_image" not in payload:
                raise ValueError("native comparison omitted complete function image")
            results.append(
                {
                    "selector": str(function),
                    "profile": _profile(
                        root, resolved.source.relative_to(root).as_posix()
                    ),
                    "payload": payload,
                }
            )
        programs.validate()
        tool_inputs = {
            name: {"sha256": value["sha256"]}
            for name, value in programs.helpers.items()
        }
        tool_programs = [
            programs.common,
            *sorted(
                (description for _, _, description in programs.snapshots.values()),
                key=lambda value: json.dumps(value, sort_keys=True),
            ),
        ]
    Path(request["result"]).write_text(
        json.dumps(
            {
                "records": results,
                "inputs": captured_inputs,
                "tools": tool_inputs,
                "programs": tool_programs,
                "inspection_unavailable": inspection_unavailable,
                "environment_sha256": _digest(
                    json.dumps(environment, sort_keys=True).encode()
                ),
            },
            indent=2,
        )
        + "\n"
    )


def _namespace(root, directory, overrides, selectors, target, label, launcher):
    executable = launcher["path"]
    if _digest(_read(Path(executable))) != launcher["sha256"]:
        raise ValueError("preservation sandbox launcher changed")
    view = directory / label
    view.mkdir()
    workspace = view / "workspace"
    workspace.mkdir()
    (workspace / "build").mkdir()
    (workspace / "out").mkdir()
    retained = view / "retained"
    retained.mkdir()
    command = [
        executable,
        "--unshare-all",
        "--die-with-parent",
        "--new-session",
        "--cap-drop",
        "ALL",
        "--ro-bind",
        "/",
        "/",
        "--proc",
        "/proc",
        "--dev",
        "/dev",
        "--tmpfs",
        "/tmp",
        "--tmpfs",
        "/run",
        "--chdir",
        str(root),
        "--setenv",
        "PYTHONDONTWRITEBYTECODE",
        "1",
        "--bind",
        str(workspace),
        str(root),
    ]
    # Keep build outputs and receipt quarantine on one mount so atomic retention
    # can rename between them. Other repository roots remain read-only bindings.
    for child in sorted(root.iterdir()):
        if child.name not in ("build", "out"):
            command.extend(("--ro-bind", str(child), str(child)))
    for name in ("binaries", "catalog", "index"):
        child = root / "out" / name
        if child.is_symlink():
            raise ValueError("preservation output view contains a symlink")
        if child.exists():
            command.extend(("--ro-bind", str(child), str(child)))
    # Only directories containing explicitly captured files need a private view.
    # Bind their unchanged direct children read-only; do not copy a workspace tree.
    parents = sorted({(root / name).parent for name in overrides})
    if any(a != b and a.is_relative_to(b) for a in parents for b in parents):
        raise ValueError("nested preservation views are unsupported")
    seed_index = 0
    for parent in parents:
        command.extend(("--tmpfs", str(parent)))
        children = {path.name: path for path in parent.iterdir()}
        for name in overrides:
            path = root / name
            if path.parent == parent:
                children.setdefault(path.name, path)
        if len(children) > 16384:
            raise ValueError("preservation directory view exceeds its entry bound")
        for name, path in sorted(children.items()):
            relative = path.relative_to(root).as_posix()
            if relative in overrides:
                content = overrides[relative]
                if content is None:
                    continue
                seed = retained / f"{seed_index:04d}.bin"
                seed_index += 1
                seed.write_bytes(content)
                command.extend(("--ro-bind", str(seed), str(path)))
            else:
                if path.is_symlink():
                    raise ValueError("preservation directory view contains a symlink")
                command.extend(("--ro-bind", str(path), str(path)))
        command.extend(("--remount-ro", str(parent)))
    request = {
        "root": str(root),
        "target": target,
        "selectors": selectors,
        "result": str(root / "out/preservation-result.json"),
    }
    request_path = view / "request.json"
    request_path.write_text(json.dumps(request) + "\n")
    command.extend(("--ro-bind", str(request_path), "/tmp/preservation-request.json"))
    # Large source directories exceed exec argv limits. bwrap's existing FD input
    # keeps the bounded mount list out of argv without a shell or a new runner.
    with tempfile.TemporaryFile() as arguments:
        arguments.write(b"\0".join(os.fsencode(value) for value in command[1:]) + b"\0")
        arguments.flush()
        arguments.seek(0)
        outcome = run_bounded(
            root,
            [
                executable,
                "--args",
                str(arguments.fileno()),
                "--",
                sys.executable,
                "-m",
                __name__,
                "/tmp/preservation-request.json",
            ],
            pass_fds=(arguments.fileno(),),
            output_limit=_LIMIT,
        )
    (view / "stdout.log").write_text(outcome["stdout"])
    (view / "stderr.log").write_text(outcome["stderr"])
    if outcome["failure"] or outcome["exit_code"] != 0:
        raise ValueError(
            f"preservation {label} native capture failed; see {view / 'stderr.log'}"
        )
    if _digest(_read(Path(executable))) != launcher["sha256"]:
        raise ValueError("preservation sandbox launcher changed during capture")
    return json.loads((workspace / "out/preservation-result.json").read_text())


def check_preservation(
    root: Path, target: str, selectors: tuple[str, ...], plan_path: Path
) -> dict:
    """Compare every affected current function with its captured PRE code image."""
    from harness.naming.inspection import check_report

    root = root.resolve(strict=True)
    if not target:
        raise ValueError("preservation requires one explicit target")
    target = normalize_target_id(target).value
    plan_file = _path(root, str(plan_path), evidence=True)
    plan = _json(plan_file)
    if selectors == ():
        raise ValueError("preservation requires explicit affected selectors")
    if (
        plan.get("target") != target
        or not isinstance(plan.get("transactions"), list)
        or not 1 <= len(plan["transactions"]) <= 256
    ):
        raise ValueError("preservation plan requires target and ordered transactions")
    baseline_path = _path(root, plan["before_check"], evidence=True)
    baseline = _json(baseline_path)
    if (
        baseline.get("operation") != "naming"
        or baseline.get("action") != "check"
        or baseline.get("scope", {}).get("target") != target
        or baseline.get("truncated") is not False
    ):
        raise ValueError(
            "preservation baseline must be a complete naming check for this target"
        )
    initial, inputs, names = _transactions(root, plan, target)
    spellings = {name for pair in names for name in pair}
    for finding in baseline.get("findings", ()):
        if (
            finding.get("code") == "foreign_consumers"
            and finding.get("status") == "unavailable"
            and any(
                re.search(
                    r"(?<![A-Za-z0-9_])" + re.escape(name) + r"(?![A-Za-z0-9_])",
                    json.dumps(finding),
                )
                for name in spellings
            )
        ):
            raise ValueError(
                "preservation transaction has unresolved foreign consumers"
            )
    result = check_report(root, target, selectors)
    if not result["passed"] or result["incomplete"] or result["truncated"]:
        raise ValueError(
            "preservation requires a clean, complete affected naming check"
        )
    # Reject selector choices that would hide a transaction owner or changed caller.
    owners = {
        int(_json(_path(root, entry["preview"], evidence=True))["address"], 16)
        for entry in plan["transactions"]
    }
    current_addresses = {
        parse_function_id(row["selector"]).address for row in result["records"]
    }
    if not owners.issubset(current_addresses):
        raise ValueError("preservation check omits a transaction owner")
    before = {
        parse_function_id(row["selector"]).address: row
        for row in baseline["records"]
        if row.get("kind") == "function_metadata"
    }
    records = result["records"]
    selected = [
        row["selector"] for row in records if row.get("kind") == "function_metadata"
    ]
    if len(selected) != len(records) or not selected:
        raise ValueError("preservation coverage must consist of authored functions")
    for row in records:
        original = before.get(parse_function_id(row["selector"]).address)
        if original is None or any(
            original[key] != row[key] for key in ("measurement", "claim", "findings")
        ):
            raise ValueError(
                "preservation baseline omits a consumer or its saved result changed"
            )
    for name, content in initial.items():
        if content is not None and name.startswith("src/"):
            from harness.domain.functions import parse_function_records

            affected = {
                record.address
                for record in parse_function_records(
                    content.decode("utf-8"), validate_progress=False
                )
            }
            if not affected.issubset(current_addresses):
                raise ValueError(
                    "preservation check omits a changed source member or caller"
                )
    inputs.update(
        (plan_file, baseline_path, *(root / row["source"] for row in records))
    )
    executable = shutil.which("bwrap")
    if executable is None:
        raise ValueError("naming preservation requires the installed native sandbox")
    executable = Path(executable).resolve(strict=True)
    version = run_bounded(root, [str(executable), "--version"], output_limit=4096)
    if version["failure"] or version["exit_code"]:
        raise ValueError("preservation sandbox version query failed")
    launcher = {
        "path": str(executable),
        "sha256": _digest(_read(executable)),
        "version": version["stdout"].strip(),
    }
    inputs.add(executable)
    checker = {name: _digest(_read(root / name)) for name in _CHECKER_INPUTS}
    inputs.update(root / name for name in checker)
    plan_digest = _digest(_read(plan_file))
    with closing(PathWatch(inputs)) as watch, acquire_writer(root):
        directory = Path(
            tempfile.mkdtemp(prefix="naming-preservation-", dir=root / "out")
        )
        if (
            _json(plan_file) != plan
            or _json(baseline_path) != baseline
            or _transactions(root, plan, target)[0] != initial
        ):
            raise ValueError("preservation inputs changed before native capture")
        watch.validate()
        pre = _namespace(root, directory, initial, selected, target, "pre", launcher)
        watch.validate()
        post = _namespace(root, directory, {}, selected, target, "post", launcher)
        watch.validate()
    if (
        pre["inspection_unavailable"] != post["inspection_unavailable"]
        or pre["environment_sha256"] != post["environment_sha256"]
    ):
        raise ValueError(
            "preservation inspection coverage or process environment changed"
        )
    if (
        any(_digest(_read(root / name)) != value for name, value in checker.items())
        or _digest(_read(plan_file)) != plan_digest
    ):
        raise ValueError("preservation checker or plan changed during capture")
    if pre["tools"] != post["tools"] or _program_facts(
        pre["programs"], root
    ) != _program_facts(post["programs"], root):
        raise ValueError("preservation native implementation or tool inputs changed")
    for name, value in post["tools"].items():
        if _digest(_read(_path(root, name))) != value["sha256"]:
            raise ValueError("preservation compiler helper changed after capture")
    pre_records, post_records = pre["records"], post["records"]
    expected_inputs = dict(post["inputs"])
    for name, content in initial.items():
        if content is None:
            expected_inputs.pop(name, None)
        elif name in pre["inputs"]:
            expected_inputs[name] = {"sha256": _digest(content)}
    if pre["inputs"] != expected_inputs:
        raise ValueError("preservation dependency inputs differ outside captured edits")
    for name, value in post["inputs"].items():
        actual = _read(_path(root, name)) if value is not None else None
        if (None if actual is None else {"sha256": _digest(actual)}) != value:
            raise ValueError("preservation dependency changed after native capture")
    outcomes = []
    fields = (
        "original_size",
        "current_size",
        "size_delta",
        "byte_match",
        "exact_match",
        "instruction_count",
        "first_mismatch",
        "function_image",
    )
    for first, last, row in zip(pre_records, post_records, records, strict=True):
        a, b = first["payload"], last["payload"]
        if (
            first["selector"] != last["selector"]
            or parse_function_id(last["selector"]).address
            != parse_function_id(row["selector"]).address
            or first["profile"] != last["profile"]
            or any(a.get(key) != b.get(key) for key in fields)
        ):
            raise ValueError(
                "preservation native code, profile or mismatch evidence changed"
            )
        expected = a["function"]
        for old, new in names:
            if expected == old:
                expected = new
        if b["function"] != expected:
            raise ValueError("preservation emitted symbol does not follow transactions")
        status = row["claim"]["status"]
        if status not in ("exact", "partial") or bool(b["exact_match"]) != (
            status == "exact"
        ):
            raise ValueError("preservation progress claim contradicts native exactness")
        if (
            b["current_size"] != row["measurement"]["current_size"]
            or b["instruction_count"]["match_percent"]
            != row["measurement"]["match_percent"]
        ):
            raise ValueError(
                "preservation native measurement differs from current check"
            )
        outcomes.append(
            {
                "selector": last["selector"],
                "outcome": "exact" if status == "exact" else "preserved-partial",
                "profile": last["profile"],
                "function_image": b["function_image"],
                "measurement": {
                    key: b.get(key) for key in fields if key != "function_image"
                },
            }
        )
    result["preservation"] = {
        "passed": True,
        "plan": str(plan_file),
        "plan_sha256": plan_digest,
        "checker_inputs": checker,
        "environment_sha256": post["environment_sha256"],
        "evidence_directory": str(directory),
        "native_inputs": post["inputs"],
        "native_helpers": post["tools"],
        "native_programs": post["programs"],
        "sandbox": launcher,
        "inspection_unavailable": post["inspection_unavailable"],
        "records": outcomes,
        "exact": sum(row["outcome"] == "exact" for row in outcomes),
        "preserved_partial": sum(
            row["outcome"] == "preserved-partial" for row in outcomes
        ),
        "gate": "ordinary exact-only lift gate unchanged; preservation is not partial exactness",
    }
    return result


if __name__ == "__main__":
    _worker(Path(sys.argv[1]))
