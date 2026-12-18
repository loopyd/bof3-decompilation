"""SQLite 2.0 ORM models for repository-managed rename receipts."""

from __future__ import annotations

from harness.repository.orm import (
    DeclarativeBase,
    ForeignKey,
    Index,
    Integer,
    Mapped,
    Text,
    mapped_column,
)


class RenameBase(DeclarativeBase):
    pass


class RenameMetadataRow(RenameBase):
    __tablename__ = "metadata"

    key: Mapped[str] = mapped_column(Text, primary_key=True)
    value: Mapped[str] = mapped_column(Text, nullable=False)


class RenamePlanRow(RenameBase):
    __tablename__ = "rename_plans"
    __table_args__ = (Index("rename_plans_scope", "target", "old_name", "new_name"),)

    plan_id: Mapped[str] = mapped_column(Text, primary_key=True)
    receipt_id: Mapped[str | None] = mapped_column(
        Text, ForeignKey("rename_receipts.receipt_id", ondelete="CASCADE")
    )
    target: Mapped[str] = mapped_column(Text, nullable=False)
    old_name: Mapped[str] = mapped_column(Text, nullable=False)
    new_name: Mapped[str] = mapped_column(Text, nullable=False)
    address: Mapped[int | None] = mapped_column(Integer)
    source_path: Mapped[str | None] = mapped_column(Text)
    passed: Mapped[int] = mapped_column(Integer, nullable=False)
    created_at: Mapped[str] = mapped_column(Text, nullable=False)
    payload: Mapped[str] = mapped_column(Text, nullable=False)


class RenameReceiptRow(RenameBase):
    __tablename__ = "rename_receipts"
    __table_args__ = (
        Index("rename_receipts_action", "action", "passed", "created_at"),
    )

    receipt_id: Mapped[str] = mapped_column(Text, primary_key=True)
    action: Mapped[str] = mapped_column(Text, nullable=False)
    applied: Mapped[int] = mapped_column(Integer, nullable=False)
    passed: Mapped[int] = mapped_column(Integer, nullable=False)
    created_at: Mapped[str] = mapped_column(Text, nullable=False)
    payload: Mapped[str] = mapped_column(Text, nullable=False)


class RenameRecordRow(RenameBase):
    __tablename__ = "rename_records"

    receipt_id: Mapped[str] = mapped_column(
        Text,
        ForeignKey("rename_receipts.receipt_id", ondelete="CASCADE"),
        primary_key=True,
    )
    ordinal: Mapped[int] = mapped_column(Integer, primary_key=True)
    kind: Mapped[str] = mapped_column(Text, nullable=False)
    file_path: Mapped[str | None] = mapped_column(Text)
    code: Mapped[str | None] = mapped_column(Text)
    message: Mapped[str | None] = mapped_column(Text)
    payload: Mapped[str] = mapped_column(Text, nullable=False)
