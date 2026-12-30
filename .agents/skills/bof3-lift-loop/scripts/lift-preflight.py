#!/usr/bin/env python3
"""Collapse the deterministic lift first actions into one tool call.

For each selector this runs, in order: lane-brief (offset + classification),
objdump disassembly of the brief's carve_probe_range, `analysis carve`, and
`lift m2c` for the C seed. The model's creative work - authoring the matching
C, wiring splat, and the gate loop - happens after this single call.
"""

from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
SCRIPTS_DIR = Path(__file__).resolve().parent
LANE_BRIEF = SCRIPTS_DIR / "lane-brief.py"
OBJDUMP = ROOT / "bin" / "objdump"
HARNESS = ROOT / "bin" / "harness"
PSYQ_MAP = ROOT / "config" / "sdk" / "psyq.txt"
sys.path.insert(0, str(SCRIPTS_DIR))
import psyco  # noqa: E402  (sibling module; PsyCO stub identification)
# PsyQ libc symbols (stdlib/string/stdio/math); used to classify library.
LIBC_NAMES = frozenset({
    "rand", "srand", "malloc", "free", "calloc", "realloc", "abort", "exit",
    "strcpy", "strncpy", "strcat", "strncat", "strlen", "strcmp", "strncmp",
    "strchr", "strrchr", "strstr", "strerror", "memcpy", "memset", "memmove",
    "memcmp", "printf", "sprintf", "snprintf", "puts", "putchar", "fputs",
    "fputc", "abs", "labs", "sqrt", "atof", "atoi", "atol", "qsort",
    "bsearch", "div", "ldiv", "time", "clock", "toupper", "tolower",
})
BRIEF_KEYS = (
    "payload_offset",
    "carve_probe_range",
    "reviewed_range",
    "binary",
    "data_table_probe",
    "load_address",
    "mission",
    "source",
)


def _run(cmd, stdin=None):
    result = subprocess.run(
        cmd, input=stdin, capture_output=True, text=True, cwd=str(ROOT)
    )
    return result.stdout, result.stderr, result.returncode


def _harness(actions):
    return _run([str(HARNESS)], stdin=json.dumps(actions))


def _harness_text(actions):
    """Render one harness batch as text from its ActionOutput envelopes."""
    stdout, stderr, _ = _harness(actions)
    try:
        rows = json.loads(stdout)
    except ValueError:
        return (stderr or stdout)[-400:]
    parts = []
    for row in rows if isinstance(rows, list) else [rows]:
        if not isinstance(row, dict):
            continue
        if row.get("result"):
            parts.append(json.dumps(row["result"], indent=1))
        for entry in row.get("logs") or []:
            if isinstance(entry, dict) and entry.get("message"):
                parts.append(str(entry["message"]))
        error = row.get("error")
        if error:
            parts.append(
                str(error.get("message") or error.get("code") or error)
                if isinstance(error, dict)
                else str(error)
            )
    return ("\n".join(parts) or stderr)[-2000:]


def _classify_lib(symbol: str) -> str:
    if symbol in LIBC_NAMES:
        return "libc"
    if symbol.startswith("Cd"):
        return "cd"
    if symbol.startswith(("Gs", "Cu", "Dr", "Pv", "Lt", "Pl", "Ot", "Vd", "Vz")):
        return "gpu"
    if symbol.startswith("Spu"):
        return "spu"
    if symbol.startswith(("Mcx", "Mix")):
        return "mdec"
    return "psyq"


def _map_lookup(selector: str, sel: dict):
    """Resolve the selector against the PsyQ SDK map. Fallback for non-stub SDK
    functions; returns None when the map is absent or has no entry."""
    if "@" not in selector or not PSYQ_MAP.is_file():
        return None
    target, addr = selector.rsplit("@", 1)
    addr_norm = addr.strip().lower()
    for line in PSYQ_MAP.read_text().splitlines():
        if "=" not in line:
            continue
        symbol, addrs = line.split("=", 1)
        for entry in addrs.split(","):
            entry = entry.strip()
            if "@" not in entry:
                continue
            map_target, map_addr = entry.rsplit("@", 1)
            if map_target.strip() == target and map_addr.strip().lower() == addr_norm:
                metrics = (sel.get("mission") or {}).get("metrics") or {}
                insns = metrics.get("instruction_count")
                return {
                    "symbol": symbol.strip(),
                    "library": _classify_lib(symbol.strip()),
                    "sdk_external": True,
                    "map_evidence": line.strip(),
                    "stub_like": insns is not None and insns <= 8,
                    "instruction_count": insns,
                }
    return None


def _psyq_detect(selector: str, sel: dict):
    """Identify a PsyQ SDK symbol for the selector in one PsyCO call.

    PsyCO reads the stub's (trampoline, funcnum) fingerprint straight from the
    binary and resolves it from the bundled seed - no SDK map required - so the
    lane resolves by PsyCO instead of discovery. The map is only a cross-check
    here and a fallback for non-stub SDK functions."""
    if "@" not in selector:
        return None
    target, addr = selector.rsplit("@", 1)
    try:
        runtime_addr = int(addr.strip(), 16)
    except ValueError:
        return None
    binary_rel = (sel.get("binary") or {}).get("path")
    load_address = sel.get("load_address")
    if not binary_rel or load_address is None:
        return _map_lookup(selector, sel)
    binary = ROOT / binary_rel
    if not binary.is_file():
        return _map_lookup(selector, sel)
    try:
        load_int = (
            int(load_address, 0) if isinstance(load_address, str) else int(load_address)
        )
    except ValueError:
        return _map_lookup(selector, sel)
    seed = psyco.load_seed()
    map_addr2sym = (
        psyco.load_map_addr2sym(PSYQ_MAP, target) if PSYQ_MAP.is_file() else None
    )
    ident = psyco.identify(runtime_addr, binary, load_int, seed, map_addr2sym)
    metrics = (sel.get("mission") or {}).get("metrics") or {}
    insns = metrics.get("instruction_count")
    if ident.get("psyq_stub"):
        symbol = ident.get("symbol")
        result = {
            "symbol": symbol,
            "library": _classify_lib(symbol) if symbol else None,
            "sdk_external": True,
            "stub_like": True,
            "psyco": ident,
        }
        if insns is not None:
            result["instruction_count"] = insns
        return result
    return _map_lookup(selector, sel)


def _caller_work(sel: dict) -> dict | None:
    """For call-site gaps, surface the required_work caller(s) and each caller's
    authored source, so the lane edits the caller (adds the extern declaration)
    instead of lifting the selector's stub."""
    mission = sel.get("mission") or {}
    required = mission.get("required_work") or []
    callers = []
    seen = set()
    for item in required:
        m = re.search(r"resolve caller (\S+)", str(item.get("description", "")))
        if not m:
            continue
        caller = m.group(1)
        if caller in seen:
            continue
        seen.add(caller)
        entry = {"selector": caller, "source_path": None, "source_exists": False}
        probe = (
            caller
            if "0x" in caller
            else re.sub(r"@([0-9a-fA-F]+)$", r"@0x\1", caller)
        )
        stdout, _, _ = _run([sys.executable, str(LANE_BRIEF), probe])
        try:
            csel = json.loads(stdout)["selectors"][0]
            src = csel.get("source") or {}
            entry["source_path"] = src.get("path")
            entry["source_exists"] = bool(src.get("exists"))
        except Exception:
            pass
        callers.append(entry)
    if not callers:
        return None
    return {"required_work": required, "callers": callers}


def preflight(selector: str) -> dict:
    out: dict = {"selector": selector, "errors": []}

    stdout, stderr, _ = _run([sys.executable, str(LANE_BRIEF), selector])
    sel = {}
    try:
        sel = json.loads(stdout)["selectors"][0]
    except Exception as error:
        out["errors"].append(f"brief: {error}: {stderr[-200:]}")
    out["brief"] = {key: sel.get(key) for key in BRIEF_KEYS}
    out["psyq"] = _psyq_detect(selector, sel)
    out["caller_work"] = _caller_work(sel)

    carve_range = sel.get("carve_probe_range")
    binary = (sel.get("binary") or {}).get("path")
    reviewed = sel.get('reviewed_range')
    if (reviewed or carve_range) and binary:
        if reviewed:
            start, end = hex(reviewed['start']), hex(reviewed['end'])
        else:
            start, end = carve_range.split(':')
        stdout, stderr, rc = _run(
            [
                str(OBJDUMP),
                "-b", "binary", "-m", "mips", "-EL", "-D", "-z",
                f"--start-address={start}",
                f"--stop-address={end}",
                str(ROOT / binary),
            ]
        )
        if rc or not stdout:
            out['errors'].append(f'disassembly failed: {stderr[-400:]}')
        out["disasm"] = stdout or stderr[-400:]
    else:
        out["errors"].append("disasm: missing carve_probe_range or binary path")

    if carve_range:
        out["carve"] = _harness_text(
            [{"analysis carve": {"selector": selector, "range": carve_range}}]
        )

    out["m2c"] = _harness_text([{"lift m2c": {"function": selector}}])
    return out


def main() -> int:
    if len(sys.argv) < 2:
        print(
            "usage: lift-preflight.py TARGET@0xADDRESS [more selectors...]",
            file=sys.stderr,
        )
        return 2
    results = [preflight(selector) for selector in sys.argv[1:]]
    print(json.dumps(results[0] if len(results) == 1 else results, indent=1))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())