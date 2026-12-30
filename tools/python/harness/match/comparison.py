"""Structured, target-qualified diagnostics from live translation units."""

from __future__ import annotations

from hashlib import sha256
from pathlib import Path

from harness.build.driver import inspect_compiler_passes
from harness.common.files import read_file
from harness.common.process import ProcessCleanupError
from harness.domain.ids import parse_function_id
from harness.domain.manifests import load_target_manifests
from harness.domain.registry import resolve_target_functions
from harness.match.measurement import NativeMeasurement
from harness.match.output import comparison_windows


def _pass_window(text: str, symbol: str, offset: int, limit: int) -> dict:
    lines = text.splitlines()
    marker = f";; Function {symbol}"
    start = next((i for i, line in enumerate(lines) if line.strip() == marker), None)
    if start is None:
        return {"available": False, "reason": "no matching function header"}
    stop = next(
        (
            i
            for i in range(start + 1, len(lines))
            if lines[i].startswith(";; Function ")
        ),
        len(lines),
    )
    end = min(stop, start + offset + limit)
    return {
        "available": True,
        "function_line": start + 1,
        "total": stop - start,
        "next_offset": end - start if end < stop else None,
        "lines": [
            {"line": i + 1, "text": lines[i]} for i in range(start + offset, end)
        ],
    }


def packet_comparison(root, source, selector, result):
    ref = parse_function_id(selector)
    size = result["original_size"]
    path = Path(result["outputs"]["original_bytes"]).relative_to(root)
    if (
        not path.is_relative_to("out")
        or path.name != "original.bin"
        or int(result["address"], 16) != ref.address
    ):
        raise ValueError("unexpected native byte evidence")
    original = read_file(root, path.as_posix(), max_bytes=size)
    digest = sha256(original).hexdigest()
    if (
        not original
        or len(original) != size
        or size % 4
        or digest != result["original_sha256"]
    ):
        raise ValueError("incomplete or stale original instruction bytes")
    identity, dumps = inspect_compiler_passes(root, source)
    return dict(
        selector=selector,
        original_bytes=dict(
            address=result["address"],
            size=size,
            sha256=digest,
            hex=[original[i : i + 32].hex() for i in range(0, size, 32)],
        ),
        source=source.relative_to(root).as_posix(),
        **{
            key: result[key]
            for key in (
                "function",
                "byte_match",
                "exact_match",
                "original_size",
                "current_size",
                "instruction_count",
                "first_mismatch",
            )
        },
        **comparison_windows(result, 8, 0, 256, instruction_window=True),
        compiler={
            **identity,
            "passes": {
                name: _pass_window(text, result["function"], 0, 256)
                for name, text in dumps.items()
            },
        },
    )


def compare_units(
    root: Path,
    selectors: list[str],
    *,
    context: int,
    limit: int,
    offset: int,
    passes: bool,
    instruction_window: bool = False,
    stage_name: str | None = None,
) -> dict:
    if stage_name == "diagnose" and (len(selectors) != 1 or offset):
        raise ValueError("diagnosis requires one selector and zero offset")
    if instruction_window and (len(selectors) != 1 or offset):
        raise ValueError("instruction window requires one selector and zero offset")
    if (
        not 1 <= len(selectors) <= 64
        or not 1 <= limit <= 256
        or offset < 0
        or not 0 <= context <= 32
    ):
        raise ValueError(
            "require 1-64 selectors, 1-256 rows, nonnegative offset and 0-32 context"
        )
    manifests = load_target_manifests(root)
    targets = {}
    units = {}
    reports = {}
    keys = []
    for selector in selectors:
        try:
            function = parse_function_id(selector)
        except ValueError as error:
            reports[selector] = {"error": str(error)}
            keys.append(selector)
            continue
        keys.append(function.value)
        targets.setdefault(function.target.value, {})[function.value] = function
    for functions in targets.values():
        try:
            members = resolve_target_functions(
                root, tuple(functions.values()), manifests=manifests
            )
        except (OSError, ValueError, RuntimeError) as error:
            for key in functions:
                reports[key] = {"error": str(error)}
            continue
        for member in members:
            if member.source is None:
                reports[member.id.value] = {"error": "no authored source"}
            else:
                units.setdefault((member.id.target.value, member.source), []).append(
                    member
                )
    for (target, source), members in units.items():
        try:
            measurement = NativeMeasurement(
                root=root,
                source=source,
                function=members[0].id,
                manifest=manifests[target],
            )
            results = measurement.measure_unit([member.id for member in members])
            if passes or stage_name:
                identity, dumps = inspect_compiler_passes(
                    root, source, stage_name=stage_name
                )
            for member in members:
                result = results[member.id.address]
                row = {
                    key: result[key]
                    for key in (
                        "function",
                        "byte_match",
                        "exact_match",
                        "original_size",
                        "current_size",
                        "instruction_count",
                        "first_mismatch",
                    )
                }
                row["source"] = source.relative_to(root).as_posix()
                row.update(
                    comparison_windows(
                        result,
                        context,
                        offset,
                        limit,
                        instruction_window=instruction_window,
                    )
                )
                if stage_name == "diagnose":
                    from harness.match.late_passes import diagnose

                    stages = {
                        name: _pass_window(text, result["function"], 0, 512)
                        for name, text in dumps.items()
                    }
                    row["compiler"] = {
                        **identity,
                        "hypotheses": diagnose(row, stages),
                        "stages": {
                            name: {k: v for k, v in window.items() if k != "lines"}
                            for name, window in stages.items()
                        },
                    }
                elif passes or stage_name:
                    row["compiler"] = {
                        **identity,
                        "passes": {
                            name: _pass_window(text, result["function"], offset, limit)
                            for name, text in dumps.items()
                        },
                    }
                reports[member.id.value] = row
        except ProcessCleanupError:
            raise
        except (OSError, ValueError, RuntimeError) as error:
            for member in members:
                reports[member.id.value] = {"error": str(error)}
    return {
        "schema": "harness.native-comparison/v1",
        "units": len(units),
        "members": [{"selector": key, **reports[key]} for key in keys],
    }
