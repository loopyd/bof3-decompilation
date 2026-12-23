"""Structured, target-qualified diagnostics from live translation units."""

from __future__ import annotations

from pathlib import Path

from harness.build.driver import inspect_compiler_passes
from harness.common.process import ProcessCleanupError
from harness.domain.ids import parse_function_id
from harness.domain.manifests import load_target_manifests
from harness.domain.registry import resolve_target_functions
from harness.match.measurement import NativeMeasurement
from harness.match.output import comparison_window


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


def compare_units(
    root: Path,
    selectors: list[str],
    *,
    context: int,
    limit: int,
    offset: int,
    passes: bool,
) -> dict:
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
            if passes:
                identity, dumps = inspect_compiler_passes(root, source)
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
                row["window"] = comparison_window(result, context, offset, limit)
                if passes:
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
