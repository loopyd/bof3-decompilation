"""Live, target-qualified status for every tracked C lift."""

from __future__ import annotations

import json
from collections import Counter, defaultdict
from pathlib import Path
import sqlite3
import tempfile
from typing import Any, Iterable


from ..common.digests import json_sha256
from ..domain.manifests import TargetManifest, load_target_manifests
from ..domain.ids import normalize_target_id
from ..domain.functions import parse_function_records
from ..domain.tags import count_function_metadata, lift_lifecycle, parse_progress_tags
from ..match.asm_diff import (
    run_asm_diff_one,
)
from ..match.status_cache import MatchStatusCache

from .preflight import DiffRunner, _build_preflight, _run_batch_misses

"""Worklist item: (target, source_path, address, source_name, fingerprint_key, manifest)."""


def select_manifests(
    root: Path, target_ids: Iterable[str] = ()
) -> list[tuple[str, TargetManifest]]:
    """Resolve optional target operands and retain canonical target ordering."""

    return _select_targets(load_target_manifests(root), target_ids)


def _select_targets(
    manifests: dict[str, TargetManifest], target_ids: Iterable[str]
) -> list[tuple[str, TargetManifest]]:
    requested = list(target_ids)
    if not requested:
        return sorted(manifests.items())
    selected: dict[str, TargetManifest] = {}
    for target in requested:
        normalized = normalize_target_id(target).value
        if normalized not in manifests:
            raise ValueError(f"unknown target: {target}")
        selected[normalized] = manifests[normalized]
    return sorted(selected.items())


def collect_lifts(
    root: Path,
    manifests: Iterable[tuple[str, TargetManifest]],
    *,
    diff_runner: DiffRunner = run_asm_diff_one,
    cache: MatchStatusCache | None = None,
    inventory: dict[str, TargetManifest] | None = None,
) -> list[dict[str, Any]]:
    """Compile and compare every lift in the supplied target manifests.

    Uses a preflight + batch build strategy (Phases 2.3.1 and 2.3.2):
    1. Preflight separates invalid/cached from valid cache-miss sources.
    2. Valid misses are batch-built per owning target, then compared
       individually without issuing another build per source.
    3. On batch failure, falls back to per-source build-and-compare.
    """

    ready, worklist = _build_preflight(root, manifests, cache, all_manifests=inventory)
    batch_records = _run_batch_misses(root, worklist, diff_runner, cache)
    if cache is not None:
        cache.validate()
    records = ready + batch_records
    records.sort(key=lambda r: (r["target"], r["source"]))
    return records


def index_coverage(
    root: Path, manifests: Iterable[tuple[str, TargetManifest]]
) -> tuple[dict[str, int], dict[str, list[dict[str, str]]]]:
    """Return index counts and contains-data functions; only when fresh."""

    from ..analysis.index import connect_status

    with connect_status(root) as connection:
        counts, flagged = connection.function_coverage(
            target for target, _ in manifests
        )
    return counts, {
        target: [
            {"address": f"0x{address:08X}", "name": name} for address, name in rows
        ]
        for target, rows in flagged.items()
    }


class StatusReport:
    """Combine one ordered lift sample with optional fresh index coverage."""

    def __init__(self, root: Path, manifests: list[tuple[str, TargetManifest]]) -> None:
        self.targets = [target for target, _ in manifests]
        self.error: str | None = None
        try:
            self.coverage, self.flagged = index_coverage(root, manifests)
        except (FileNotFoundError, ValueError, sqlite3.DatabaseError) as exc:
            self.coverage, self.flagged = {}, {}
            self.error = str(exc)

    def render(
        self, records: list[dict[str, Any]], *, metadata: bool
    ) -> dict[str, Any]:
        groups = defaultdict(list)
        for record in records:
            groups[record["target"]].append(record)
        statuses = (
            {"valid": "uncompared", "invalid": "invalid"}
            if metadata
            else {"exact": "exact", "partial": "partial", "invalid": "invalid"}
        )
        totals = dict.fromkeys(statuses, 0)
        targets = []
        for target in self.targets:
            functions = groups[target]
            observed = Counter(row["status"] for row in functions)
            counts = {label: observed[key] for label, key in statuses.items()}
            for label, count in counts.items():
                totals[label] += count
            targets.append(
                {
                    "target": target,
                    "lifts": {**counts, "total": len(functions)},
                    "indexed_functions": self.coverage.get(target),
                    "contains_data": self.flagged.get(target, []),
                    "coverage_error": self.error,
                    "functions": functions,
                }
            )
        return {
            "schema": "bof3.decomp-status/v1",
            **({"mode": "metadata"} if metadata else {}),
            "targets": targets,
            "lifts": {**totals, "total": len(records)},
            "indexed_functions": sum(self.coverage.values())
            if self.error is None
            else None,
            "contains_data": [row for rows in self.flagged.values() for row in rows],
            "coverage_error": self.error,
        }


def build_report(
    root: Path,
    target_ids: Iterable[str] = (),
    *,
    diff_runner: DiffRunner = run_asm_diff_one,
    use_cache: bool = True,
) -> dict[str, Any]:
    """Build a complete live status report; index coverage is supplementary."""

    inventory = load_target_manifests(root)
    manifests = _select_targets(inventory, target_ids)
    try:
        cache = MatchStatusCache(root) if use_cache else None
    except sqlite3.DatabaseError:
        cache = None
    try:
        records = collect_lifts(
            root, manifests, diff_runner=diff_runner, cache=cache, inventory=inventory
        )
    finally:
        if cache is not None:
            cache.close()
    return StatusReport(root, manifests).render(records, metadata=False)


def partial_inventory(root: Path, target_ids: Iterable[str] = ()) -> dict[str, Any]:
    """Use current receipts and mark uncached claims without launching native builds."""
    inventory = load_target_manifests(root)
    manifests = _select_targets(inventory, target_ids)
    try:
        cache = MatchStatusCache(root, read_only=True, cached_inspections_only=True)
    except (OSError, ValueError, sqlite3.DatabaseError):
        cache = None
    try:
        records, misses = _build_preflight(
            root, manifests, cache, all_manifests=inventory
        )
        if cache is not None:
            cache.validate()
    finally:
        if cache is not None:
            cache.close()
    measured = sum(row["status"] in ("exact", "partial") for row in records)
    for items in misses.values():
        metadata = {}
        for item in items:
            _, source, address, _, _, _ = item
            if source not in metadata:
                text = source.read_text(encoding="utf-8")
                metadata[source] = (
                    {
                        r.address: (r.spelling, r.metadata)
                        for r in parse_function_records(text)
                    }
                    if count_function_metadata(text) > 1
                    else {address: (source.stem, text)}
                )
            name, text = metadata[source][address]
            status = lift_lifecycle(text)
            record = _metadata_record(item)
            record.update(
                function=name,
                status="unverified" if status == "exact" else status,
                reason="No current native receipt",
            )
            if status == "partial":
                progress = parse_progress_tags(text)
                if progress:
                    record["reason"] += ": " + progress[2]
            records.append(record)
    records.sort(key=lambda row: (row["target"], row["source"], row["address"] or ""))
    report = StatusReport(root, manifests).render(records, metadata=False)
    report["mode"] = "inventory"
    report["measured"] = measured
    for group in [report, *report["targets"]]:
        counts = group["lifts"]
        counts["unverified"] = (
            counts["total"] - counts["exact"] - counts["partial"] - counts["invalid"]
        )
    return report


def _metadata_record(item: tuple) -> dict[str, Any]:
    """One metadata-valid lift whose native status was deliberately not compared."""

    target, source, address, source_name, _key, _manifest = item
    return {
        "target": target,
        "function": source.stem,
        "compiled_symbol": None,
        "address": f"0x{address:08X}",
        "source": source_name,
        "status": "uncompared",
        "reason": "",
        "instruction_count": None,
        "match_percent": None,
        "original_size": None,
        "current_size": None,
        "size_delta": None,
    }


def build_metadata_report(root: Path, target_ids: Iterable[str] = ()) -> dict[str, Any]:
    """Validate lift metadata, ownership and diff links without native compilation.

    ``build_report`` owns live exact/partial status and its per-lift native
    comparison. This report is the cheap metadata/link gate used by
    ``validate-sources``: invalid discovery is the same ``_build_preflight``
    pass, so no metadata, ownership or Splat-link error is skipped, while a
    metadata-valid lift is reported ``uncompared`` instead of compiled.
    """

    inventory = load_target_manifests(root)
    manifests = _select_targets(inventory, target_ids)
    ready, worklist = _build_preflight(root, manifests, None, all_manifests=inventory)
    records = list(ready)
    for items in worklist.values():
        records.extend(_metadata_record(item) for item in items)
    records.sort(key=lambda record: (record["target"], record["source"]))
    return StatusReport(root, manifests).render(records, metadata=True)


def render_text(report: dict[str, Any], detail: str = "full") -> str:
    """Render deterministic status at the requested context budget."""

    lifts = report["lifts"]
    coverage = (
        f"{lifts['total']}/{report['indexed_functions']}"
        if report["indexed_functions"] is not None
        else f"unavailable ({report['coverage_error']})"
    )
    lines = [
        f"lifts: exact={lifts['exact']} partial={lifts['partial']} invalid={lifts['invalid']} total={lifts['total']}",
    ]
    if detail == "minimal":
        return lines[0]
    lines.insert(0, "decompilation status")
    lines.append(f"index coverage: {coverage}")
    for target in report["targets"]:
        counts = target["lifts"]
        indexed = target["indexed_functions"]
        target_coverage = (
            f"{counts['total']}/{indexed}" if indexed is not None else "unavailable"
        )
        lines.append(
            f"{target['target']}: exact={counts['exact']} partial={counts['partial']} invalid={counts['invalid']} lifts={counts['total']} indexed={target_coverage}"
        )
        for entry in target.get("contains_data", []):
            lines.append(
                f"  CONTAINS-DATA {entry['name']}@{entry['address']} not liftable until the Splat segment is split"
            )
        for function in target["functions"]:
            if function["status"] == "invalid":
                lines.append(
                    f"  INVALID {function['function']}@{function['address'] or '?'} {function['reason']}"
                )
                continue
            if detail != "full":
                continue
            instructions = function["instruction_count"]
            lines.append(
                f"  {function['status'].upper()} {function['function']}@{function['address']} "
                f"insn={instructions['matching']}/{max(instructions['original'], instructions['current'], 1)}"
                f"({function['match_percent']:.2f}%) "
                f"bytes={function['original_size']}->{function['current_size']}({function['size_delta'] if function['size_delta'] is not None else 0:+d})"
            )
    return "\n".join(lines)


def status_page(
    report: dict[str, Any], state: str | None, limit: int, cursor: str | None
) -> dict[str, Any]:
    generation = json_sha256([state, report])
    start = 0
    if cursor is not None:
        token, separator, position = cursor.partition(":")
        if (
            not separator
            or token != generation
            or not position.isascii()
            or not position.isdecimal()
        ):
            raise ValueError("invalid or stale status cursor")
        start = int(position)
    rows = []
    count = 0
    for target in report["targets"]:
        for row in target["functions"]:
            if state is not None and row["status"] != state:
                continue
            if start <= count < start + limit:
                rows.append(
                    {
                        key: row.get(key)
                        for key in (
                            "target",
                            "address",
                            "source",
                            "function",
                            "status",
                            "match_percent",
                            "reason",
                        )
                    }
                )
            count += 1
    if cursor is not None and not 0 < start < count:
        raise ValueError("status cursor outside result set")
    end = start + len(rows)
    totals = report["lifts"]
    measured = report.get("measured", totals["exact"] + totals["partial"])
    return {
        **({"mode": report["mode"]} if "mode" in report else {}),
        "schema": "bof3.decomp-status-page/v1",
        "lifts": totals,
        "measured": measured,
        "unmeasured": totals["total"] - measured,
        "coverage_error": report["coverage_error"],
        "target_count": len(report["targets"]),
        "state": state,
        "matching": count,
        "rows": rows,
        "truncated": end < count,
        "next_cursor": f"{generation}:{end}" if end < count else None,
    }


def project_report(report: dict[str, Any], detail: str) -> dict[str, Any]:
    """Project display JSON without changing the complete persisted report."""

    if detail == "full":
        return report
    projected: dict[str, Any] = {
        "schema": report["schema"],
        "lifts": report["lifts"],
        "indexed_functions": report["indexed_functions"],
        "contains_data": report.get("contains_data", []),
        "coverage_error": report["coverage_error"],
    }
    if detail == "minimal":
        return projected
    projected["targets"] = [
        {
            "target": target["target"],
            "lifts": target["lifts"],
            "indexed_functions": target["indexed_functions"],
            "invalid": [
                function
                for function in target["functions"]
                if function["status"] == "invalid"
            ],
        }
        for target in report["targets"]
    ]
    return projected


def write_report(path: Path, report: dict[str, Any]) -> None:
    """Atomically persist the JSON representation requested by the caller."""

    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(
        mode="w", encoding="utf-8", dir=path.parent, delete=False
    ) as stream:
        temporary = Path(stream.name)
        json.dump(report, stream, indent=2, sort_keys=True)
        stream.write("\n")
    temporary.replace(path)
