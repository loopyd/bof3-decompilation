"""Repository-backed receipt persistence and queries for naming renames."""

from __future__ import annotations

from pathlib import Path
from typing import Any


def _plan_entries(result: dict) -> list[tuple[str, dict]]:
    for key, kind in (("records", "batch_record"), ("members", "member")):
        entries = result.get(key)
        if isinstance(entries, list):
            return [(kind, entry) for entry in entries if isinstance(entry, dict)]
    return [("result", result)]


def _receipt_records(result: dict) -> list[dict]:
    records: list[dict] = []

    def add(
        kind: str,
        payload: object,
        *,
        file_path: str | None = None,
        code: str | None = None,
        message: str | None = None,
    ) -> None:
        records.append(
            {
                "kind": kind,
                "file_path": file_path,
                "code": code,
                "message": message,
                "payload": payload if isinstance(payload, dict) else {"value": payload},
            }
        )

    for entry_kind, entry in _plan_entries(result):
        if entry_kind != "result":
            source = entry.get("source")
            add(
                entry_kind,
                entry,
                file_path=source if isinstance(source, str) else None,
            )
        for key, kind in (("edits", "edit"), ("renames", "rename")):
            for item in entry.get(key, ()) or ():
                if isinstance(item, dict):
                    add(
                        kind,
                        item,
                        file_path=item.get("file")
                        if kind == "edit"
                        else item.get("to"),
                    )
        for item in entry.get("refusals", ()) or ():
            if isinstance(item, dict):
                add(
                    "refusal",
                    item,
                    code=item.get("code"),
                    message=item.get("message"),
                )
        for owner, paths in sorted((entry.get("foreign") or {}).items()):
            for path in paths:
                add("foreign", {"owner": owner, "file": path}, file_path=path)
        for item in entry.get("proof", ()) or ():
            add("proof", item)
    for item in result.get("refusals", ()) or ():
        if isinstance(item, dict):
            add(
                "refusal",
                item,
                code=item.get("code"),
                message=item.get("message"),
            )
    transaction = result.get("foreign_transaction")
    if transaction:
        add("foreign_transaction", transaction)
    return records


def _plan_address(entry: dict) -> int | None:
    raw = entry.get("address")
    if isinstance(raw, int) and not isinstance(raw, bool):
        return raw
    if isinstance(raw, str) and raw.startswith("0x"):
        try:
            return int(raw, 16)
        except ValueError:
            return None
    return None


def _persist_receipt(root: Path, result: dict, *, action: str | None = None) -> Any:
    from harness.repository.rename_store import open_rename_repository

    repository = open_rename_repository(root)
    try:
        receipt = repository.new_receipt(
            action=action or str(result.get("action") or "rename"),
            applied=bool(result.get("applied")),
            passed=bool(result.get("passed")),
            payload=result,
        )
        plans = []
        for _kind, entry in _plan_entries(result):
            scope = entry.get("scope")
            if not isinstance(scope, dict):
                continue
            target = scope.get("target")
            old = scope.get("old")
            new = scope.get("new")
            if not (
                isinstance(target, str)
                and isinstance(old, str)
                and isinstance(new, str)
            ):
                continue
            source = entry.get("source")
            plans.append(
                repository.new_plan(
                    target=target,
                    old=old,
                    new=new,
                    address=_plan_address(entry),
                    source=source if isinstance(source, str) else None,
                    passed=bool(entry.get("passed")),
                    payload=entry,
                    receipt_id=receipt.receipt_id,
                )
            )
        records = repository.new_records(receipt.receipt_id, _receipt_records(result))
        repository.record_many([(receipt, plans, records)])
        return receipt
    finally:
        repository.close()


def _recorded_result(root: Path, result: dict, *, action: str | None = None) -> dict:
    _persist_receipt(root, result, action=action)
    return result


def rename_receipts(
    root: Path,
    *,
    target: str | None = None,
    action: str | None = None,
    limit: int | None = None,
) -> list:
    """Query persisted rename receipts through the repository ORM."""
    from harness.repository.paths import rename_receipts_path
    from harness.repository.rename_store import open_rename_repository

    root = root.resolve()
    if not rename_receipts_path(root).is_file():
        return []
    repository = open_rename_repository(root, read_only=True)
    try:
        return repository.receipts(target=target, action=action, limit=limit)
    finally:
        repository.close()


def rename_receipt_records(root: Path, receipt_id: str) -> list:
    """Query the record rows persisted for one rename receipt."""
    from harness.repository.paths import rename_receipts_path
    from harness.repository.rename_store import open_rename_repository

    root = root.resolve()
    if not rename_receipts_path(root).is_file():
        return []
    repository = open_rename_repository(root, read_only=True)
    try:
        return repository.records_for(receipt_id)
    finally:
        repository.close()


def rename_receipt_payload(root: Path, receipt_id: str) -> dict:
    """Load the original rename result payload recorded for a receipt."""
    from harness.repository.paths import rename_receipts_path
    from harness.repository.rename_store import open_rename_repository

    root = root.resolve()
    if not rename_receipts_path(root).is_file():
        raise KeyError(receipt_id)
    repository = open_rename_repository(root, read_only=True)
    try:
        return repository.receipt_payload(receipt_id)
    finally:
        repository.close()
