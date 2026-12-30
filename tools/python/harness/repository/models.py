"""SQLAlchemy 2.0 declarative models for the reverse-index SQLite schema."""

from __future__ import annotations

from sqlalchemy import (
    CheckConstraint,
    ForeignKey,
    ForeignKeyConstraint,
    Index,
    Integer,
    PrimaryKeyConstraint,
    Text,
    UniqueConstraint,
    text,
)
from sqlalchemy.orm import DeclarativeBase, Mapped, mapped_column


class Base(DeclarativeBase):
    def __repr__(self) -> str:
        columns = ", ".join(
            f"{column.key}={getattr(self, column.key, None)!r}"
            for column in self.__table__.columns
        )
        return f"{type(self).__name__}({columns})"


class MetadataRow(Base):
    __tablename__ = "metadata"

    key: Mapped[str | None] = mapped_column(Text, primary_key=True, nullable=True)
    value: Mapped[str] = mapped_column(Text, nullable=False)


class Target(Base):
    __tablename__ = "targets"

    id: Mapped[str | None] = mapped_column(Text, primary_key=True, nullable=True)
    binary: Mapped[str] = mapped_column(Text, nullable=False)
    binary_sha256: Mapped[str] = mapped_column(Text, nullable=False)
    load_address: Mapped[int] = mapped_column(Integer, nullable=False)
    engine: Mapped[str] = mapped_column(Text, nullable=False)
    engine_version: Mapped[str] = mapped_column(Text, nullable=False)
    snapshot: Mapped[str] = mapped_column(Text, nullable=False)
    snapshot_sha256: Mapped[str] = mapped_column(Text, nullable=False)


class SelectedMapFingerprint(Base):
    __tablename__ = "selected_map_fingerprints"

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id", ondelete="CASCADE"), primary_key=True
    )
    source_path: Mapped[str] = mapped_column(Text, primary_key=True)
    sha256: Mapped[str] = mapped_column(Text, nullable=False)


class SourceFingerprint(Base):
    __tablename__ = "source_fingerprints"

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id", ondelete="CASCADE"), primary_key=True
    )
    source_path: Mapped[str] = mapped_column(Text, primary_key=True)
    sha256: Mapped[str] = mapped_column(Text, nullable=False)


class Symbol(Base):
    __tablename__ = "symbols"
    __table_args__ = (UniqueConstraint("target_id", "name"),)

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), primary_key=True
    )
    address: Mapped[int] = mapped_column(Integer, primary_key=True)
    name: Mapped[str] = mapped_column(Text, nullable=False)
    kind: Mapped[str] = mapped_column(Text, nullable=False)


class RelocationFingerprint(Base):
    __tablename__ = "relocation_fingerprints"
    __table_args__ = (
        Index("relocation_normalized", "normalized"),
        Index("relocation_shape", "shape"),
    )
    function_id: Mapped[str] = mapped_column(
        Text, ForeignKey("functions.id", ondelete="CASCADE"), primary_key=True
    )
    normalized: Mapped[str] = mapped_column(Text)
    shape: Mapped[str] = mapped_column(Text)


class Function(Base):
    __tablename__ = "functions"
    __table_args__ = (
        Index("functions_target_address", "target_id", "address"),
        Index("functions_analyzer_hash", "analyzer_sha256"),
        Index("functions_reviewed_identity", "reviewed_sha256", "reviewed_size"),
    )

    id: Mapped[str | None] = mapped_column(Text, primary_key=True, nullable=True)
    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), nullable=False
    )
    address: Mapped[int] = mapped_column(Integer, nullable=False)
    size: Mapped[int] = mapped_column(Integer, nullable=False)
    name: Mapped[str] = mapped_column(Text, nullable=False)
    compiled_symbol: Mapped[str | None] = mapped_column(Text)
    analyzer_sha256: Mapped[str] = mapped_column(Text, nullable=False)
    reviewed_sha256: Mapped[str | None] = mapped_column(Text)
    reviewed_size: Mapped[int | None] = mapped_column(Integer)
    reviewed: Mapped[int] = mapped_column(Integer, nullable=False)
    lifted: Mapped[int] = mapped_column(Integer, nullable=False)
    source: Mapped[str | None] = mapped_column(Text)
    lift_status: Mapped[str] = mapped_column(
        Text, nullable=False, server_default=text("'unlifted'")
    )
    instruction_count: Mapped[int] = mapped_column(Integer, nullable=False)
    basic_blocks: Mapped[int | None] = mapped_column(Integer)
    cfg_edges: Mapped[int | None] = mapped_column(Integer)
    cyclomatic_complexity: Mapped[int | None] = mapped_column(Integer)
    loops: Mapped[int | None] = mapped_column(Integer)
    stack_frame: Mapped[int | None] = mapped_column(Integer)
    local_count: Mapped[int | None] = mapped_column(Integer)
    argument_count: Mapped[int | None] = mapped_column(Integer)
    trivial_kind: Mapped[str | None] = mapped_column(Text)
    contains_data: Mapped[int] = mapped_column(
        Integer, nullable=False, server_default=text("0")
    )


class Call(Base):
    __tablename__ = "calls"
    __table_args__ = (Index("calls_callee_caller", "callee", "caller"),)

    caller: Mapped[str] = mapped_column(
        Text, ForeignKey("functions.id"), primary_key=True
    )
    callee: Mapped[str] = mapped_column(
        Text, ForeignKey("functions.id"), primary_key=True
    )
    callsite: Mapped[int] = mapped_column(Integer, primary_key=True)


class Xref(Base):
    __tablename__ = "xrefs"

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), primary_key=True
    )
    source: Mapped[int] = mapped_column(Integer, primary_key=True)
    destination: Mapped[int] = mapped_column(Integer, primary_key=True)
    kind: Mapped[str] = mapped_column(Text, primary_key=True)


class UnresolvedCall(Base):
    __tablename__ = "unresolved_calls"

    caller: Mapped[str] = mapped_column(
        Text, ForeignKey("functions.id"), primary_key=True
    )
    target_address: Mapped[int] = mapped_column(Integer, primary_key=True)
    callsite: Mapped[int] = mapped_column(Integer, primary_key=True)
    kind: Mapped[str] = mapped_column(Text, primary_key=True)
    disposition: Mapped[str | None] = mapped_column(Text)
    reason: Mapped[str | None] = mapped_column(Text)


class CrossTargetCall(Base):
    __tablename__ = "cross_target_calls"

    caller: Mapped[str] = mapped_column(
        Text, ForeignKey("functions.id"), primary_key=True
    )
    callee: Mapped[str] = mapped_column(
        Text, ForeignKey("functions.id"), primary_key=True
    )
    callsite: Mapped[int] = mapped_column(Integer, primary_key=True)
    basis: Mapped[str] = mapped_column(Text)


class DataReference(Base):
    __tablename__ = "data_references"
    __table_args__ = (
        Index(
            "data_references_target_address_function",
            "target_id",
            "address",
            "function_id",
        ),
    )

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), primary_key=True
    )
    function_id: Mapped[str | None] = mapped_column(
        Text, ForeignKey("functions.id"), primary_key=True
    )
    source: Mapped[int] = mapped_column(Integer, primary_key=True)
    address: Mapped[int] = mapped_column(Integer, primary_key=True)
    symbol: Mapped[str | None] = mapped_column(Text)
    access_kind: Mapped[str] = mapped_column(Text, nullable=False)
    opcode: Mapped[str] = mapped_column(Text, nullable=False)


class FunctionCandidate(Base):
    __tablename__ = "function_candidates"
    __table_args__ = (Index("function_candidates_range", "address", "end"),)

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), primary_key=True
    )
    address: Mapped[int] = mapped_column(Integer, primary_key=True)
    end: Mapped[int | None] = mapped_column(Integer)
    name: Mapped[str | None] = mapped_column(Text)
    provenance: Mapped[str] = mapped_column(Text, primary_key=True)
    confidence: Mapped[str] = mapped_column(Text, nullable=False)
    payload_contained: Mapped[int] = mapped_column(Integer, nullable=False)


class DuplicateGroup(Base):
    __tablename__ = "duplicate_groups"

    reviewed_sha256: Mapped[str] = mapped_column(Text, primary_key=True)
    reviewed_size: Mapped[int] = mapped_column(Integer, primary_key=True)
    members: Mapped[int] = mapped_column(Integer, nullable=False)
    unlifted_members: Mapped[int] = mapped_column(Integer, nullable=False)
    targets: Mapped[int] = mapped_column(Integer, nullable=False)
    representative: Mapped[str] = mapped_column(Text, nullable=False)
    representative_kind: Mapped[str] = mapped_column(Text, nullable=False)
    effort_saved_instructions: Mapped[int] = mapped_column(Integer, nullable=False)
    promotion_blockers: Mapped[str] = mapped_column(
        Text, nullable=False, server_default=text("'[]'")
    )
    trivial_group: Mapped[int] = mapped_column(
        Integer, nullable=False, server_default=text("0")
    )


class DuplicateMember(Base):
    __tablename__ = "duplicate_members"
    __table_args__ = (
        ForeignKeyConstraint(
            ["reviewed_sha256", "reviewed_size"],
            ["duplicate_groups.reviewed_sha256", "duplicate_groups.reviewed_size"],
        ),
        ForeignKeyConstraint(["function_id"], ["functions.id"]),
    )

    reviewed_sha256: Mapped[str] = mapped_column(Text, primary_key=True)
    reviewed_size: Mapped[int] = mapped_column(Integer, primary_key=True)
    function_id: Mapped[str] = mapped_column(Text, primary_key=True)
    lift_status: Mapped[str] = mapped_column(
        Text, nullable=False, server_default=text("'unlifted'")
    )
    source_path: Mapped[str | None] = mapped_column(Text)
    compiled_symbol: Mapped[str | None] = mapped_column(Text)
    agrees_with_analyzer: Mapped[int] = mapped_column(
        Integer, nullable=False, server_default=text("0")
    )


class UnconfirmedCandidate(Base):
    __tablename__ = "unconfirmed_candidates"

    analyzer_sha256: Mapped[str] = mapped_column(Text, primary_key=True)
    size: Mapped[int] = mapped_column(Integer, primary_key=True)
    members: Mapped[int] = mapped_column(Integer, nullable=False)
    function_ids: Mapped[str] = mapped_column(Text, nullable=False)


class PsyqEvidence(Base):
    __tablename__ = "psyq_evidence"

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), primary_key=True
    )
    address: Mapped[int] = mapped_column(Integer, primary_key=True)
    name: Mapped[str] = mapped_column(Text, primary_key=True)
    confidence: Mapped[str] = mapped_column(Text, nullable=False)
    evidence: Mapped[str] = mapped_column(Text, nullable=False)


class TypeOccurrence(Base):
    __tablename__ = "type_occurrences"
    __table_args__ = (UniqueConstraint("target_id", "source_path", "ordinal"),)

    id: Mapped[str | None] = mapped_column(Text, primary_key=True, nullable=True)
    target_id: Mapped[str] = mapped_column(Text, nullable=False)
    source_path: Mapped[str] = mapped_column(Text, nullable=False)
    ordinal: Mapped[int] = mapped_column(Integer, nullable=False)
    canonical: Mapped[str] = mapped_column(Text, nullable=False)
    provenance: Mapped[str] = mapped_column(Text, nullable=False)
    diagnostic: Mapped[str | None] = mapped_column(Text)


class TypeDeclaration(Base):
    __tablename__ = "type_declarations"
    __table_args__ = (
        CheckConstraint("complete IN (0, 1)"),
        UniqueConstraint("target_id", "namespace", "name"),
        Index("type_declarations_name", "target_id", "name"),
    )

    id: Mapped[str | None] = mapped_column(Text, primary_key=True, nullable=True)
    target_id: Mapped[str] = mapped_column(Text, nullable=False)
    name: Mapped[str] = mapped_column(Text, nullable=False)
    kind: Mapped[str] = mapped_column(Text, nullable=False)
    tag_name: Mapped[str | None] = mapped_column(Text)
    source_path: Mapped[str] = mapped_column(Text, nullable=False)
    provenance: Mapped[str] = mapped_column(Text, nullable=False)
    canonical: Mapped[str] = mapped_column(Text, nullable=False)
    review_status: Mapped[str] = mapped_column(Text, nullable=False)
    byte_size: Mapped[int | None] = mapped_column(Integer)
    byte_alignment: Mapped[int | None] = mapped_column(Integer)
    diagnostic: Mapped[str | None] = mapped_column(Text)
    namespace: Mapped[str] = mapped_column(
        Text, nullable=False, server_default=text("'ordinary'")
    )
    complete: Mapped[int | None] = mapped_column(Integer)
    type_expression: Mapped[str | None] = mapped_column(Text)
    alias_target: Mapped[str | None] = mapped_column(
        Text,
        ForeignKey("type_declarations.id", deferrable=True, initially="DEFERRED"),
    )
    alias_kind: Mapped[str | None] = mapped_column(Text)
    definition_occurrence: Mapped[str | None] = mapped_column(
        Text, ForeignKey("type_occurrences.id")
    )


class TypeDeclarationOccurrence(Base):
    __tablename__ = "type_declaration_occurrences"

    declaration_id: Mapped[str] = mapped_column(
        Text, ForeignKey("type_declarations.id", ondelete="CASCADE"), primary_key=True
    )
    occurrence_id: Mapped[str] = mapped_column(
        Text, ForeignKey("type_occurrences.id", ondelete="CASCADE"), primary_key=True
    )
    role: Mapped[str] = mapped_column(Text, primary_key=True)


class TypeField(Base):
    __tablename__ = "type_fields"

    declaration_id: Mapped[str] = mapped_column(
        Text, ForeignKey("type_declarations.id"), primary_key=True
    )
    target_id: Mapped[str] = mapped_column(Text, nullable=False)
    ordinal: Mapped[int] = mapped_column(Integer, primary_key=True)
    name: Mapped[str] = mapped_column(Text, nullable=False)
    type_name: Mapped[str] = mapped_column(Text, nullable=False)
    byte_offset: Mapped[int | None] = mapped_column(Integer)
    byte_width: Mapped[int | None] = mapped_column(Integer)
    array_extent: Mapped[str | None] = mapped_column(Text)
    qualifiers: Mapped[str] = mapped_column(Text, nullable=False)
    semantic_status: Mapped[str] = mapped_column(Text, nullable=False)
    provenance: Mapped[str] = mapped_column(Text, nullable=False)


class TypeUsage(Base):
    __tablename__ = "type_usages"
    __table_args__ = (
        PrimaryKeyConstraint(
            "target_id",
            "source_path",
            "subject",
            "type_name",
            "use_kind",
            "function_id",
        ),
        Index(
            "type_usages_context",
            "target_id",
            "source_path",
            "subject",
            "type_name",
            "use_kind",
            unique=True,
            sqlite_where=text("function_id IS NULL"),
        ),
    )

    target_id: Mapped[str] = mapped_column(Text, ForeignKey("targets.id"))
    source_path: Mapped[str] = mapped_column(Text)
    subject: Mapped[str] = mapped_column(Text)
    function_id: Mapped[str | None] = mapped_column(
        Text, ForeignKey("functions.id"), nullable=True
    )
    type_name: Mapped[str] = mapped_column(Text)
    use_kind: Mapped[str] = mapped_column(Text)
    storage_kind: Mapped[str | None] = mapped_column(Text)
    provenance: Mapped[str] = mapped_column(Text, nullable=False)
    evidence: Mapped[str] = mapped_column(Text, nullable=False)


class TypeConstraint(Base):
    __tablename__ = "type_constraints"
    __table_args__ = (
        PrimaryKeyConstraint(
            "target_id",
            "type_name",
            "source_path",
            "constraint_kind",
            "field_name",
        ),
    )

    target_id: Mapped[str] = mapped_column(Text, ForeignKey("targets.id"))
    type_name: Mapped[str] = mapped_column(Text)
    source_path: Mapped[str] = mapped_column(Text)
    field_name: Mapped[str | None] = mapped_column(Text, nullable=True)
    constraint_kind: Mapped[str] = mapped_column(Text)
    value: Mapped[str] = mapped_column(Text, nullable=False)
    expression: Mapped[str] = mapped_column(Text, nullable=False)
    provenance: Mapped[str] = mapped_column(Text, nullable=False)
    evidence_class: Mapped[str] = mapped_column(Text, nullable=False)
    declaration_id: Mapped[str | None] = mapped_column(
        Text, ForeignKey("type_declarations.id")
    )
    namespace: Mapped[str] = mapped_column(
        Text, nullable=False, server_default=text("'ordinary'")
    )
    resolution: Mapped[str] = mapped_column(
        Text, nullable=False, server_default=text("'unresolved'")
    )
    representation_id: Mapped[str | None] = mapped_column(
        Text, ForeignKey("type_declarations.id")
    )


class TypeConflict(Base):
    __tablename__ = "type_conflicts"

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), primary_key=True
    )
    subject: Mapped[str] = mapped_column(Text, primary_key=True)
    left_value: Mapped[str] = mapped_column(Text, primary_key=True)
    right_value: Mapped[str] = mapped_column(Text, primary_key=True)
    source_path: Mapped[str] = mapped_column(Text, primary_key=True)
    conflict_kind: Mapped[str] = mapped_column(Text, nullable=False)
    declaration_id: Mapped[str | None] = mapped_column(
        Text, ForeignKey("type_declarations.id")
    )
    namespace: Mapped[str | None] = mapped_column(Text)
    representation_id: Mapped[str | None] = mapped_column(
        Text, ForeignKey("type_declarations.id")
    )


class TypeCandidate(Base):
    __tablename__ = "type_candidates"
    __table_args__ = (Index("type_candidates_target_address", "target_id", "address"),)

    id: Mapped[str | None] = mapped_column(Text, primary_key=True, nullable=True)
    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), nullable=False
    )
    address: Mapped[int] = mapped_column(Integer, nullable=False)
    end: Mapped[int | None] = mapped_column(Integer)
    kind: Mapped[str] = mapped_column(Text, nullable=False)
    evidence_class: Mapped[str] = mapped_column(Text, nullable=False)
    width: Mapped[int | None] = mapped_column(Integer)
    signedness: Mapped[str] = mapped_column(Text, nullable=False)
    status: Mapped[str] = mapped_column(Text, nullable=False)
    representation_status: Mapped[str] = mapped_column(Text, nullable=False)
    semantic_status: Mapped[str] = mapped_column(Text, nullable=False)
    evidence: Mapped[str] = mapped_column(Text, nullable=False)
    blocker: Mapped[str | None] = mapped_column(Text)


class TypeInputFingerprint(Base):
    __tablename__ = "type_input_fingerprints"

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), primary_key=True
    )
    source_path: Mapped[str] = mapped_column(Text, primary_key=True)
    sha256: Mapped[str] = mapped_column(Text, nullable=False)
    input_kind: Mapped[str] = mapped_column(Text, nullable=False)


class MacroDefinition(Base):
    __tablename__ = "macro_definitions"
    __table_args__ = (
        UniqueConstraint("owner_target", "source_path", "source_line", "name"),
        Index("macro_definitions_name", "name", "owner_target"),
    )

    id: Mapped[str | None] = mapped_column(Text, primary_key=True, nullable=True)
    owner_target: Mapped[str] = mapped_column(Text, nullable=False)
    name: Mapped[str] = mapped_column(Text, nullable=False)
    source_path: Mapped[str] = mapped_column(Text, nullable=False)
    source_line: Mapped[int] = mapped_column(Integer, nullable=False)
    parameters: Mapped[str] = mapped_column(Text, nullable=False)
    body: Mapped[str] = mapped_column(Text, nullable=False)
    conditional_context: Mapped[str] = mapped_column(Text, nullable=False)
    classification: Mapped[str] = mapped_column(Text, nullable=False)
    provenance: Mapped[str] = mapped_column(Text, nullable=False)
    restrictions: Mapped[str] = mapped_column(Text, nullable=False)
    generated: Mapped[int] = mapped_column(Integer, nullable=False)
    candidate_status: Mapped[str] = mapped_column(Text, nullable=False)
    source_sha256: Mapped[str] = mapped_column(Text, nullable=False)
    diagnostic: Mapped[str | None] = mapped_column(Text)


class MacroUse(Base):
    __tablename__ = "macro_uses"
    __table_args__ = (
        Index("macro_uses_name", "name", "target_id"),
        Index("macro_uses_function", "function_id", "target_id"),
    )

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), primary_key=True
    )
    definition_id: Mapped[str] = mapped_column(
        Text, ForeignKey("macro_definitions.id"), primary_key=True
    )
    name: Mapped[str] = mapped_column(Text, nullable=False)
    source_path: Mapped[str] = mapped_column(Text, primary_key=True)
    source_line: Mapped[int] = mapped_column(Integer, primary_key=True)
    source_column: Mapped[int] = mapped_column(Integer, primary_key=True)
    arguments: Mapped[str | None] = mapped_column(Text)
    conditional_context: Mapped[str] = mapped_column(Text, nullable=False)
    use_context: Mapped[str] = mapped_column(Text, nullable=False)
    function_id: Mapped[str | None] = mapped_column(Text, ForeignKey("functions.id"))
    generated: Mapped[int] = mapped_column(Integer, nullable=False)
    candidate_status: Mapped[str] = mapped_column(Text, nullable=False)
    restrictions: Mapped[str] = mapped_column(Text, nullable=False)


class MacroTemplate(Base):
    __tablename__ = "macro_templates"

    definition_id: Mapped[str | None] = mapped_column(
        Text, ForeignKey("macro_definitions.id"), primary_key=True, nullable=True
    )
    owner_target: Mapped[str] = mapped_column(Text, nullable=False)
    source_path: Mapped[str] = mapped_column(Text, nullable=False)
    name: Mapped[str] = mapped_column(Text, nullable=False)
    template_kind: Mapped[str] = mapped_column(Text, nullable=False)
    wrapper_contract: Mapped[str] = mapped_column(Text, nullable=False)
    source_sha256: Mapped[str] = mapped_column(Text, nullable=False)


class MacroInputFingerprint(Base):
    __tablename__ = "macro_input_fingerprints"

    target_id: Mapped[str] = mapped_column(
        Text, ForeignKey("targets.id"), primary_key=True
    )
    source_path: Mapped[str] = mapped_column(Text, primary_key=True)
    sha256: Mapped[str] = mapped_column(Text, nullable=False)
    input_kind: Mapped[str] = mapped_column(Text, nullable=False)
    owner_target: Mapped[str] = mapped_column(Text, primary_key=True)
