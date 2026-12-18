"""Atomically build target records and groups using domain-owned byte/tag parsing."""

from __future__ import annotations

from pathlib import Path

from harness.domain.functions import select_lift_metadata
from harness.repository.reverse_index import create_temporary_index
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
from ..domain.repository_layout import load_repository_layout
from ..domain.mips import data_references, trivial_kind
from ..domain.psx import payload_for
from ..domain.sources import reviewed_function_name
from ..domain.symbols import load_map, load_target_symbols, map_path
from ..domain.tags import lift_lifecycle
from .symbols import insert_symbols
from .index import SCHEMA_VERSION, index_path
from .index_groups import insert_duplicate_groups, insert_unconfirmed_candidates
from .index_snapshot import snapshot_for
from .project import prepare_target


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
    records = []
    for target, manifest in sorted(manifests.items()):
        binary = root / manifest.binary
        records.append(
            (
                target,
                manifest,
                binary,
                *snapshot_for(
                    root,
                    target,
                    binary,
                    manifest=manifest,
                    manifests=manifests,
                    layout=repository.splats[target],
                    files=repository.files,
                ),
            )
        )
    output = index_path(root)
    index, temporary_path = create_temporary_index(output, root=root)
    try:
        try:
            index.set_metadata("schema", SCHEMA_VERSION)
            insert_shared_scalar_types(index, root, files=repository.files)
            for target, manifest, binary, path, snapshot in records:
                target_spec = prepare_target(
                    root,
                    target,
                    manifest=manifest,
                    manifests=manifests,
                    layout=repository.splats[target],
                    files=repository.files,
                )
                symbols = load_target_symbols(
                    root,
                    target,
                    psyq_space=manifest.psyq_space,
                    read_file=repository.files.read_optional,
                    manifests=manifests,
                )
                local_symbols = load_map(
                    map_path(root, target), read_file=repository.files.read
                )
                source_addresses = index_source_paths(
                    target_spec.source_paths, read_source=repository.files.text
                )
                _insert_target(
                    index,
                    root,
                    target,
                    manifest,
                    binary,
                    path,
                    snapshot,
                    repository,
                )
                _insert_function_candidates(
                    index,
                    root,
                    target,
                    manifest,
                    target_spec,
                    binary,
                    repository,
                    symbols,
                    source_addresses,
                )
                insert_authored_types(
                    index, root, target, manifest, files=repository.files
                )
                insert_symbols(
                    index,
                    root,
                    target,
                    manifest,
                    layout=repository.splats[target],
                    symbols=symbols,
                )
                _insert_functions(
                    index,
                    root,
                    target,
                    manifest,
                    target_spec,
                    binary,
                    snapshot,
                    repository,
                    symbols,
                    local_symbols,
                    source_addresses,
                )
                insert_source_usages(
                    index, root, target, manifest, files=repository.files
                )
                _insert_data_references(
                    index,
                    root,
                    target,
                    manifest,
                    binary,
                    snapshot,
                    repository,
                    symbols,
                )
                _insert_calls(index, target, snapshot)
                infer_type_candidates(index, target)
            for target, manifest, *_unused in records:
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
            index.commit()
        finally:
            index.close()
        _validate_candidate(temporary_path, set(manifests), repository=repository)
        temporary_path.replace(output)
    except BaseException:
        temporary_path.unlink(missing_ok=True)
        raise
    return output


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


def _insert_function_candidates(
    index,
    root: Path,
    target: str,
    manifest,
    target_spec,
    binary: Path,
    repository,
    target_symbols,
    source_addresses,
) -> None:
    layout = repository.splats[target]
    payload = payload_for(
        repository.files.read(binary),
        manifest.load_address,
        binary_name=manifest.binary,
    )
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
    except Exception:
        return None


def _insert_functions(
    index,
    root: Path,
    target: str,
    manifest,
    target_spec,
    binary: Path,
    snapshot,
    repository,
    symbols,
    local_symbols,
    claimed_by_address,
) -> None:
    binary_bytes = repository.files.read(binary)
    payload = payload_for(
        binary_bytes, manifest.load_address, binary_name=manifest.binary
    )
    layout = repository.splats[target]
    reviewed_identity = layout.reviewed_range_identity(payload, binary=binary_bytes)
    claimed_paths = target_spec.source_paths
    data_addresses = [
        symbol.address for symbol in symbols if symbol.canonical_name.startswith("D_")
    ]
    functions = []
    for function in snapshot.functions:
        identity = reviewed_identity.get(function.address)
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
                "trivial_kind": trivial_kind(
                    binary_bytes[
                        payload.binary_offset
                        + function.address
                        - payload.load_address : payload.binary_offset
                        + function.address
                        - payload.load_address
                        + function.analyzer_size
                    ]
                ),
                "contains_data": int(
                    any(
                        function.address
                        <= address
                        < function.address + function.analyzer_size
                        for address in data_addresses
                    )
                ),
            }
        )
    index.insert_functions(functions)


def _insert_data_references(
    index,
    root: Path,
    target: str,
    manifest,
    binary: Path,
    snapshot,
    repository,
    symbols,
) -> None:
    binary_bytes = repository.files.read(binary)
    payload = payload_for(
        binary_bytes, manifest.load_address, binary_name=manifest.binary
    )
    symbol_by_address = {symbol.address: symbol.canonical_name for symbol in symbols}
    references = []
    for function in snapshot.functions:
        function_bytes = binary_bytes[
            payload.binary_offset
            + function.address
            - payload.load_address : payload.binary_offset
            + function.address
            - payload.load_address
            + function.analyzer_size
        ]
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


__all__ = ["rebuild"]
