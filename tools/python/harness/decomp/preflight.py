"""Lift build preflight: cache-aware batch diff planning and execution."""

from __future__ import annotations

from harness.common.paths import (
    OUT_ROOT,
    TARGETS_ROOT,
    TARGET_MANIFEST_NAME,
)

from pathlib import Path
import re
from typing import Any, Callable, Iterable

from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import hashlib

from harness.common import profiling
from harness.common.resources import cpu_capacity
from harness.common.process import ProcessCleanupError
from harness.domain.functions import FunctionRecord, parse_function_records
from harness.domain.tags import count_function_metadata
from harness.domain.policy import validate_matching_source
from harness.domain.symbols import load_map, load_target_bindings, map_path

from ..build.compilation import compile_sources
from ..domain.manifests import (
    TargetManifest,
    load_manifest_generation,
    load_target_manifests,
)
from ..domain.claims import manifest_source_paths
from ..domain.layout import ReviewedSplatLayout, parse_splat_layout
from ..domain.sources import (
    expected_lift_sources,
    reviewed_function_name,
    source_expected_key,
)
from ..domain.tags import parse_behavior_tag, parse_source_tag
from ..common.io import repo_layout
from ..match._asm_diff_payload import AsmDiffRequest
from ..match._asm_diff_run import _asm_diff_compare, _asm_diff_resolve
from ..match.status_cache import (
    MatchStatusCache,
    source_fingerprint,
    target_fingerprint,
)


_UNDEFINED = re.compile(r"undefined reference to `([^']+)'")


DiffRunner = Callable[[AsmDiffRequest], dict[str, Any]]


_Record = dict[str, Any]


_WorkItem = tuple[str, Path, int, str, str, TargetManifest]


def _failure_detail(error: Exception) -> str:
    symbols = sorted(set(_UNDEFINED.findall(str(error))))
    if symbols:
        return f"unbound symbols: {', '.join(symbols)}"
    return str(error).splitlines()[0]


def _invalid_record(
    root: Path, target: str, source: Path, reason: str, address: int | None = None
) -> dict[str, Any]:
    return {
        "target": target,
        "function": source.stem,
        "compiled_symbol": None,
        "address": None if address is None else f"0x{address:08X}",
        "source": source.relative_to(root).as_posix(),
        "status": "invalid",
        "reason": reason,
        "instruction_count": None,
        "match_percent": None,
        "original_size": None,
        "current_size": None,
        "size_delta": None,
    }


def _batch_result(
    root: Path,
    target: str,
    source: Path,
    address: int,
    source_name: str,
    result: dict[str, Any],
) -> _Record:
    """Build a status record from a live comparison result."""
    instructions = result["instruction_count"]
    return {
        "target": target,
        "function": result.get("function", source.stem),
        "compiled_symbol": result.get("function"),
        "address": f"0x{address:08X}",
        "source": source_name,
        "status": "exact" if result["byte_match"] else "partial",
        "reason": "",
        "instruction_count": {
            "original": instructions["original"],
            "current": instructions["current"],
            "matching": instructions["matching"],
        },
        "match_percent": instructions["match_percent"],
        "original_size": result["original_size"],
        "current_size": result["current_size"],
        "size_delta": result["size_delta"],
    }


def _validate_grouped_owner(
    root: Path,
    source: Path,
    manifest: TargetManifest,
    manifests: dict[str, TargetManifest],
) -> None:
    name = source.relative_to(root).as_posix()
    owners = [
        entry.id.value
        for entry in manifests.values()
        if name in entry.sources + entry.support_sources
    ]
    if owners != [manifest.id.value]:
        raise ValueError("grouped comparison requires one explicit source owner")


def _grouped_fingerprint(
    root: Path,
    source: Path,
    manifest: TargetManifest,
    manifests: dict[str, TargetManifest],
) -> str:
    """Pin reviewed preflight inputs without granting build or cache reuse."""
    _validate_grouped_owner(root, source, manifest, manifests)
    digest = hashlib.sha256()
    for path in (
        root / TARGETS_ROOT / manifest.id.value / TARGET_MANIFEST_NAME,
        root / manifest.splat,
        map_path(root, manifest.id.value),
    ):
        digest.update(path.relative_to(root).as_posix().encode())
        digest.update(b"\0")
        digest.update(hashlib.sha256(path.read_bytes()).digest())
    return source_fingerprint(source, digest.hexdigest())


def _validate_grouped_source(
    root: Path,
    source: Path,
    manifest: TargetManifest,
    records: tuple[FunctionRecord, ...],
    layout: ReviewedSplatLayout | None,
    expected: dict[str, int | tuple[int, ...]],
    manifests: dict[str, TargetManifest],
) -> None:
    name = source.relative_to(root).as_posix()
    _validate_grouped_owner(root, source, manifest, manifests)
    addresses = expected.get(source_expected_key(root / manifest.source_dir, source))
    if (
        layout is None
        or not isinstance(addresses, tuple)
        or {record.address for record in records} != set(addresses)
    ):
        raise ValueError("grouped metadata differs from complete Splat membership")
    symbols = load_map(map_path(root, manifest.id.value))
    for record in records:
        boundaries = [
            row for row in layout.boundaries if row.virtual_start == record.address
        ]
        if (
            len(boundaries) != 1
            or boundaries[0].kind != "c"
            or boundaries[0].source != name
        ):
            raise ValueError("grouped implementation differs from reviewed identity")
        compiled_name = reviewed_function_name(
            root,
            manifest.id.value,
            record.address,
            layout=layout,
            manifest=manifest,
            symbols=[
                row
                for row in symbols
                if record.kind == "template" or row.name == record.spelling
            ],
        )
        if record.kind == "function" and compiled_name != record.spelling:
            raise ValueError("grouped implementation differs from reviewed identity")


def _build_preflight(
    root: Path,
    manifests: Iterable[tuple[str, TargetManifest]],
    cache: MatchStatusCache | None,
    *,
    all_manifests: dict[str, TargetManifest] | None = None,
) -> tuple[list[_Record], dict[str, list[_WorkItem]]]:
    """
    Phase 2.3.1 — separate audit discovery from comparison.

    Returns (ready_records, worklist_by_target) where:
    - ready_records contains invalid and cache-hit records (report-ready).
    - worklist_by_target groups valid cache misses by owning manifest target
      so the caller can batch-build per target.

    Ordinary sources retain cache lookup. Complete groups always take the fresh
    public route until grouped summary reuse has accepted input closure.
    """
    ready: list[_Record] = []
    worklist: dict[str, list[_WorkItem]] = {}
    checked: set[Path] = set()
    # One manifest generation for the whole pass: reloading it per grouped source
    # re-read and re-hashed every claim file, which dominated `source validate`.
    current_manifests = (
        load_target_manifests(root) if all_manifests is None else all_manifests
    )

    for target, manifest in manifests:
        source_dir = root / manifest.source_dir
        target_key: str | None = None
        try:
            layout: ReviewedSplatLayout | None = parse_splat_layout(
                root / manifest.splat, manifest.load_address
            )
            expected = expected_lift_sources(layout, source_dir)
        except (OSError, ValueError):
            layout = None
            expected = {}
        claimed: dict[int, Path] = {}
        ordinary: list[_WorkItem] = []
        for source in sorted(
            path
            for path in manifest_source_paths(root, manifest)
            if path.suffix == ".c"
        ):
            try:
                text = source.read_text(encoding="utf-8")
            except (OSError, UnicodeError) as exc:
                ready.append(_invalid_record(root, target, source, str(exc)))
                continue
            if count_function_metadata(text) > 1:
                try:
                    records = parse_function_records(text, validate_progress=False)
                except ValueError as error:
                    ready.append(_invalid_record(root, target, source, str(error)))
                    continue
                duplicates = {}
                for record in records:
                    previous = claimed.get(record.address)
                    if previous is None:
                        claimed[record.address] = source
                    else:
                        duplicates[record.address] = previous
                reason = ""
                key = ""
                try:
                    records = parse_function_records(text)
                    _validate_grouped_source(
                        root,
                        source,
                        manifest,
                        records,
                        layout,
                        expected,
                        current_manifests,
                    )
                    validate_matching_source(root, source, checked=checked)
                    if not duplicates:
                        key = _grouped_fingerprint(
                            root, source, manifest, current_manifests
                        )
                except ProcessCleanupError:
                    raise
                except (OSError, RuntimeError, ValueError) as error:
                    reason = str(error)
                source_name = source.relative_to(root).as_posix()
                for record in records:
                    previous = duplicates.get(record.address)
                    failure = (
                        f"duplicate address claim 0x{record.address:08X} (also {previous.name})"
                        if previous is not None
                        else "grouped source has duplicate member ownership"
                        if duplicates
                        else reason
                    )
                    if failure:
                        ready.append(
                            _invalid_record(
                                root, target, source, failure, record.address
                            )
                        )
                    else:
                        # Grouped receipts grant no cache or object-reuse authority.
                        worklist.setdefault(target, []).append(
                            (target, source, record.address, source_name, key, manifest)
                        )
                continue
            address = parse_source_tag(text)
            try:
                validate_matching_source(root, source, checked=checked)
            except ValueError as error:
                ready.append(_invalid_record(root, target, source, str(error), address))
                continue
            expected_key = source_expected_key(source_dir, source)
            expected_address = (
                None if expected_key is None else expected.get(expected_key)
            )
            if (
                address is None
                and expected_address is None
                and not re.match(r"^func_[0-9A-Fa-f]{8}$", source.stem)
            ):
                continue  # support/helper translation unit, not a lift
            if address is None:
                ready.append(
                    _invalid_record(
                        root,
                        target,
                        source,
                        "missing required metadata (@source)",
                    )
                )
                continue
            if expected_address is not None and address != expected_address:
                ready.append(
                    _invalid_record(
                        root,
                        target,
                        source,
                        "source address disagrees with Splat boundary "
                        + ", ".join(
                            f"0x{value:08X}"
                            for value in (
                                expected_address
                                if isinstance(expected_address, tuple)
                                else (expected_address,)
                            )
                        ),
                        address,
                    )
                )
                continue
            if parse_behavior_tag(text) is None:
                ready.append(
                    _invalid_record(
                        root,
                        target,
                        source,
                        "missing required metadata (@behavior)",
                        address,
                    )
                )
                continue
            previous = claimed.get(address)
            if previous is not None:
                ready.append(
                    _invalid_record(
                        root,
                        target,
                        source,
                        f"duplicate address claim 0x{address:08X} (also {previous.name})",
                        address,
                    )
                )
                continue
            claimed[address] = source
            source_name = source.relative_to(root).as_posix()
            if cache is not None and target_key is None:
                target_key = target_fingerprint(root, manifest)
            ordinary.append((target, source, address, source_name, "", manifest))

        if cache is not None and ordinary:
            cache.prefetch([item[1] for item in ordinary])
        members = {(item[3], item[2]) for item in ordinary}
        receipts = cache.observations(target, members) if cache and members else {}
        for item in ordinary:
            _, source, address, source_name, _, _ = item
            key = cache.fingerprint(source, target_key) if cache is not None else ""
            stored, record = receipts.get((source_name, address), (None, None))
            hit = bool(key and key == stored and record is not None)
            if hit:
                ready.append(record)
            else:
                worklist.setdefault(target, []).append(
                    (target, source, address, source_name, key, manifest)
                )
            if work := profiling.active:
                work.add("status_hits" if hit else "status_misses")

    return ready, worklist


def _request_for_source(
    root: Path, source: Path, address: int, manifest: TargetManifest, *, bindings=None
) -> AsmDiffRequest:
    return AsmDiffRequest(
        source_path=source,
        address=address,
        binary_path=root / manifest.binary,
        load_address=manifest.load_address,
        output_root=root / OUT_ROOT / "matching",
        canonical_bindings=bindings,
        section_placements=manifest.section_placements.get(address, ()),
        manifests={manifest.id.value: manifest},
        diagnostics=True,
    )


def _run_grouped_misses(
    root: Path, items: list[_WorkItem], diff_runner: DiffRunner
) -> list[_Record]:
    from harness.match.asm_diff import run_asm_diff_one
    from harness.match.grouped import compare_selected_members

    units: dict[Path, list[_WorkItem]] = {}
    for item in items:
        units.setdefault(item[1], []).append(item)
    records = {}
    for source, unit in units.items():
        target, _, _, source_name, key, queued_manifest = unit[0]
        try:
            generation = load_manifest_generation(root)
            manifests = generation.manifests
            current = manifests.get(target)
            if (
                current != queued_manifest
                or _grouped_fingerprint(root, source, current, manifests) != key
            ):
                raise ValueError("grouped reviewed inputs changed after preflight")
            attached = parse_function_records(source.read_text(encoding="utf-8"))
            layout = parse_splat_layout(root / current.splat, current.load_address)
            expected = expected_lift_sources(layout, root / current.source_dir)
            _validate_grouped_source(
                root, source, current, attached, layout, expected, manifests
            )
            addresses = [item[2] for item in unit]
            if (
                len(attached) < 2
                or len(attached) != len(unit)
                or {row.address for row in attached} != set(addresses)
                or any(item[0] != target or item[3:] != unit[0][3:] for item in unit)
            ):
                raise ValueError("grouped worklist omits or changes an attached member")
            requests = [
                _request_for_source(root, source, address, current)
                for address in addresses
            ]
            if diff_runner is run_asm_diff_one:
                results = compare_selected_members(
                    requests, layout=repo_layout(root), generation=generation
                )
            else:
                results = {
                    request.address: diff_runner(request) for request in requests
                }
            if set(results) != set(addresses):
                raise ValueError("grouped comparison omitted a member")
            manifests = load_target_manifests(root)
            if (
                _grouped_fingerprint(root, source, current, manifests) != key
                or manifests.get(target) != queued_manifest
            ):
                raise ValueError("grouped reviewed inputs changed during comparison")
            for address in addresses:
                records[source, address] = _batch_result(
                    root, target, source, address, source_name, results[address]
                )
        except ProcessCleanupError:
            raise
        except (OSError, RuntimeError, ValueError) as error:
            for item in unit:
                records[source, item[2]] = _invalid_record(
                    root, target, source, _failure_detail(error), item[2]
                )
    if not units:
        return []
    drift = {}
    manifests = load_target_manifests(root)
    for source, unit in units.items():
        target, _, _, _, key, queued_manifest = unit[0]
        try:
            if (
                _grouped_fingerprint(root, source, queued_manifest, manifests) != key
                or manifests.get(target) != queued_manifest
            ):
                raise ValueError("grouped reviewed inputs changed during comparison")
        except ProcessCleanupError:
            raise
        except (OSError, RuntimeError, ValueError) as error:
            drift[source] = _failure_detail(error)
    return [
        _invalid_record(root, target, source, drift[source], address)
        if source in drift
        else records[source, address]
        for target, source, address, _, _, _ in items
    ]


def _compare_produced(root, repo, manifests, produced, entry):
    item, request, resolved = entry
    target, source, address, source_name, _, _ = item
    try:
        proof = produced[source]
        proof.verify(root, source, resolved["object_path"])
        result = _asm_diff_compare(repo, request, resolved, manifests=manifests)
        proof.verify(root, source, resolved["object_path"])
    except ProcessCleanupError:
        raise
    except (FileNotFoundError, RuntimeError, ValueError) as exc:
        return _invalid_record(root, target, source, _failure_detail(exc), address)
    return _batch_result(root, target, source, address, source_name, result)


def _build_batches(worklist, *, combine):
    batch = {}
    paths = set()
    for target, items in worklist.items():
        sources = {item[1] for item in items}
        if batch and (
            not combine or paths & sources or len(paths) + len(sources) > 128
        ):
            yield batch
            batch, paths = {}, set()
        batch[target] = items
        paths.update(sources)
    if batch:
        yield batch


def _run_batch_misses(
    root: Path,
    worklist: dict[str, list[_WorkItem]],
    diff_runner: DiffRunner,
    cache: MatchStatusCache | None,
) -> list[_Record]:
    """
    Batch disjoint ordinary misses and keep comparisons target-local.

    Ordinary misses compile freshly and compare once, with per-source
    fallback after failure. Groups use fresh complete-group comparison for every
    selected member, without object or summary reuse.
    """
    from harness.match.asm_diff import run_asm_diff_one

    records: list[_Record] = []
    ordinary = {}
    for target, items in worklist.items():
        counts = Counter(item[1] for item in items)
        grouped_sources = {source for source, count in counts.items() if count > 1}
        for source in counts:
            if source in grouped_sources:
                continue
            try:
                if count_function_metadata(source.read_text(encoding="utf-8")) > 1:
                    grouped_sources.add(source)
            except (OSError, UnicodeError):
                grouped_sources.add(source)
        grouped = [item for item in items if item[1] in grouped_sources]
        records.extend(_run_grouped_misses(root, grouped, diff_runner))
        items = [item for item in items if item[1] not in grouped_sources]
        if items:
            ordinary[target] = items

    for batch in _build_batches(ordinary, combine=diff_runner is run_asm_diff_one):
        records.extend(_compare_batch(root, batch, diff_runner, cache))
    return records


def _compare_batch(root, batch, diff_runner, cache):
    records = []
    repo = repo_layout(root)
    sources = [item[1] for items in batch.values() for item in items]
    jobs = min(9, cpu_capacity(), len(sources))
    try:
        produced = compile_sources(root, sources)
    except ProcessCleanupError:
        raise
    except (OSError, RuntimeError, ValueError):
        produced = {}
    try:
        manifests = load_target_manifests(root)
    except ProcessCleanupError:
        raise
    except (OSError, RuntimeError, ValueError) as error:
        return [
            _invalid_record(
                root,
                target,
                source,
                f"target metadata unavailable after build: {error}",
                address,
            )
            for items in batch.values()
            for target, source, address, _, _, _ in items
        ]
    for target, items in batch.items():
        current_manifest = manifests.get(target)
        current_items = []
        for item in items:
            _, source, address, _, _, queued_manifest = item
            if current_manifest is None or current_manifest != queued_manifest:
                records.append(
                    _invalid_record(
                        root,
                        target,
                        source,
                        "target metadata changed during build; rerun the audit",
                        address,
                    )
                )
            else:
                current_items.append(item)
        items = current_items
        if not items:
            continue

        # Attribute compiler failures before comparing freshly produced objects.
        resolved_items: list[tuple[_WorkItem, AsmDiffRequest, dict[str, Any]]] = []
        stale_items: list[_WorkItem] = []
        bindings = None
        for item in items:
            _, source, address, _, _, _manifest = item
            try:
                if bindings is None:
                    bindings = load_target_bindings(
                        root, current_manifest, manifests=manifests
                    )
                request = _request_for_source(
                    root, source, address, current_manifest, bindings=bindings
                )
                resolved = _asm_diff_resolve(repo, request, manifests=manifests)
                obj = resolved["object_path"]
                if source not in produced or not obj.is_file():
                    stale_items.append(item)
                    continue
                resolved_items.append((item, request, resolved))
            except ProcessCleanupError:
                raise
            except (FileNotFoundError, RuntimeError, ValueError):
                stale_items.append(item)

        # A batch request that did not refresh an object needs the existing
        # per-source path for a trustworthy diagnosis.
        pending = []
        for item in stale_items:
            _, source, address, source_name, key, _manifest = item
            request = _request_for_source(root, source, address, current_manifest)
            try:
                result = diff_runner(request)
            except ProcessCleanupError:
                raise
            except (FileNotFoundError, RuntimeError, ValueError) as exc:
                records.append(
                    _invalid_record(root, target, source, _failure_detail(exc), address)
                )
                continue
            record = _batch_result(root, target, source, address, source_name, result)
            if key:
                pending.append((item, record))
            records.append(record)

        def compare(entry):
            return _compare_produced(root, repo, manifests, produced, entry)

        with ThreadPoolExecutor(max_workers=jobs) as pool:
            for (item, _, _), record in zip(
                resolved_items, pool.map(compare, resolved_items), strict=True
            ):
                if item[4] and record["status"] != "invalid":
                    pending.append((item, record))
                records.append(record)

        if cache is not None and pending:
            current_key = target_fingerprint(root, current_manifest)
            updates = [
                (item, record)
                for item, record in pending
                if cache.fingerprint(item[1], current_key) == item[4]
            ]
            cache.validate()
            cache.put_many(
                target,
                ((item[3], item[2], item[4], record) for item, record in updates),
            )
            cache.validate()

    return records
