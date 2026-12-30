"""Atomically build target records and groups using domain-owned byte/tag parsing."""

from __future__ import annotations

from bisect import bisect_left
from pathlib import Path

from harness.domain.functions import select_lift_metadata
from harness.repository.reverse_index import (
    ReverseIndexRepository,
    create_temporary_index,
)
from harness.repository.validation import validate_candidate_index

from harness.macros.index import (
    insert_macro_registry,
    macro_input_digest,
)
from harness.types.inference import infer_type_candidates
from harness.types.index import insert_authored_types
from harness.types.index import insert_shared_scalar_types
from harness.types.inputs import type_input_digest
from harness.types.usages import insert_source_usages

from ..domain.claims import index_source_paths
from ..domain.repository_layout import RepositoryLayout, load_repository_layout
from ..domain.mips import data_references, trivial_kind
from ..domain.psx import payload_for
from ..domain.sources import CompiledSymbolError, reviewed_function_name
from ..domain.symbols import load_map, load_target_symbols, map_path
from ..domain.tags import lift_lifecycle
from .symbols import insert_symbols
from .index import SCHEMA_VERSION, index_path
from .index_groups import insert_duplicate_groups, insert_unconfirmed_candidates
from .index_snapshot import snapshot_for


def _validate_candidate(
    path: Path, expected_targets: set[str], *, repository=None
) -> None:
    """Reject an incomplete or corrupt candidate before atomic publication."""
    validate_candidate_index(
        path,
        expected_targets,
        root=None if repository is None else repository.files.root,
        layout_repository=repository,
    )


def rebuild(root: Path) -> Path:
    """Rebuild the index atomically; retain the previous complete file on error."""

    root = root.resolve()
    repository = load_repository_layout(root)
    manifests = repository.manifests
    targets = sorted(manifests)
    output = index_path(root)
    index, temporary_path = create_temporary_index(output, root=root)
    try:
        try:
            index.set_metadata("schema", SCHEMA_VERSION)
            insert_shared_scalar_types(index, root, files=repository.files)
            for target in targets:
                TargetIndexBuilder(repository, target).populate(index)
            for target in targets:
                manifest = manifests[target]
                insert_macro_registry(
                    index,
                    root,
                    target,
                    manifest,
                    files=repository.files,
                    inputs=repository.macro_sources[target],
                )
            insert_duplicate_groups(index)
            insert_unconfirmed_candidates(index)
            _resolve_cross_target_calls(index, root, manifests)
            index.commit()
        finally:
            index.close()
        _validate_candidate(temporary_path, set(manifests), repository=repository)
        from harness.repository.central import publish_analysis

        publish_analysis(root, temporary_path)
        temporary_path.unlink()
    except BaseException:
        temporary_path.unlink(missing_ok=True)
        raise
    return output


class TargetIndexBuilder:
    """One target's validated snapshot, payload and symbol projections."""

    def __init__(self, repository: RepositoryLayout, target: str) -> None:
        self.repository = repository
        self.target = target
        self.root = repository.files.root
        self.manifest = repository.manifests[target]
        self.layout = repository.splats[target]
        self.binary = self.root / self.manifest.binary
        self.path, self.snapshot, self.project = snapshot_for(
            self.root,
            target,
            self.binary,
            manifest=self.manifest,
            manifests=repository.manifests,
            layout=self.layout,
            files=repository.files,
        )
        self.content = repository.files.read(self.binary)
        self.payload = payload_for(
            self.content, self.manifest.load_address, binary_name=self.manifest.binary
        )
        self.symbols = load_target_symbols(
            self.root,
            target,
            psyq_space=self.manifest.psyq_space,
            read_file=repository.files.read_optional,
            manifests=repository.manifests,
        )
        self.claims = index_source_paths(
            self.project.source_paths, read_source=repository.files.text
        )

    def insert_target(self, index: ReverseIndexRepository) -> None:
        _insert_target(
            index,
            self.root,
            self.target,
            self.manifest,
            self.binary,
            self.path,
            self.snapshot,
            self.repository,
        )

    def populate_naming(self, index: ReverseIndexRepository) -> None:
        self.insert_target(index)
        _insert_functions(index, self)
        _insert_data_references(index, self)
        _insert_calls(index, self.target, self.snapshot)

    def populate(self, index: ReverseIndexRepository) -> None:
        files = self.repository.files
        self.insert_target(index)
        _insert_function_candidates(index, self)
        insert_authored_types(index, self.root, self.target, self.manifest, files=files)
        insert_symbols(
            index,
            self.root,
            self.target,
            self.manifest,
            layout=self.layout,
            symbols=self.symbols,
        )
        _insert_functions(index, self)
        insert_source_usages(index, self.root, self.target, self.manifest, files=files)
        _insert_data_references(index, self)
        _insert_calls(index, self.target, self.snapshot)
        infer_type_candidates(index, self.target)

    def function_bytes(self, function) -> bytes:
        start = (
            self.payload.binary_offset + function.address - self.payload.load_address
        )
        return self.content[start : start + function.analyzer_size]


def _insert_target(
    index,
    root: Path,
    target: str,
    manifest,
    binary: Path,
    snapshot_path: Path,
    snapshot,
    repository,
) -> None:
    inputs = list(repository.type_input_rows[target])
    index.insert_target(
        target=target,
        binary=manifest.binary,
        binary_sha256=repository.files.digest(binary),
        load_address=manifest.load_address,
        engine=snapshot.engine["name"],
        engine_version=snapshot.engine.get("version", ""),
        snapshot=snapshot_path.relative_to(root).as_posix(),
        snapshot_sha256=repository.files.digest(snapshot_path),
    )
    index.set_metadata(f"type_inputs:{target}", type_input_digest(inputs))
    for source_path, digest, kind in inputs:
        index.insert_type_input_fingerprint(target, source_path, digest, kind)
    index.insert_selected_map_fingerprints(
        (target, path, digest) for path, digest in repository.selected_map_rows[target]
    )
    index.insert_source_fingerprints(
        (target, path, digest) for path, digest in repository.source_input_rows[target]
    )
    macro_inputs = list(repository.macro_input_rows[target])
    index.set_metadata(f"macro_inputs:{target}", macro_input_digest(macro_inputs))


def _insert_function_candidates(index, build: TargetIndexBuilder) -> None:
    target, manifest = build.target, build.manifest
    layout, payload = build.layout, build.payload
    target_symbols, source_addresses = build.symbols, build.claims
    candidates = []
    for boundary in layout.boundaries:
        if not boundary.is_function:
            continue
        candidates.append(
            {
                "target_id": target,
                "address": boundary.virtual_start,
                "end": boundary.virtual_end,
                "name": boundary.function_name,
                "provenance": "reviewed_range",
                "confidence": "high",
                "payload_contained": int(
                    manifest.load_address <= boundary.virtual_start
                    and boundary.virtual_end is not None
                    and boundary.virtual_end <= payload.payload_end
                ),
            }
        )
    for symbol in target_symbols:
        if (
            not symbol.canonical_name.startswith("func_")
            and symbol.address not in source_addresses
        ):
            continue
        candidates.append(
            {
                "target_id": target,
                "address": symbol.address,
                "end": None,
                "name": symbol.canonical_name,
                "provenance": "mapped_entry",
                "confidence": "low",
                "payload_contained": int(
                    manifest.load_address <= symbol.address < payload.payload_end
                ),
            }
        )
    index.insert_function_candidates(candidates)


def _compiled_symbol(
    root: Path, target: str, address: int, layout, manifest=None, symbols=None
) -> str | None:
    """Return reviewed map/Splat identity or None; never infer an analyzer name."""
    try:
        return reviewed_function_name(
            root, target, address, layout=layout, manifest=manifest, symbols=symbols
        )
    except CompiledSymbolError:
        return None


def _insert_functions(index, build: TargetIndexBuilder) -> None:
    root, target, manifest = build.root, build.target, build.manifest
    repository, layout, snapshot = build.repository, build.layout, build.snapshot
    local_symbols = load_map(map_path(root, target), read_file=repository.files.read)
    reviewed_identity = layout.reviewed_range_identity(
        build.payload, binary=build.content
    )
    claimed_paths, claimed_by_address = build.project.source_paths, build.claims
    data_addresses = sorted(
        symbol.address
        for symbol in build.symbols
        if symbol.canonical_name.startswith("D_")
    )
    from .relocations import fingerprint

    functions = []
    relocations = []
    for function in snapshot.functions:
        identity = reviewed_identity.get(function.address)
        if identity and not (function.address % 4 or identity[1] % 4):
            offset = (
                build.payload.binary_offset
                + function.address
                - build.payload.load_address
            )
            normalized, shape = fingerprint(
                build.content[offset : offset + identity[1]], function.address
            )
            relocations.append(
                dict(function_id=function.id, normalized=normalized, shape=shape)
            )
        source = (
            claimed_by_address.get(function.address)
            if claimed_paths
            else function.source
        )
        lifecycle_text = None
        if source is not None:
            source_path = Path(source)
            lifecycle_text = select_lift_metadata(
                repository.files.text(source_path, errors="replace"),
                function.address,
            )
        compiled_symbol = _compiled_symbol(
            root, target, function.address, layout, manifest, local_symbols
        )
        position = bisect_left(data_addresses, function.address)
        functions.append(
            {
                "id": function.id,
                "target_id": target,
                "address": function.address,
                "size": function.analyzer_size,
                "name": function.analyzer_name,
                "compiled_symbol": compiled_symbol,
                "analyzer_sha256": function.exact_sha256,
                "reviewed_sha256": identity[0] if identity else None,
                "reviewed_size": identity[1] if identity else None,
                "reviewed": int(identity is not None),
                "lifted": int(source is not None),
                "source": source.as_posix() if isinstance(source, Path) else source,
                "lift_status": lift_lifecycle(lifecycle_text),
                "instruction_count": (
                    (identity[1] if identity else function.analyzer_size) + 3
                )
                // 4,
                "basic_blocks": function.basic_blocks,
                "cfg_edges": function.edges,
                "cyclomatic_complexity": function.cyclomatic_complexity,
                "loops": function.loops,
                "stack_frame": function.stack_frame,
                "local_count": function.local_count,
                "argument_count": function.argument_count,
                "trivial_kind": trivial_kind(build.function_bytes(function)),
                "contains_data": int(
                    position < len(data_addresses)
                    and data_addresses[position]
                    < function.address + function.analyzer_size
                ),
            }
        )
    index.insert_functions(functions)
    index.insert_relocations(relocations)


def _insert_data_references(index, build: TargetIndexBuilder) -> None:
    target, snapshot = build.target, build.snapshot
    symbol_by_address = {
        symbol.address: symbol.canonical_name for symbol in build.symbols
    }
    references = []
    for function in snapshot.functions:
        function_bytes = build.function_bytes(function)
        for source_offset, address, access_kind, opcode in data_references(
            function_bytes
        ):
            references.append(
                (
                    target,
                    function.id,
                    function.address + source_offset,
                    address,
                    symbol_by_address.get(address),
                    access_kind,
                    opcode,
                )
            )
    index.insert_data_references(references)


def _insert_calls(index, target: str, snapshot) -> None:
    calls = []
    xrefs = []
    for call in snapshot.calls:
        calls.append((call.caller, call.callee, call.callsite))
        xrefs.append(
            (
                target,
                call.callsite,
                int(call.callee.rsplit("@", 1)[1], 16),
                "call",
            )
        )
    unresolved = []
    for unresolved_call in snapshot.unresolved_calls:
        unresolved.append(
            (
                unresolved_call.caller,
                unresolved_call.target_address,
                unresolved_call.callsite,
                unresolved_call.kind,
            )
        )
        xrefs.append(
            (
                target,
                unresolved_call.callsite,
                unresolved_call.target_address,
                unresolved_call.kind,
            )
        )
    index.insert_calls(calls)
    index.insert_unresolved_calls(unresolved)
    index.insert_xrefs_ignore(xrefs)


def _resolve_cross_target_calls(index, root: Path, manifests) -> None:
    from harness.domain.layout import parse_splat_text
    from harness.familiars.cross_target import CallFacts, resolve_and_dispose

    records = index.unresolved_call_records()
    if not records:
        return
    ranges: dict[str, tuple[int, int]] = {}
    starts: dict[str, set[int]] = {}
    spans: dict[str, list[tuple[int, int]]] = {}
    function_ids: dict[str, dict[int, str]] = {}
    for row in index.function_call_facts():
        target, address = row["target_id"], row["address"]
        lo, hi = ranges.get(target, (address, address))
        ranges[target] = (min(lo, address), max(hi, address))
        starts.setdefault(target, set()).add(address)
        spans.setdefault(target, []).append((address, address + (row["size"] or 0)))
        function_ids.setdefault(target, {})[address] = row["id"]
    symbol_evidence: dict[str, set[int]] = {}
    for target_id, address in index.function_symbol_evidence():
        symbol_evidence.setdefault(target_id, set()).add(address)
    layouts: dict[str, list[tuple[int, int]]] = {}

    def layout_ranges(target: str) -> list[tuple[int, int]]:
        cached = layouts.get(target)
        if cached is None:
            cached = []
            manifest = manifests.get(target)
            if manifest is not None:
                splat = root / manifest.splat
                if splat.is_file():
                    layout = parse_splat_text(
                        splat.read_text(encoding="utf-8"),
                        manifest.load_address,
                        origin=manifest.splat,
                    )
                    cached = sorted(
                        (boundary.virtual_start, boundary.virtual_end)
                        for boundary in layout.boundaries
                        if boundary.is_function and boundary.virtual_end is not None
                    )
            layouts[target] = cached
        return cached

    facts = CallFacts(
        ranges=ranges,
        starts={target: frozenset(values) for target, values in starts.items()},
        spans=spans,
        function_ids=function_ids,
        symbol_evidence={
            target: frozenset(values) for target, values in symbol_evidence.items()
        },
        layout_provider=layout_ranges,
    )
    resolved, disposed = resolve_and_dispose(facts, records)
    if resolved:
        index.insert_cross_target_calls(
            [(r.caller, r.callee, r.callsite, r.basis) for r in resolved]
        )
        index.delete_resolved_unresolved_calls(
            [(r.caller, r.target_address, r.callsite, r.kind) for r in resolved]
        )
    if disposed:
        index.apply_call_dispositions(
            [
                (
                    d.caller,
                    d.target_address,
                    d.callsite,
                    d.kind,
                    d.disposition,
                    d.reason,
                )
                for d in disposed
            ]
        )
    remaining = index.undispositioned_unresolved_count()
    if remaining:
        raise ValueError(f"{remaining} unresolved calls lack a disposition")


__all__ = ["rebuild"]
