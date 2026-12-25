#!/usr/bin/env python3
"""Emit one target-qualified BOF3 lift brief without editing the worktree."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import sys
import tomllib
from typing import Any


sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools" / "python"))

from harness.common.action_client import run_actions
from harness.domain.ids import FUNCTION_ID_FORMAT, FUNCTION_ID_HELP, parse_function_id

ROOT = Path(__file__).resolve().parents[4]

SYMBOL = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*) = 0x([0-9A-F]{8});$")


def selector(value: str) -> tuple[str, int]:
    try:
        function = parse_function_id(value)
    except ValueError as error:
        raise argparse.ArgumentTypeError(f"expected {FUNCTION_ID_HELP}") from error
    return function.target.value, function.address


def data_table_probe(
    binary: Path, load_address: int, address: int
) -> dict[str, Any] | None:
    """Heuristic: an alleged function whose window is mostly aligned code
    pointers (and lacks a stack prolog) is probably a mis-analyzed data table
    (sce10eff/00@0x801D2708, scena16/00@0x801F8538 precedents)."""
    if not binary.is_file() or address < load_address:
        return None
    payload = binary.read_bytes()
    offset = address - load_address
    window = payload[offset : offset + 64]
    if len(window) < 16:
        return None
    words = [
        int.from_bytes(window[i : i + 4], "little") for i in range(0, len(window), 4)
    ]
    nonzero = [w for w in words if w]
    pointers = [
        w
        for w in nonzero
        if w % 4 == 0 and load_address <= w < load_address + len(payload)
    ]
    prolog = bool(words) and (words[0] >> 16) == 0x27BD  # addiu $sp,$sp,-N
    likely = len(nonzero) >= 3 and len(pointers) * 4 >= len(nonzero) * 3 and not prolog
    return {
        "window_bytes": len(window),
        "nonzero_words": len(nonzero),
        "code_pointer_words": len(pointers),
        "stack_prolog": prolog,
        "likely_data_table": likely,
        "warning": (
            "bytes look like a function-pointer table, not code: verify with raw "
            "disassembly before lifting; promote splat asm->rodata (T_<ADDR>) if data"
            if likely
            else None
        ),
    }


def map_names(path: Path, address: int) -> list[str]:
    if not path.is_file():
        return []
    return [
        match.group(1)
        for line in path.read_text().splitlines()
        if (match := SYMBOL.fullmatch(line)) and int(match.group(2), 16) == address
    ]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "function", type=selector, metavar=FUNCTION_ID_FORMAT, help=FUNCTION_ID_HELP
    )
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument(
        "--prepare",
        action="store_true",
        help="regenerate disposable splat/m2ctx/m2c evidence under out/skill-evidence",
    )
    args = parser.parse_args()
    root = args.root.resolve()
    target, address = args.function
    if not (root / "config" / "targets" / target / "target.toml").is_file():
        parser.error(f"unknown target: {target}")
    print(
        json.dumps(
            briefs(root, target, [address], args.prepare)[0], indent=2, sort_keys=True
        )
    )
    return 0


def briefs(root: Path, target: str, addresses: list[int], prepare: bool) -> list[dict]:
    from harness.domain.manifests import load_target_manifests

    manifest = load_target_manifests(root).get(target)
    if manifest is None:
        raise ValueError(f"unknown target: {target}")
    reports = [_local(root, target, address, manifest) for address in addresses]
    functions = [row["function"] for row in reports]
    requests = [
        {
            "analysis rz-project": {
                "command": "status",
                "target": target,
                "json": True,
                "decode_json": True,
            }
        },
        {
            "analysis query": {
                "command": "mission-batch",
                "selectors": functions,
                "decode_json": True,
            }
        },
    ]
    requests.extend(
        {
            "lift asm-diff": {
                "function": row["function"],
                "json": True,
                "decode_json": True,
            }
        }
        for row in reports
        if row["source"]["exists"]
    )
    rizin, missions, *comparisons = run_actions(root, requests)
    members = missions.get("json", {}).get("members")
    pending = iter(comparisons)
    for index, report in enumerate(reports):
        report["rizin"] = rizin
        request = missions["command"]
        if members is None:
            report["mission"] = missions
        elif "error" in members[index]:
            report["mission"] = {
                "command": request,
                "exit_code": 2,
                "stderr": members[index]["error"],
            }
        else:
            report["mission"] = {
                "command": request,
                "exit_code": 0,
                "json": members[index],
            }
        _complete(
            root, report, next(pending) if report["source"]["exists"] else None, prepare
        )
    return reports


def _local(root: Path, target: str, address: int, manifest_obj) -> dict:
    manifest_path = root / "config" / "targets" / target / "target.toml"
    if not manifest_path.is_file():
        raise ValueError(f"unknown target: {target}")
    manifest = tomllib.loads(manifest_path.read_text())
    from harness.domain.claims import (
        manifest_header_paths,
        resolve_manifest_source_for_address,
    )

    source = (
        resolve_manifest_source_for_address(root, manifest_obj, address)
        if manifest_obj is not None
        else None
    )
    # Target-qualified claims name the private headers; fall back to the
    # legacy adjacent/root internal.h only when no claim resolves.
    header = next(
        (
            candidate
            for candidate in manifest_header_paths(root, manifest_obj)
            if candidate.is_file()
        ),
        None,
    )
    if header is None:
        header = (
            source.parent / "internal.h"
            if source is not None and (source.parent / "internal.h").is_file()
            else root / manifest["source_dir"] / "internal.h"
        )
    map_path = root / "config" / "targets" / target / "symbols.txt"
    binary = root / manifest["binary"]
    payload_offset = address - int(manifest["load_address"])

    report: dict[str, Any] = {
        "schema": "bof3.skill-function-brief/v1",
        "function": f"{target}@0x{address:08X}",
        "target": target,
        "address": f"0x{address:08X}",
        "manifest": manifest_path.relative_to(root).as_posix(),
        "load_address": f"0x{int(manifest['load_address']):08X}",
        "payload_offset": None if payload_offset < 0 else f"0x{payload_offset:X}",
        "carve_probe_range": (
            None
            if payload_offset < 0
            else f"0x{payload_offset:X}:0x{payload_offset + 64:X}"
        ),
        "binary": {
            "path": binary.relative_to(root).as_posix(),
            "exists": binary.is_file(),
            **(
                {
                    "size": binary.stat().st_size,
                    "sha256": hashlib.sha256(binary.read_bytes()).hexdigest(),
                }
                if binary.is_file()
                else {}
            ),
        },
        "source": {
            "path": None if source is None else source.relative_to(root).as_posix(),
            "exists": source is not None and source.is_file(),
        },
        "local_declarations": {
            "map_names_at_address": map_names(map_path, address),
            "header_mentions_address": bool(
                header.is_file() and f"{address:08X}" in header.read_text()
            ),
        },
        "data_table_probe": data_table_probe(
            binary, int(manifest["load_address"]), address
        ),
    }
    return report


def _complete(root: Path, report: dict, comparison: dict | None, prepare: bool) -> None:
    if comparison is not None:
        report["asm_diff"] = comparison
        payload = comparison.get("json")
        if isinstance(payload, dict):
            report["lift_status"] = {
                "status": "exact" if payload.get("byte_match") else "partial",
                "function": payload.get("function"),
                "address": payload.get("address"),
                "instruction_count": payload.get("instruction_count"),
                "match_percent": payload.get("instruction_count", {}).get(
                    "match_percent"
                )
                if isinstance(payload.get("instruction_count"), dict)
                else None,
                "original_size": payload.get("original_size"),
                "current_size": payload.get("current_size"),
                "size_delta": payload.get("size_delta"),
            }
            report["byte_match"] = {
                "command": comparison["command"],
                "exit_code": comparison["exit_code"],
                "json": {
                    key: payload[key]
                    for key in (
                        "function",
                        "address",
                        "original_size",
                        "current_size",
                        "byte_match",
                    )
                    if key in payload
                },
            }
    if prepare:
        function = report["function"]
        target, address = selector(function)
        evidence = root / "out" / "skill-evidence" / target / f"func_{address:08X}"
        evidence.mkdir(parents=True, exist_ok=True)
        report["prepare"] = run_actions(
            root,
            [
                {"source splat": {"target": target}},
                {
                    "lift m2ctx": {
                        "function": function,
                        "out": str(evidence / "context.c"),
                    }
                },
                {
                    "lift m2c": {
                        "function": function,
                        "out": str(evidence / "candidate.c"),
                    }
                },
            ],
        )
        report["prepare_output"] = evidence.relative_to(root).as_posix()


if __name__ == "__main__":
    raise SystemExit(main())
