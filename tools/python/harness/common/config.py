"""Serializable Pydantic v2 input/output config objects for harness actions.

Every harness command funnels through :func:`harness.common.cli.run_main`,
which parses arguments into an :class:`ActionInput` config object and reports
the outcome as an :class:`ActionOutput` config object.  Both are Pydantic v2
models, so an action's input and output are validated, typed, and
JSON-serializable rather than ad-hoc ``argparse.Namespace`` / ``int`` values.

``bin/harness`` also accepts a JSON array of command field maps over a stdin
pipe (or with ``--json-stdin``) and emits ordered :class:`ActionOutput` JSON
responses capturing exit code, status, detail and stdout/stderr streams.
"""

from __future__ import annotations

import warnings
from typing import Any, Literal

from pydantic import ConfigDict, Field, RootModel, model_validator

from harness.common.models import FrozenHarnessModel, HarnessModel

# A ``--json`` flag is conventionally named ``json``, which shadows the
# deprecated ``BaseModel.json`` method.  The shadow is intended (the field must
# be reachable as ``args.json``), so keep the one-time notice quiet.
warnings.filterwarnings("ignore", message='Field name "json"')


class ActionInput(HarnessModel):
    """Serializable input config for one harness action.

    The ``json`` flag is declared explicitly because the bare name shadows
    ``BaseModel.json``; an extra of that name would be unreachable behind the
    method.  Every other argument an action's parser defines arrives as a
    validated extra that keeps its parsed type (paths, lists, flags) for direct
    use by the handler.
    """

    model_config = ConfigDict(extra="allow", validate_assignment=True)

    json: bool = False


class ActionRequest(RootModel[dict[str, dict[str, Any]]]):
    """A single registry node and its parser-defined fields."""

    @model_validator(mode="after")
    def single_node(self) -> ActionRequest:
        if len(self.root) != 1:
            raise ValueError("each batch entry must be a single-key object")
        return self


class ActionBatch(RootModel[list[ActionRequest]]):
    root: list[ActionRequest] = Field(min_length=1)


class ActionOutput(FrozenHarnessModel):
    """Serializable output config reporting one harness action's outcome."""

    model_config = ConfigDict(extra="forbid")

    exit_code: int | None = Field(default=0, ge=0)
    status: Literal["ok", "error"] = "ok"
    detail: str | None = None
    stdout: str | None = None
    stderr: str | None = None
    result: Any = None
