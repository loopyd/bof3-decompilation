"""Combined per-selector native and target metadata lift gates."""

from __future__ import annotations

from harness.common.paths import TARGETS_ROOT, TARGET_SYMBOLS_NAME

import argparse
import contextlib
import io
import json
import re
import subprocess
import time
from pathlib import Path

from harness.common.cli import run_main
from harness.domain.selectors import resolve_function_selectors
from harness.common.process import ProcessCleanupError
from harness.domain.ids import normalize_target_id, parse_function_id
from harness.common.io import repo_layout
from harness.common.logging import emit_json, emit_text, emit_warning

USAGE = "usage: bin/harness lift gate TARGET@0xADDRESS [TARGET]\n       bin/harness lift gate --target TARGET SELECTOR [SELECTOR ...]"
EXAMPLE = "bin/harness lift gate exe/logo@0xADDRESS exe/logo"

_RACE_RE = re.compile(
    r"stale configured build inventory|manifest claim directory changed|"
    r"claimed sources file missing|Build inventory changed during configure|"
    r"Directory not empty|build\.ninja|GLOB mismatch|"
    r"watched input entry or ancestor changed|reconfigure the build tree|"
    r"no such file or directory|object build failed|"
    r"Configuring incomplete|translation-unit inventory failed|"
    r"loading \.build\.ninja|PosixPath\("
)
_MAP_ROW = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;\s*$")


def _map_is_sorted(path: Path) -> bool:
    """True when every ``name = 0xADDR;`` row is already in canonical sorted order."""

    if not path.is_file():
        return False
    addresses: list[int] = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        match = _MAP_ROW.match(line)
        if match is None:
            return False
        addresses.append(int(match.group(2), 16))
    return addresses == sorted(addresses)


def _run_module(module: str, argv: list[str], label: str) -> tuple[int, str]:
    """Run one owner stage in this interpreter, capturing its output text."""

    from importlib import import_module

    handler = getattr(import_module(module), "main")
    attempt = 1
    failures = set()
    while True:
        buffer = io.StringIO()
        rc = 0
        with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
            try:
                rc = int(handler(list(argv)))
            except SystemExit as exit_signal:  # run_main exits with the stage code
                rc = int(exit_signal.code or 0)
            except ProcessCleanupError:
                raise
            except (OSError, RuntimeError, ValueError) as error:
                buffer.write(str(error))
                rc = 1
        output = buffer.getvalue()
        if rc == 0:
            return 0, output
        race = _RACE_RE.search(output)
        if race and race.group(0) not in failures:
            failures.add(race.group(0))
            emit_warning(
                f"[lift-gate] shared-tree/sibling race in {label} "
                f"(attempt {attempt}); retrying"
            )
            attempt += 1
            time.sleep(3)
            continue
        return rc, output


def _evidence_line(payload: dict) -> str:
    """Render the asm-diff summary line from one measurement payload."""

    instructions = payload.get("instruction_count") or {}
    matching = instructions.get("matching")
    original = instructions.get("original")
    percent = instructions.get("match_percent")
    insns = (
        f"{matching}/{original}({percent:.2f}%)"
        if matching is not None and original
        else "-"
    )
    current = payload.get("current_size")
    delta = payload.get("size_delta")
    delta_text = f"{delta:+d}" if isinstance(delta, int) else "?"
    first = payload.get("first_mismatch") or "-"
    return (
        f"insn={insns} bytes={payload.get('original_size')}->{current}({delta_text}) "
        f"first={first}"
    )


def _measure_unit(unit) -> dict[int, tuple[int, str, str]]:
    """Measure one unit, preserving the selector order in the caller's report."""
    from harness.match.measurement import NativeMeasurement

    function, manifest, source = unit[0]
    functions = list(dict.fromkeys(row[0] for row in unit))

    attempt = 1
    failures = set()
    while True:
        try:
            results = NativeMeasurement(
                root=repo_layout().root,
                function=function,
                manifest=manifest,
                source=source,
            ).measure_unit(functions)
        except ProcessCleanupError:
            raise
        except (OSError, RuntimeError, ValueError) as error:
            text = str(error)
            race = _RACE_RE.search(text)
            if race and race.group(0) not in failures:
                failures.add(race.group(0))
                emit_warning(
                    f"[lift-gate] shared-tree/sibling race in asm-diff "
                    f"(attempt {attempt}); retrying"
                )
                attempt += 1
                time.sleep(3)
                continue
            return {item.address: (1, f"error: {text}\n", "N/A") for item in functions}
        break
    from harness.domain.functions import collect_lift_metadata

    reports = {}
    try:
        claims = collect_lift_metadata(source.read_text(encoding="utf-8"))
    except (OSError, ValueError) as error:
        return {item.address: (1, f"metadata: {error}\n", "N/A") for item in functions}
    for function in functions:
        payload = results[function.address]
        byte_status = "MATCH" if payload.get("byte_match") else "DIFFER"
        status = "MATCH" if payload.get("exact_match") else "DIFF"
        line = f"{status} {function.value} {_evidence_line(payload)}\n"
        note, metadata_rc = _metadata_findings(claims.get(function.address), payload)
        native_rc = 0 if payload.get("exact_match") else 1
        reports[function.address] = (native_rc or metadata_rc), line + note, byte_status
    return reports


_METADATA_MATCH_TOLERANCE = 0.05


def _metadata_findings(text: str | None, payload: dict) -> tuple[str, int]:
    """Check the selected member's attached progress against its live measurement."""
    from harness.domain.tags import parse_progress_tags

    if text is None:
        return "metadata: no attached @source for this selector\n", 1
    try:
        progress = parse_progress_tags(text)
    except ValueError as error:
        return f"metadata: {error}\n", 1
    if progress is None:
        return "metadata: no @status/@match/@residual declared\n", 0

    declared_status, declared_match, _residual = progress
    measured_exact = bool(payload["exact_match"])
    counts = payload["instruction_count"]
    measured_percent = float(counts["match_percent"])
    findings: list[str] = []
    if declared_status == "exact" and not measured_exact:
        findings.append(
            "@status exact contradicts the measurement "
            f"({counts['matching']}/{counts['original']} instructions, "
            f"{measured_percent:.2f}%)"
        )
    if declared_status == "partial" and measured_exact:
        findings.append("@status partial contradicts an exact measurement")
    if (
        declared_match is not None
        and abs(declared_match - measured_percent) > _METADATA_MATCH_TOLERANCE
    ):
        findings.append(
            f"@match {declared_match:.2f} contradicts the measured "
            f"{measured_percent:.2f}%"
        )
    if findings:
        return f"metadata: {'; '.join(findings)}\n", 1
    match_text = "-" if declared_match is None else f"{declared_match:.2f}"
    return f"metadata: @status {declared_status} @match {match_text} agrees\n", 0


def naming_check_selectors(path: Path, target: str | None) -> tuple[str, list[str]]:
    """Read complete affected function membership from a saved naming check."""
    report = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(report, dict):
        raise ValueError("gate requires a naming check object")
    scope = report.get("scope")
    if not isinstance(scope, dict) or not isinstance(scope.get("target"), str):
        raise ValueError("naming check requires scope.target")
    owner = normalize_target_id(scope["target"]).value
    if (
        report.get("operation") != "naming"
        or report.get("action") != "check"
        or report.get("incomplete") is not False
        or report.get("truncated") is not False
    ):
        raise ValueError("gate requires a complete, untruncated naming check")
    if target is not None and normalize_target_id(target).value != owner:
        raise ValueError("naming check target does not match --target")
    selectors = []
    addresses = set()
    records = report.get("records")
    selected_rows = scope.get("selectors")
    if not isinstance(records, list) or not isinstance(selected_rows, list):
        raise ValueError("naming check requires records and scope.selectors arrays")
    for row in records:
        if not isinstance(row, dict):
            raise ValueError("naming check function record must be an object")
        if row.get("kind") != "function_metadata":
            continue
        if not isinstance(row.get("selector"), str):
            raise ValueError("naming check function record requires selector")
        function = parse_function_id(row["selector"])
        if function.target.value != owner:
            raise ValueError("naming check contains a foreign function record")
        if function.address not in addresses:
            selectors.append(str(function))
            addresses.add(function.address)
    if not all(isinstance(value, str) for value in selected_rows):
        raise ValueError("naming check scope selectors must be strings")
    selected_functions = [parse_function_id(value) for value in selected_rows]
    if any(function.target.value != owner for function in selected_functions):
        raise ValueError("naming check scope contains a foreign selector")
    selected = {function.address for function in selected_functions}
    if not selectors or not selected.issubset(addresses):
        raise ValueError("naming check omits selected function records")
    return owner, selectors


def _generation(root, selections):
    from contextlib import closing
    from harness.common.io import file_sha256
    from harness.match.status_cache import target_fingerprint
    from harness.match.status_programs import StatusPrograms

    target = target_fingerprint(root, selections[0][1])
    with closing(StatusPrograms(root)) as programs:
        result = {}
        for _, _, source in selections:
            if source not in result:
                result[source] = {
                    "source": file_sha256(source),
                    "target_inputs": target,
                    "compiler": programs.fingerprint(source, for_handoff=True),
                }
        programs.validate()
        return result


def _run(args: argparse.Namespace) -> int:
    for attempt in range(3):
        try:
            return _run_gate(args)
        except ValueError as error:
            if attempt == 2 or not str(error).startswith(
                "watched input entry or ancestor changed:"
            ):
                raise
            emit_warning("[lift-gate] watched input changed; restarting validation")


def _run_gate(args: argparse.Namespace) -> int:
    structured = getattr(args, "json", False)
    stages = []
    outcomes = []

    def report(line: str) -> None:
        if not structured:
            emit_text(line)

    root = repo_layout().root
    selectors: list[str] = list(args.selectors)
    target = args.target_id
    check = getattr(args, "naming_check", None)
    if check is not None:
        if selectors:
            raise ValueError(
                "--naming-check supplies all selectors; do not add positional selectors"
            )
        target, selectors = naming_check_selectors(check, target)
        report(
            f"== naming-check coverage: {len(selectors)} function records from {check} =="
        )
    # Legacy form is `gate SELECTOR TARGET`; argparse assigns both positionals to
    # `selectors`, and a selector always carries `@` while a target id never does.
    if target is None and len(selectors) >= 2 and "@" not in selectors[-1]:
        target = selectors.pop()
    if not selectors:
        raise ValueError("lift gate requires a selector")
    if len(selectors) > 1 and args.target_id is None and check is None:
        raise ValueError("multiple selectors require --target TARGET")

    # Resolve the complete membership before any target metadata write. Registry
    # refs and canonical selectors must name the same target as the metadata gates.
    resolved = resolve_function_selectors(selectors)
    if target is None:
        target = resolved[0][0].target.value
    else:
        target = normalize_target_id(target).value
    for selector, (function, _manifest, source) in zip(selectors, resolved):
        if function.target.value != target:
            raise ValueError(f"selector {selector} does not belong to target {target}")
        if source is None:
            raise ValueError(f"no authored source for {selector}")

    if getattr(args, "generation_only", False):
        if not structured or check is not None or args.generation:
            raise ValueError(
                "generation-only requires JSON and explicit selectors only"
            )
        pins = _generation(root, resolved)
        emit_json(
            {
                "schema": "harness.lift-inputs/v1",
                "target": target,
                "measured": False,
                "members": [
                    {"selector": function.value, "input_generation": pins[source]}
                    for function, _, source in resolved
                ],
            }
        )
        return 0

    rc = 0
    # ---- target-scoped metadata stages, once per target ---------------------
    map_path = root / TARGETS_ROOT / target / TARGET_SYMBOLS_NAME
    if _map_is_sorted(map_path):
        stages.append({"stage": "normalize", "skipped": True})
        report(f"== symbols normalize {target} == skipped (map already sorted)")
    else:
        report(f"== symbols normalize {target} ==")
        stage_rc, output = _run_module(
            "harness.commands.symbols",
            ["normalize", target, "--write"],
            "symbols-normalize",
        )
        stages.append({"stage": "normalize", "exit_code": stage_rc, "output": output})
        if stage_rc:
            report(output.rstrip())
            rc = 1
    report(f"== symbols check {target} ==")
    stage_rc, output = _run_module(
        "harness.commands.symbols", ["check", target], "symbols"
    )
    stages.append({"stage": "symbols", "exit_code": stage_rc, "output": output})
    report(output.rstrip())
    if stage_rc:
        rc = 1
    report(f"== splat {target} ==")
    stage_rc, output = _run_module("harness.commands.splat", [target], "splat")
    stages.append({"stage": "splat", "exit_code": stage_rc, "output": output})
    report(output.rstrip())
    if stage_rc:
        rc = 1

    # ---- one native measurement per selector --------------------------------
    current = resolve_function_selectors(selectors)
    if current != resolved:
        raise ValueError("selector membership changed during target metadata checks")
    units = {}
    for member in current:
        units.setdefault(member[2], []).append(member)
    pinned = getattr(args, "generation", False)
    before = _generation(root, current) if pinned else None
    reports = {}
    for selector, (function, _, source) in zip(selectors, current, strict=True):
        report(f"== asm-diff {selector} ==")
        if source not in reports:
            reports[source] = _measure_unit(units[source])
        native_rc, output, byte_status = reports[source][function.address]
        outcomes.append(
            {
                "selector": function.value,
                "exit_code": native_rc,
                "bytes": byte_status,
                "evidence": output,
            }
        )
        report(output.rstrip())
        report(f"== byte-match {selector} ==\n{byte_status} (single measurement)")
        if native_rc:
            rc = 1

    report("== git diff --check (informational) ==")
    diff = subprocess.run(
        [
            "git",
            "--no-optional-locks",
            "-c",
            "diff.autoRefreshIndex=false",
            "-C",
            str(root),
            "diff",
            "--check",
        ],
        check=False,
        capture_output=True,
        text=True,
    )
    if before is not None:
        if before != _generation(root, current):
            raise ValueError("lift gate input generation changed during comparison")
        for outcome, (_, _, source) in zip(outcomes, current, strict=True):
            outcome["input_generation"] = before[source]
    if structured:
        emit_json(
            {
                "schema": "harness.lift-gate/v1",
                "target": target,
                "stages": stages,
                "members": outcomes,
                "diff_check": diff.returncode,
                "passed": rc == 0,
            }
        )
        return rc
    if diff.returncode == 0:
        emit_text("diff-check: clean")
    else:
        emit_text(
            "diff-check: findings (pre-existing unrelated whitespace may be present)"
        )

    emit_text(
        f"== lift-gate {', '.join(selectors)}: {'PASS' if rc == 0 else 'FAIL'} =="
    )
    return rc


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness lift gate", description=__doc__)
    parser.add_argument(
        "selectors",
        nargs="*",
        help="TARGET@0xADDRESS selectors; the legacy form appends the target id",
    )
    parser.add_argument(
        "--target",
        dest="target_id",
        help="target id; required for multiple selectors so target stages run once",
    )
    parser.add_argument(
        "--naming-check",
        type=Path,
        metavar="FILE",
        help="use every affected function record from this saved naming check, including discovered callers",
    )
    parser.add_argument("--json", action="store_true")
    parser.add_argument(
        "--generation-only",
        action="store_true",
        help="inspect current input pins without running or accepting a gate",
    )
    parser.add_argument(
        "--generation",
        action="store_true",
        help="bind native results to source, target inputs and compiler hashes",
    )
    parser.set_defaults(handler=_run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)
