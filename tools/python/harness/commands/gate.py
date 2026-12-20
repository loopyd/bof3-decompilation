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
from harness.common.logging import emit_text, emit_warning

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


def _measure_native(selector: str, resolved) -> tuple[int, str, str]:
    """One in-process native measurement yielding both the diff and byte match.

    Returns ``(returncode, output_text, byte_status)`` where ``byte_status`` is
    ``MATCH`` or ``DIFFER`` so the caller can report the byte-match gate without a
    second native pass.
    """

    from harness.match.measurement import NativeMeasurement

    function, manifest, source = resolved
    if source is None:
        return (
            1,
            f"error: no authored source for {selector} (lifted source does not exist)\n",
            "N/A",
        )

    attempt = 1
    failures = set()
    while True:
        try:
            payload = NativeMeasurement(
                root=repo_layout().root,
                function=function,
                manifest=manifest,
                source=source,
            ).run(diagnostics=True)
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
            return 1, f"error: {text}\n", "N/A"
        byte_status = "MATCH" if payload.get("byte_match") else "DIFFER"
        status = "MATCH" if payload.get("exact_match") else "DIFF"
        line = f"{status} {function.value} {_evidence_line(payload)}\n"
        note, metadata_rc = _metadata_findings(source, function.address, payload)
        native_rc = 0 if payload.get("exact_match") else 1
        return (native_rc or metadata_rc), line + note, byte_status


_METADATA_MATCH_TOLERANCE = 0.05


def _metadata_findings(source: Path, address: int, payload: dict) -> tuple[str, int]:
    """Compare the declared progress tags with the measurement just taken.

    Returns one report line and a return code: 1 when the declaration contradicts
    the measurement, 0 when it agrees or cannot be attributed to this selector.
    """

    from harness.domain.tags import parse_progress_tags, parse_source_tag

    text = source.read_text(encoding="utf-8")
    try:
        declared_address = parse_source_tag(text)
        progress = parse_progress_tags(text)
    except ValueError as error:
        message = str(error)
        if "multiple function metadata blocks" in message:
            return f"metadata: not compared ({message})\n", 0
        return f"metadata: {message}\n", 1
    if progress is None:
        return "metadata: no @status/@match/@residual declared\n", 0
    if declared_address is not None and declared_address != address:
        return (
            "metadata: not compared (@source 0x"
            f"{declared_address:08X} does not name this selector)\n",
            0,
        )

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


def _run(args: argparse.Namespace) -> int:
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
        emit_text(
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

    rc = 0
    # ---- target-scoped metadata stages, once per target ---------------------
    map_path = root / TARGETS_ROOT / target / TARGET_SYMBOLS_NAME
    if _map_is_sorted(map_path):
        emit_text(f"== symbols normalize {target} == skipped (map already sorted)")
    else:
        emit_text(f"== symbols normalize {target} ==")
        stage_rc, output = _run_module(
            "harness.commands.symbols",
            ["normalize", target, "--write"],
            "symbols-normalize",
        )
        if stage_rc:
            emit_text(output.rstrip())
            rc = 1
    emit_text(f"== symbols check {target} ==")
    stage_rc, output = _run_module(
        "harness.commands.symbols", ["check", target], "symbols"
    )
    emit_text(output.rstrip())
    if stage_rc:
        rc = 1
    emit_text(f"== splat {target} ==")
    stage_rc, output = _run_module("harness.commands.splat", [target], "splat")
    emit_text(output.rstrip())
    if stage_rc:
        rc = 1

    # ---- one native measurement per selector --------------------------------
    current = resolve_function_selectors(selectors)
    if current != resolved:
        raise ValueError("selector membership changed during target metadata checks")
    for selector, member in zip(selectors, current, strict=True):
        emit_text(f"== asm-diff {selector} ==")
        native_rc, output, byte_status = _measure_native(selector, member)
        emit_text(output.rstrip())
        emit_text(f"== byte-match {selector} ==\n{byte_status} (single measurement)")
        if native_rc:
            rc = 1

    emit_text("== git diff --check (informational) ==")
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
    parser.set_defaults(handler=_run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)
