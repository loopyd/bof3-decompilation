"""Serializable Pydantic v2 input/output config objects for harness actions.

Every harness command funnels through :func:`harness.common.cli.run_main`,
which parses arguments into an :class:`ActionInput` config object and reports
the outcome as an :class:`ActionOutput` config object.  Both are Pydantic v2
models, so an action's input and output are validated, typed, and
JSON-serializable rather than ad-hoc ``argparse.Namespace`` / ``int`` values.

``bin/harness`` also accepts one serialized :class:`ActionInput` request over a
stdin pipe (or with ``--json-stdin``) and emits exactly one
:class:`ActionOutput` JSON response capturing exit code, status, detail and
stdout/stderr streams while keeping the argv CLI unchanged.
"""

from __future__ import annotations

import warnings
from typing import Any

from pydantic import ConfigDict, Field

from harness.common.models import HarnessModel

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
    use by the handler.  Pipe requests carry command words in ``argv``.
    """

    model_config = ConfigDict(extra="allow", arbitrary_types_allowed=True)

    json: bool = False
    argv: list[str] = Field(default_factory=list)


class ActionOutput(HarnessModel):
    """Serializable output config reporting one harness action's outcome."""

    model_config = ConfigDict(frozen=True)

    exit_code: int | None = 0
    status: str = "ok"
    detail: str | None = None
    stdout: str | None = None
    stderr: str | None = None
    result: Any = None
