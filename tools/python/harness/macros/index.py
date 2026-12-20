"""Deterministic target-qualified indexing for existing C macros and templates."""

from __future__ import annotations

import hashlib
import json
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path
from typing import Any

from harness.common.paths import format_relative_path
from harness.domain.claims import manifest_header_paths, manifest_source_paths
from harness.domain.includes import IncludeResolution, local_include_files
from harness.domain.functions import parse_function_records
from harness.domain.tags import count_function_metadata
from harness.common.io import file_sha256
from harness.macros.facts import parse_macro_definitions, parse_macro_uses


@dataclass(frozen=True)
class MacroInput(HarnessRecord):
    """One owned macro registry input and its provenance."""

    path: Path
    owner: str
    provenance: str
    generated_psyq: bool = False


def macro_inputs(
    root: Path,
    target: str,
    manifest: Any,
    *,
    source_paths: tuple[Path, ...] | None = None,
    header_paths: tuple[Path, ...] | None = None,
    read_source=None,
    validate_paths: bool = True,
    resolution: IncludeResolution | None = None,
) -> list[MacroInput]:
    """Follow local includes from this target’s claimed sources and headers."""

    headers = (
        manifest_header_paths(root, manifest) if header_paths is None else header_paths
    )
    rows = [MacroInput(path, target, "header_claim") for path in headers]
    if manifest.has_explicit_sources:
        sources = (
            manifest_source_paths(root, manifest)
            if source_paths is None
            else source_paths
        )
        for path in sources:
            rows.append(
                MacroInput(
                    path,
                    target,
                    "source_claim",
                    bool(manifest.psyq_source)
                    and format_relative_path(root, path) == manifest.psyq_source,
                )
            )
    shared_headers = local_include_files(
        root,
        [row.path for row in rows if row.path.suffix in {".c", ".h", ".inc"}],
        include_angle=True,
        read_source=read_source,
        strict=True,
        resolution=resolution,
    )
    rows.extend(
        MacroInput(path, "__shared__", "sanctioned_helper")
        for path in shared_headers
        if path.suffix in {".inc", ".h"}
    )
    unique = {
        (row.owner, row.path): row
        for row in rows
        if row.path.suffix in {".c", ".h", ".inc"}
    }
    missing = (
        sorted(
            format_relative_path(root, row.path)
            for row in unique.values()
            if not row.path.is_file()
        )
        if validate_paths
        else []
    )
    if missing:
        raise ValueError(f"missing claimed macro inputs for {target}: {missing}")
    return sorted(
        unique.values(),
        key=lambda row: (row.owner, format_relative_path(root, row.path)),
    )


def macro_input_rows(
    root: Path,
    target: str,
    manifest: Any,
    *,
    digest_file=file_sha256,
    source_paths: tuple[Path, ...] | None = None,
    header_paths: tuple[Path, ...] | None = None,
    validate_paths: bool = True,
    inputs: tuple[MacroInput, ...] | None = None,
) -> list[tuple[str, str, str, str]]:
    """Return deterministic input fingerprints for one target."""

    return sorted(
        (
            format_relative_path(root, row.path),
            digest_file(row.path),
            row.provenance,
            row.owner,
        )
        for row in (
            macro_inputs(
                root,
                target,
                manifest,
                source_paths=source_paths,
                header_paths=header_paths,
                validate_paths=validate_paths,
            )
            if inputs is None
            else inputs
        )
    )


def macro_input_digest(inputs: list[tuple[str, str, str, str]]) -> str:
    payload = "\n".join("\0".join(row) for row in inputs).encode()
    return hashlib.sha256(payload).hexdigest()


def _definition_id(owner: str, source_path: str, line: int, name: str) -> str:
    return f"{owner}:{source_path}:{line}:{name}"


def _definition_row(
    source_path: str,
    row: MacroInput,
    definition: Any,
    source_sha256: str,
) -> dict:
    definition_id = _definition_id(
        row.owner, source_path, definition.source_line, definition.name
    )
    generated = row.generated_psyq or definition.generated
    restrictions = list(definition.restrictions)
    if row.generated_psyq and "generator_owned" not in restrictions:
        restrictions.append("generator_owned")
    candidate_status = "noncandidate" if generated else "existing"
    return dict(
        id=definition_id,
        owner_target=row.owner,
        name=definition.name,
        source_path=source_path,
        source_line=definition.source_line,
        parameters=json.dumps(definition.parameters),
        body=definition.body,
        conditional_context=json.dumps(definition.conditions),
        classification=definition.classification,
        provenance=row.provenance,
        restrictions=json.dumps(restrictions),
        generated=int(generated),
        candidate_status=candidate_status,
        source_sha256=source_sha256,
        diagnostic=definition.diagnostic,
    )


def _template_row(
    definition_id: str,
    owner: str,
    source_path: str,
    name: str,
    source_sha256: str,
) -> dict:
    return dict(
        definition_id=definition_id,
        owner_target=owner,
        source_path=source_path,
        name=name,
        template_kind=(
            "body_emitting_header"
            if Path(source_path).suffix == ".h"
            else "body_emitting_inc"
        ),
        wrapper_contract="target_local_wrapper_required",
        source_sha256=source_sha256,
    )


def insert_macro_registry(
    repository,
    root: Path,
    target: str,
    manifest: Any,
    *,
    files=None,
    inputs: tuple[MacroInput, ...] | None = None,
) -> None:
    """Populate definitions, templates, uses, and fingerprints for one target."""

    inputs = macro_inputs(root, target, manifest) if inputs is None else inputs
    texts = {}
    functions_by_source = {}
    for source, address, identity in repository.macro_functions_by_source(target):
        functions_by_source.setdefault(root / source, []).append((identity, address))
    metadata = {}
    fingerprints, definition_rows, templates, uses = [], [], [], []
    definitions: dict[str, list[str]] = {}
    definition_names: set[str] = set()
    for row in inputs:
        source_path = format_relative_path(root, row.path)
        if files is None:
            data = row.path.read_bytes()
            digest = hashlib.sha256(data).hexdigest()
            text = (
                data.decode("utf-8", errors="replace")
                .replace("\r\n", "\n")
                .replace("\r", "\n")
            )
        else:
            digest = files.digest(row.path)
            text = files.text(row.path, errors="replace")
        texts[row.path] = text
        fingerprints.append(
            dict(
                target_id=target,
                source_path=source_path,
                sha256=digest,
                input_kind=row.provenance,
                owner_target=row.owner,
            )
        )
        for definition in parse_macro_definitions(text, source=row.path):
            record = _definition_row(source_path, row, definition, digest)
            definition_rows.append(record)
            definition_id = record["id"]
            metadata[definition_id] = (
                row.generated_psyq or definition.generated,
                definition.restrictions,
            )
            if definition.classification == "body_emitting_template":
                templates.append(
                    _template_row(
                        definition_id,
                        row.owner,
                        source_path,
                        definition.name,
                        record["source_sha256"],
                    )
                )
            definitions.setdefault(definition.name, []).append(definition_id)
            definitions[definition.name] = sorted(set(definitions[definition.name]))
            definition_names.add(definition.name)
    for row in inputs:
        text = texts[row.path]
        source_path = format_relative_path(root, row.path)
        functions = functions_by_source.get(row.path, ())
        is_source = (
            row.owner == target
            and row.provenance == "source_claim"
            and not row.generated_psyq
        )
        records = (
            parse_function_records(text, validate_progress=False)
            if is_source and count_function_metadata(text) > 1
            else ()
        )
        functions_by_address = {function[1]: function[0] for function in functions}
        function_id = functions[0][0] if is_source and len(functions) == 1 else None
        line_offsets = [0]
        if records:
            for line in text.splitlines(keepends=True):
                line_offsets.append(line_offsets[-1] + len(line))
        for use in parse_macro_uses(text, definition_names):
            use_function = function_id
            if records:
                offset = line_offsets[use.source_line - 1] + use.source_column - 1
                use_function = (
                    next(
                        (
                            functions_by_address.get(record.address)
                            for record in records
                            if record.implementation_start
                            <= offset
                            < record.implementation_end
                        ),
                        None,
                    )
                    if row.owner == target
                    and row.provenance == "source_claim"
                    and not row.generated_psyq
                    else None
                )
            for definition_id in definitions[use.name]:
                owned, constraints = metadata[definition_id]
                generated = row.generated_psyq or use.generated or owned
                restrictions = list(constraints)
                if generated and "generator_owned" not in restrictions:
                    restrictions.append("generator_owned")
                uses.append(
                    dict(
                        target_id=target,
                        definition_id=definition_id,
                        name=use.name,
                        source_path=source_path,
                        source_line=use.source_line,
                        source_column=use.source_column,
                        arguments=use.arguments,
                        conditional_context=json.dumps(use.conditions),
                        use_context=use.context,
                        function_id=use_function,
                        generated=int(generated),
                        candidate_status="noncandidate" if generated else "existing",
                        restrictions=json.dumps(restrictions),
                    )
                )
    repository.insert_macro_rows(
        fingerprints=fingerprints,
        definitions=definition_rows,
        templates=templates,
        uses=uses,
    )


__all__ = [
    "insert_macro_registry",
    "macro_input_digest",
    "macro_input_rows",
    "macro_inputs",
]
