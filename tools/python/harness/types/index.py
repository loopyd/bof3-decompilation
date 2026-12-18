"""Target-qualified authored type indexing and provenance-rich query payloads."""

from __future__ import annotations

import ast
import re
import sqlite3
from pathlib import Path
from typing import Any

from harness.common.digests import digest
from harness.domain.c_context import collect_declaration_references, declaration_records
from harness.domain.declarations import (
    CDeclaration,
    build_declaration_occurrences,
    reconcile_declarations,
)
from harness.domain.tags import parse_declaration_kind_tag
from harness.types.inputs import authored_type_headers
from harness.types.representation import (
    resolve_field_declaration,
    resolve_identity_declaration,
)

_ASSERT_SIZE = re.compile(r"\bASSERT_SIZE\s*\(\s*([A-Za-z_]\w*)\s*,\s*([^,)]+)\)")
_ASSERT_OFFSET = re.compile(
    r"\bASSERT_OFFSET\s*\(\s*([A-Za-z_]\w*)\s*,\s*([A-Za-z_]\w*)\s*,\s*([^,)]+)\)"
)
_SCALAR_WIDTH = {
    "bool": 1,
    "s8": 1,
    "u8": 1,
    "s16": 2,
    "u16": 2,
    "s32": 4,
    "u32": 4,
    "f32": 4,
    "s64": 8,
    "u64": 8,
    "f64": 8,
}


def owned_headers(root: Path, manifest: Any) -> list[Path]:
    """Compatibility seam: explicit private owners plus shared base aliases."""

    return [
        path.resolve() for path, _provenance in authored_type_headers(root, manifest)
    ]


def _path(root: Path, path: Path) -> str:
    return path.resolve().relative_to(root.resolve()).as_posix()


def _identity(*parts: str) -> str:
    return digest({"parts": parts})


def _integer(expression: str) -> int | None:
    try:
        node = ast.parse(expression.strip(), mode="eval")
    except SyntaxError:
        return None
    allowed = (
        ast.Expression,
        ast.Constant,
        ast.UnaryOp,
        ast.BinOp,
        ast.UAdd,
        ast.USub,
        ast.Add,
        ast.Sub,
        ast.Mult,
        ast.FloorDiv,
        ast.LShift,
        ast.RShift,
        ast.BitOr,
        ast.BitAnd,
    )
    if any(not isinstance(item, allowed) for item in ast.walk(node)):
        return None
    try:
        value = eval(compile(node, "<assert-layout>", "eval"), {"__builtins__": {}}, {})
    except (ArithmeticError, TypeError):
        return None
    return value if isinstance(value, int) and value >= 0 else None


def _field_width(field: Any) -> int | None:
    base = _SCALAR_WIDTH.get(field.type_name)
    extent = _integer(field.array_extent) if field.array_extent else 1
    return base * extent if base is not None and extent is not None else None


def _insert_model(repository, root: Path, target: str, sources) -> None:
    occurrences = []
    provenance_by_origin = {}
    for path, text, provenance, records in sources:
        origin = _path(root, path)
        provenance_by_origin[origin] = provenance
        occurrences.extend(
            build_declaration_occurrences(records, origin=origin, scope=target)
        )
    try:
        entities = reconcile_declarations(occurrences)
    except ValueError as error:
        raise sqlite3.IntegrityError(str(error)) from error
    identifiers = {
        entity.key: _identity(
            target,
            entity.key.namespace,
            entity.key.name,
            entity.key.origin,
            str(entity.key.ordinal),
        )
        for entity in entities
    }
    for path, text, provenance, records in sources:
        origin = _path(root, path)
        for ordinal, record in enumerate(records):
            repository.insert_type_occurrence(
                occurrence_id=_identity(target, origin, str(ordinal)),
                target_id=target,
                source_path=origin,
                ordinal=ordinal,
                canonical=record.canonical,
                provenance=provenance,
                diagnostic=record.diagnostic,
            )
    for entity in entities:
        occurrence = entity.selected_definition or entity.representative
        provenance = provenance_by_origin[occurrence.origin]
        alias_target = identifiers.get(entity.alias_target)
        if entity.alias_target is not None and alias_target is None:
            alias_target = repository.shared_declaration_id(
                entity.alias_target.namespace, entity.alias_target.name
            )
        name = (
            entity.key.name or f"<anonymous:{entity.key.origin}:{entity.key.ordinal}>"
        )
        repository.insert_type_declaration(
            {
                "id": identifiers[entity.key],
                "target_id": target,
                "name": name,
                "kind": entity.kind,
                "tag_name": (
                    entity.key.name
                    if entity.key.namespace == "tag"
                    else (
                        entity.alias_target.name
                        if entity.alias_target is not None
                        and entity.alias_target.namespace == "tag"
                        else None
                    )
                ),
                "source_path": occurrence.origin,
                "provenance": provenance,
                "canonical": entity.canonical,
                "review_status": (
                    "diagnostic"
                    if entity.diagnostic
                    or provenance not in {"header_claim", "shared_base"}
                    else "reviewed"
                ),
                "byte_size": (
                    _SCALAR_WIDTH.get(name)
                    if entity.kind == "typedef"
                    and entity.alias_kind != "derived"
                    and not entity.diagnostic
                    else None
                ),
                "byte_alignment": None,
                "diagnostic": entity.diagnostic,
                "namespace": entity.key.namespace,
                "complete": int(entity.complete),
                "type_expression": entity.type_expression,
                "alias_target": alias_target,
                "alias_kind": entity.alias_kind,
                "definition_occurrence": (
                    _identity(
                        target,
                        entity.selected_definition.origin,
                        str(entity.selected_definition.ordinal),
                    )
                    if entity.selected_definition is not None
                    else None
                ),
            }
        )
    for entity in entities:
        declaration_id = identifiers[entity.key]
        for occurrence in entity.occurrences:
            repository.insert_type_declaration_occurrence(
                declaration_id,
                _identity(target, occurrence.origin, str(occurrence.ordinal)),
                (
                    "definition"
                    if occurrence.complete and occurrence.key.namespace == "tag"
                    else occurrence.kind
                ),
            )
        for ordinal, field in enumerate(entity.fields):
            repository.insert_type_field(
                declaration_id=declaration_id,
                target_id=target,
                ordinal=ordinal,
                name=field.name,
                type_name=field.type_name,
                byte_width=_field_width(field),
                array_extent=field.array_extent,
                qualifiers=field.qualifiers,
                provenance=provenance_by_origin[
                    (entity.selected_definition or entity.representative).origin
                ],
            )


def _apply_constraint(repository, target, source_path, type_name, field, kind, raw):
    declaration = repository.ordinary_declaration(target, type_name)
    declaration_id = None if declaration is None else declaration[0]
    representation = (
        resolve_identity_declaration(repository, declaration_id)
        if declaration is not None and declaration[1] == "typedef"
        else None
    )
    if representation is not None and repository.declaration_diagnostic(representation):
        representation = None
    resolved = _integer(raw)
    resolution = "unresolved"
    owner = None
    previous = None
    if representation is not None and resolved is not None:
        if kind == "size":
            owner = representation
            previous = repository.declaration_byte_size_row(owner)
        else:
            owner = resolve_field_declaration(repository, declaration_id)
            previous = repository.field_byte_offset_row(owner, field)
        if previous is not None:
            conflict_kind = f"assert_{kind}:{field or ''}"
            conflict = repository.conflict_exists(target, representation, conflict_kind)
            resolution = "resolved"
            if conflict or previous[0] is not None and previous[0] != resolved:
                resolution = "conflicting"
                repository.insert_type_conflict_ignore(
                    {
                        "target_id": target,
                        "subject": type_name,
                        "left_value": str(previous[0]),
                        "right_value": raw,
                        "source_path": source_path,
                        "conflict_kind": conflict_kind,
                        "declaration_id": declaration_id,
                        "namespace": "ordinary",
                        "representation_id": representation,
                    }
                )
                repository.update_conflicting_constraints(
                    target, representation, kind, field
                )
            value = resolved if resolution == "resolved" else None
            if kind == "size":
                repository.update_declaration_byte_size(value, owner, target)
            else:
                repository.update_field_byte_offset(value, owner, field, target)
    repository.insert_type_constraint_ignore(
        {
            "target_id": target,
            "type_name": type_name,
            "source_path": source_path,
            "field_name": field,
            "constraint_kind": kind,
            "value": raw,
            "expression": raw,
            "provenance": "assertion",
            "evidence_class": "representation",
            "declaration_id": declaration_id,
            "namespace": "ordinary",
            "resolution": resolution,
            "representation_id": representation,
        }
    )


def _insert_constraints(
    repository, root: Path, target: str, path: Path, text: str
) -> None:
    source_path = _path(root, path)
    for type_name, value in _ASSERT_SIZE.findall(text):
        _apply_constraint(
            repository, target, source_path, type_name, None, "size", value.strip()
        )
    for type_name, field, value in _ASSERT_OFFSET.findall(text):
        _apply_constraint(
            repository, target, source_path, type_name, field, "offset", value.strip()
        )


def _insert_reference_usages(
    repository,
    target,
    source_path,
    owner,
    expression,
    use_kind,
    provenance,
    evidence,
    skip=None,
):
    for reference in collect_declaration_references(expression):
        declaration_kind = repository.reference_declaration_kind(
            target, reference.namespace, reference.name
        )
        if declaration_kind is None:
            continue
        type_name = (
            f"{declaration_kind} {reference.name}"
            if reference.namespace == "tag"
            else reference.name
        )
        if type_name == skip:
            continue
        repository.insert_reference_type_usage_ignore(
            target,
            source_path,
            owner,
            type_name,
            use_kind,
            provenance,
            evidence,
        )


def _insert_usages(
    repository,
    root: Path,
    target: str,
    path: Path,
    text: str,
    declarations: tuple[CDeclaration, ...],
    provenance: str,
) -> None:
    source_path = _path(root, path)
    for ordinal, declaration in enumerate(declarations):
        for declarator in declaration.declarators:
            name = declarator.name
            if declarator.kind == "extern":
                storage = parse_declaration_kind_tag(text, name)
                type_name, use_kind = declarator.type_expression, "global"
            elif declarator.kind == "prototype":
                storage = None
                type_name, use_kind = declaration.canonical, "prototype"
            else:
                continue
            repository.insert_declaration_type_usage_ignore(
                target,
                source_path,
                name,
                type_name,
                use_kind,
                storage,
                provenance,
            )
            if declarator.kind == "extern" and declarator.relationship != "function":
                _insert_reference_usages(
                    repository,
                    target,
                    source_path,
                    name,
                    declarator.type_expression,
                    "global-type",
                    provenance,
                    "declaration",
                    skip=type_name,
                )
        owner = (
            f"{declaration.kind} {declaration.tag_name}"
            if declaration.tag_name
            else f"<anonymous:{source_path}:{ordinal}>"
        )
        for field in declaration.fields:
            _insert_reference_usages(
                repository,
                target,
                source_path,
                owner,
                field.type_name,
                f"field:{field.name}",
                provenance,
                "field",
            )


def insert_shared_scalar_types(repository, root: Path, *, files=None) -> None:
    """Insert the explicitly reviewed shared scalar declaration inventory."""
    path, provenance = authored_type_headers(
        root, type("HeaderOwner", (), {"headers": ()})(), validate_paths=files is None
    )[0]
    text = (
        path.read_text(encoding="utf-8", errors="replace")
        if files is None
        else files.text(path, errors="replace")
    )
    _insert_model(
        repository,
        root,
        "__shared__",
        [(path, text, provenance, declaration_records(text))],
    )


def insert_authored_types(
    repository,
    root: Path,
    target: str,
    manifest: Any,
    *,
    files=None,
) -> None:
    """Reconcile owned declarations before binding layout assertions and usages."""
    sources = []
    for path, provenance in authored_type_headers(
        root, manifest, include_shared=False, validate_paths=files is None
    ):
        text = (
            path.read_text(encoding="utf-8", errors="replace")
            if files is None
            else files.text(path, errors="replace")
        )
        sources.append((path, text, provenance, declaration_records(text)))
    _insert_model(repository, root, target, sources)
    for path, text, provenance, records in sources:
        _insert_constraints(repository, root, target, path, text)
        _insert_usages(repository, root, target, path, text, records, provenance)


__all__ = ["insert_authored_types", "insert_shared_scalar_types", "owned_headers"]
