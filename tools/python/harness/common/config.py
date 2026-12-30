"""Validated registry inputs and compact JSON action envelopes."""

from __future__ import annotations

from typing import Literal

from pydantic import ConfigDict, Field, JsonValue, RootModel, model_validator

from harness.common.models import FrozenHarnessModel, HarnessModel


class ActionInput(HarnessModel):
    model_config = ConfigDict(extra="allow", validate_assignment=True)


class ActionRequest(RootModel[dict[str, dict[str, JsonValue]]]):
    model_config = ConfigDict(strict=True, allow_inf_nan=False)

    @model_validator(mode="after")
    def single_node(self) -> ActionRequest:
        if len(self.root) != 1:
            raise ValueError("each batch entry must be a single-key object")
        node, fields = next(iter(self.root.items()))
        if not node or node != " ".join(node.split()):
            raise ValueError("invalid action key")
        if {"json", "decode_json"} & fields.keys():
            raise ValueError("output_format_fixed")
        return self


class ActionBatch(RootModel[list[ActionRequest]]):
    root: list[ActionRequest] = Field(min_length=1)


class ActionError(FrozenHarnessModel):
    code: str
    message: str | None = None


class ActionOutput(FrozenHarnessModel):
    model_config = ConfigDict(extra="forbid", allow_inf_nan=False, strict=True)
    exit_code: int = Field(default=0, ge=0)
    status: Literal["ok", "error"] = "ok"
    result: dict[str, JsonValue] | list[JsonValue] = Field(default_factory=dict)
    error: ActionError | None = None
    logs: list[dict[str, JsonValue]] = Field(default_factory=list)

    @model_validator(mode="after")
    def consistent(self) -> ActionOutput:
        if (self.status == "ok") != (self.exit_code == 0):
            raise ValueError("inconsistent action status")
        return self

    def compact(self) -> dict:
        data = self.model_dump(mode="json", exclude_none=True)
        if not self.logs:
            del data["logs"]
        return data
