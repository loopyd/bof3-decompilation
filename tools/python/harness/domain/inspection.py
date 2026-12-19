"""Target-scoped inspection requests and bounded domain listings."""

from __future__ import annotations

from typing import Literal

from pydantic import Field, StrictInt

from harness.common.models import FrozenHarnessModel
from harness.domain.ids import FunctionId, parse_function_id


class InspectionScope(FrozenHarnessModel):
    target: str

    def select(self, selectors: tuple[str, ...]) -> frozenset[FunctionId]:
        selected = frozenset(parse_function_id(value) for value in selectors)
        if any(value.target.value != self.target for value in selected):
            raise ValueError("every selector must belong to the selected target")
        return selected


class ListingScope(InspectionScope):
    operation: Literal["macros", "types", "naming"]
    kind: str
    limit: StrictInt | None = Field(default=None, gt=0)

    def report(self, rows: list[dict], findings: list[dict]) -> dict:
        return {
            "operation": self.operation,
            "action": "list",
            "scope": {"target": self.target, "kind": self.kind},
            "total": len(rows),
            "truncated": self.limit is not None and len(rows) > self.limit,
            "records": rows if self.limit is None else rows[: self.limit],
            "findings": findings,
            "incomplete": bool(findings),
            "passed": not findings,
        }
