"""Shared model policies for harness values and command contracts."""

from __future__ import annotations

import sys

if sys.flags.no_site:
    from dataclasses import dataclass
else:
    from pydantic import BaseModel, ConfigDict
    from pydantic.dataclasses import dataclass

    class HarnessModel(BaseModel):
        """Validated contracts for actions and domain services."""

        model_config = ConfigDict(arbitrary_types_allowed=True)

    class FrozenHarnessModel(HarnessModel):
        """Immutable validated values with lazy schema construction."""

        model_config = ConfigDict(frozen=True, defer_build=True)


class HarnessRecord:
    """Native Pydantic dataclass policy outside the isolated stdlib bootstrap."""

    if not sys.flags.no_site:
        __pydantic_config__ = ConfigDict(arbitrary_types_allowed=True, defer_build=True)


__all__ = ["HarnessRecord", "dataclass"]
if not sys.flags.no_site:
    __all__ += ["HarnessModel", "FrozenHarnessModel"]
