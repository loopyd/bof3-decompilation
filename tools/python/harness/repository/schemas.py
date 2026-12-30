"""Pydantic v2 schemas derived directly from SQLAlchemy ORM models."""

from __future__ import annotations

from typing import Any

from pydantic import ConfigDict, StrictBytes, TypeAdapter, create_model
from sqlalchemy import Boolean, Float, Integer, LargeBinary, String

from harness.common.models import HarnessModel
from harness.repository import models as orm
from harness.repository import rename_models as rename_orm
from harness.repository.memory import InMemoryCache


class RepositorySchema(HarnessModel):
    """Column contracts accept ORM attributes and reject unmapped keys."""

    model_config = ConfigDict(from_attributes=True, extra="forbid", defer_build=True)


def _python_type(column) -> type[Any]:
    if isinstance(column.type, Integer):
        return int
    if isinstance(column.type, Boolean):
        return bool
    if isinstance(column.type, Float):
        return float
    if isinstance(column.type, String):
        return str
    if isinstance(column.type, LargeBinary):
        return StrictBytes
    raise TypeError(f"unsupported repository column type: {column.type!r}")


_SCHEMAS = InMemoryCache("repository.schemas", maxsize=128)
_BATCHES = InMemoryCache("repository.batches", maxsize=128)


def batch_adapter(model: type) -> TypeAdapter:
    schema = schema_for(model)
    return _BATCHES.get_or_load(schema, lambda: TypeAdapter(list[schema]))


def schema_for(model: type) -> type[RepositorySchema]:
    """Derive a Pydantic v2 schema from one SQLAlchemy ORM model's columns."""
    if not isinstance(model, type) or not hasattr(model, "__table__"):
        raise TypeError("repository schema requires a declarative SQLAlchemy model")
    return _SCHEMAS.get_or_load(model, lambda: _build_schema(model))


def _build_schema(model: type) -> type[RepositorySchema]:
    fields: dict[str, Any] = {}
    for column in model.__table__.columns:
        annotation = _python_type(column)
        if column.nullable:
            fields[column.key] = (annotation | None, None)
        else:
            fields[column.key] = (annotation, ...)
    return create_model(
        f"{model.__name__}Schema",
        __base__=RepositorySchema,
        **fields,
    )


def validate_record(model: type, values: Any) -> dict[str, Any]:
    """Validate a mapping or ORM object and return canonical column values."""
    return schema_for(model).model_validate(values).model_dump()


def to_schema(model: type, instance: Any) -> RepositorySchema:
    """Convert an ORM entity (or mapping) into its Pydantic v2 schema."""
    return schema_for(model).model_validate(instance)


TargetSchema = schema_for(orm.Target)
MetadataSchema = schema_for(orm.MetadataRow)
SelectedMapFingerprintSchema = schema_for(orm.SelectedMapFingerprint)
SourceFingerprintSchema = schema_for(orm.SourceFingerprint)
SymbolSchema = schema_for(orm.Symbol)
FunctionSchema = schema_for(orm.Function)
CallSchema = schema_for(orm.Call)
XrefSchema = schema_for(orm.Xref)
UnresolvedCallSchema = schema_for(orm.UnresolvedCall)
DataReferenceSchema = schema_for(orm.DataReference)
FunctionCandidateSchema = schema_for(orm.FunctionCandidate)
DuplicateGroupSchema = schema_for(orm.DuplicateGroup)
DuplicateMemberSchema = schema_for(orm.DuplicateMember)
UnconfirmedCandidateSchema = schema_for(orm.UnconfirmedCandidate)
PsyqEvidenceSchema = schema_for(orm.PsyqEvidence)
TypeOccurrenceSchema = schema_for(orm.TypeOccurrence)
TypeDeclarationSchema = schema_for(orm.TypeDeclaration)
TypeDeclarationOccurrenceSchema = schema_for(orm.TypeDeclarationOccurrence)
TypeFieldSchema = schema_for(orm.TypeField)
TypeUsageSchema = schema_for(orm.TypeUsage)
TypeConstraintSchema = schema_for(orm.TypeConstraint)
TypeConflictSchema = schema_for(orm.TypeConflict)
TypeCandidateSchema = schema_for(orm.TypeCandidate)
TypeInputFingerprintSchema = schema_for(orm.TypeInputFingerprint)
MacroDefinitionSchema = schema_for(orm.MacroDefinition)
MacroUseSchema = schema_for(orm.MacroUse)
MacroTemplateSchema = schema_for(orm.MacroTemplate)
MacroInputFingerprintSchema = schema_for(orm.MacroInputFingerprint)
RenameMetadataSchema = schema_for(rename_orm.RenameMetadataRow)
RenamePlanSchema = schema_for(rename_orm.RenamePlanRow)
RenameReceiptSchema = schema_for(rename_orm.RenameReceiptRow)
RenameRecordSchema = schema_for(rename_orm.RenameRecordRow)

__all__ = [
    "schema_for",
    "validate_record",
    "to_schema",
] + sorted(name for name in globals() if name.endswith("Schema"))
