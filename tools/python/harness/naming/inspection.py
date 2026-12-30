"""Current naming debt, source spellings and mechanical preservation checks."""

from __future__ import annotations

from contextlib import nullcontext
from pathlib import Path
import re

from harness.common.lease import wait_for_writer
from harness.common.paths import format_relative_path
from harness.familiars.consumers import SourceScan
from harness.domain.claims import manifest_header_paths, manifest_source_paths
from harness.domain.ids import normalize_target_id
from harness.domain.inspection import InspectionScope, ListingScope
from harness.domain.manifests import load_target_manifests
from harness.domain.layout import parse_splat_layout
from harness.domain.registry import resolve_target_functions
from harness.domain.symbols import load_map, map_path

from .debt import (
    classify_raw_symbol,
    collect_symbol_debt,
    source_file_debt,
    support_files,
)
from .map_checks import symbol_findings
from .schema import name_report, token_index, size_words
from .source_identifiers import collect_source_identifiers
from harness.common.lexicon import mask_c_text

KINDS = ("debt", "symbols", "identifiers", "references", "files", "all")
_IDENTIFIER = re.compile(r"\b[A-Za-z_][A-Za-z0-9_]*\b")


def _target(root: Path, target: str, manifests=None):
    target = normalize_target_id(target).value
    if manifests is None:
        manifests = load_target_manifests(root)
    if target not in manifests:
        raise ValueError(f"unknown target: {target}")
    return target, manifests[target], manifests


def _locations(root: Path, manifest, names: set[str]) -> list[dict]:
    rows = []
    for path in sorted(
        set(
            manifest_source_paths(root, manifest)
            + manifest_header_paths(root, manifest)
        )
    ):
        text = mask_c_text(path.read_text(encoding="utf-8"))
        relative = format_relative_path(root, path)
        for match in _IDENTIFIER.finditer(text):
            if match.group() in names:
                rows.append(
                    {
                        "kind": "reference",
                        "target": manifest.id.value,
                        "name": match.group(),
                        "source": relative,
                        "line": text.count("\n", 0, match.start()) + 1,
                    }
                )
    return rows


def check_batch(
    root: Path, targets: list[str], *, wait_for_lease: bool = False
) -> list[dict]:
    """Check several targets against one manifest generation and source scan.

    A repository-wide sweep otherwise pays for the claim walk, the toolchain
    handshake and a full source scan once per target; the rows themselves are
    unchanged. Concurrent workers share one writer lease, so a sweep queues for
    it rather than reporting a companion's compile as this target's failure.
    """
    root = root.resolve()
    manifests = load_target_manifests(root)
    scan = SourceScan(root, manifests=manifests)
    tokens = token_index(manifests)
    reports = []
    with wait_for_writer() if wait_for_lease else nullcontext():
        for target in targets:
            reports.append(
                check_report(
                    root, target, (), manifests=manifests, scan=scan, tokens=tokens
                )
            )
    return reports


def list_report(
    root: Path, target: str, *, kind: str = "debt", limit: int | None = None
) -> dict:
    root = root.resolve()
    target, manifest, manifests = _target(root, target)
    tokens_by_target = token_index(manifests)
    if kind not in KINDS or limit is not None and limit < 1:
        raise ValueError("listing requires a supported kind and a positive limit")
    scope = ListingScope(operation="naming", target=target, kind=kind, limit=limit)
    rows, findings = [], []
    try:
        path = map_path(root, target)
        symbols = load_map(path)
        functions, data, embedded = collect_symbol_debt(root, {target: manifest})
        lines = {
            match.group(): number
            for number, text in enumerate(path.read_text().splitlines(), 1)
            if (match := _IDENTIFIER.search(text))
        }
        if kind in {"debt", "symbols", "all"}:
            relative = format_relative_path(root, path)
            for symbol in symbols:
                key = f"{target}:{symbol.name}"
                debt_kind = (
                    "function" if key in functions else "data" if key in data else None
                )
                report = name_report(
                    symbol.name,
                    target=target,
                    tokens_by_target=tokens_by_target,
                    kind=debt_kind,
                )
                if key in embedded:
                    debt_kind = "address"
                if debt_kind is None and not report.passed:
                    debt_kind = "schema"
                if kind == "debt" and debt_kind is None and not size_words(symbol.name):
                    continue
                rows.append(
                    {
                        "kind": "symbol",
                        "target": target,
                        "name": symbol.name,
                        "address": f"0x{symbol.address:08X}",
                        "debt_kind": debt_kind,
                        "debt_is_semantic_proof": False,
                        "source": relative,
                        "line": lines.get(symbol.name),
                        "alias_of": symbol.alias_of or None,
                        **report.as_dict(),
                    }
                )
        if kind in {"debt", "all"}:
            mapped = {(s.address, s.name) for s in symbols}
            layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
            for boundary in layout.boundaries:
                name = boundary.name
                if (
                    not name
                    or boundary.kind == "bin"
                    or (boundary.virtual_start, name) in mapped
                ):
                    continue
                if not classify_raw_symbol(name) and not size_words(name):
                    continue
                rows.append(
                    {
                        "kind": "boundary",
                        "target": target,
                        "name": name,
                        "address": f"0x{boundary.virtual_start:08X}",
                        "source": manifest.splat,
                        "line": None,
                        "debt_kind": "function" if boundary.is_function else "data",
                        "debt_is_semantic_proof": False,
                    }
                )
        if kind in {"identifiers", "all"}:
            rows.extend(collect_source_identifiers(root, target, manifests=manifests))
        if kind in {"references", "all"}:
            rows.extend(_locations(root, manifest, {row.name for row in symbols}))
        if kind in {"debt", "files", "all"}:
            support = support_files(root, manifests)
            for path in manifest_source_paths(root, manifest):
                if not path.is_file():
                    raise FileNotFoundError(f"missing claimed source: {path}")
                relative = format_relative_path(root, path)
                debt_kind = source_file_debt(root, path, manifests, support=support)
                if kind == "debt" and debt_kind is None:
                    continue
                rows.append(
                    {
                        "kind": "source_file",
                        "debt_kind": debt_kind,
                        "target": target,
                        "source": relative,
                        "line": 1,
                        "name": path.name,
                    }
                )
    except (OSError, UnicodeError, ValueError) as error:
        findings.append({"status": "unavailable", "message": str(error)})
    rows.sort(
        key=lambda row: (row["kind"], row["source"], row.get("line") or 0, row["name"])
    )
    return scope.report(rows, findings)


def selection_names(root, target, selected, manifests):
    """Resolve selected spellings once before asking Familiars for consumers."""
    manifest = manifests[target]
    if selected:
        for resolved in resolve_target_functions(
            root, tuple(selected), manifests={target: manifest}
        ):
            if resolved.source is None or resolved.compiled_symbol is None:
                raise ValueError(
                    f"selector has no reviewed authored function: {resolved.id}"
                )
            yield resolved.compiled_symbol
    else:
        yield from (
            symbol.canonical_name for symbol in load_map(map_path(root, target))
        )


def check_report(
    root: Path,
    target: str,
    selectors: tuple[str, ...] = (),
    *,
    manifests=None,
    scan: SourceScan | None = None,
    tokens: dict[str, tuple[str, ...]] | None = None,
) -> dict:
    root = root.resolve()
    target, manifest, manifests = _target(root, target, manifests)
    selected = InspectionScope(target=target).select(selectors)
    consumers = set(selectors)
    coverage_findings = []
    try:
        names = set()
        names.update(selection_names(root, target, selected, manifests))
        if scan is None:
            scan = SourceScan(root, manifests=manifests)
        discovered, coverage_findings = scan.consumers(target, names)
        consumers.update(discovered)
    except (OSError, UnicodeError, RuntimeError, ValueError) as error:
        coverage_findings.append(
            {"status": "unavailable", "code": "consumer_inputs", "message": str(error)}
        )
    from harness.decomp import metadata

    from harness.common.lease import wait_for_writer

    with wait_for_writer():
        result = metadata.report(
            root,
            target,
            check=True,
            selectors=tuple(sorted(consumers)) if selected else (),
            manifests=manifests,
        )
    result["findings"].extend(coverage_findings)
    result["operation"] = "naming"
    result["scope"]["selectors"] = sorted(str(value) for value in selected)
    result["scope"]["whole_target"] = not bool(selected)
    try:
        errors = symbol_findings(root, target, reviewed=True, manifests=manifests)
        result["findings"].extend(
            {"status": "failed", "code": "symbols", "message": error}
            for error in errors
        )
    except (OSError, UnicodeError, ValueError) as error:
        result["findings"].append(
            {"status": "unavailable", "code": "symbols", "message": str(error)}
        )
    result["findings"].extend(
        _schema_findings(
            root, target, manifest, names, manifests=manifests, tokens=tokens
        )
    )
    result["incomplete"] = any(
        row["status"] == "unavailable" for row in result["findings"]
    )
    result["passed"] = not result["findings"]
    return result


def _schema_findings(
    root: Path,
    target: str,
    manifest,
    names,
    *,
    manifests,
    tokens: dict[str, tuple[str, ...]] | None = None,
) -> list[dict]:
    """Report every semantic name that breaks the naming grammar."""
    tokens_by_target = token_index(manifests) if tokens is None else tokens
    try:
        functions, data, _ = collect_symbol_debt(root, {target: manifest})
    except (OSError, ValueError):
        functions, data = set(), set()
    findings = []
    for name in sorted(names):
        key = f"{target}:{name}"
        kind = "function" if key in functions else "data" if key in data else None
        report = name_report(
            name, target=target, tokens_by_target=tokens_by_target, kind=kind
        )
        if report.passed:
            continue
        findings.append(
            {
                "status": "failed",
                "code": "schema",
                "name": name,
                "tokens": len(report.tokens),
                "length": report.length,
                "violations": list(report.violations),
                "message": f"{name}: {','.join(report.violations)}",
            }
        )
    return findings
