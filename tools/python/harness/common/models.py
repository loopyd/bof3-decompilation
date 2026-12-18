"""Shared Pydantic v2 model foundations for harness modules.

Most harness records are immutable value objects. ``harness_dataclass`` applies
Pydantic v2 dataclass validation and a shared ``arbitrary_types_allowed``
configuration while keeping standard dataclass semantics (``frozen``, ``slots``,
``order``, ``eq``, ``kw_only`` and ``dataclasses.replace``).  The stdlib-only
agent-context bootstrap (``python -S``) has no Pydantic installation, so the
decorator falls back to the standard library dataclass implementation there.
"""

from __future__ import annotations

from dataclasses import dataclass as _stdlib_dataclass
from typing import Any, Callable, TypeVar, overload

try:
    from pydantic import BaseModel, ConfigDict
    from pydantic.dataclasses import dataclass as _pydantic_dataclass
except ModuleNotFoundError:  # pragma: no cover - exercised by python -S bootstrap
    BaseModel = None  # type: ignore[assignment]
    ConfigDict = None  # type: ignore[assignment]
    _pydantic_dataclass = None


class HarnessRecord:
    """Shared marker base for validated harness record dataclasses."""


if BaseModel is not None:

    class HarnessModel(BaseModel):
        """Shared Pydantic v2 base for harness config/command models."""

        model_config = ConfigDict(arbitrary_types_allowed=True)

else:

    class HarnessModel:
        """Stdlib-only bootstrap placeholder for HarnessModel."""


T = TypeVar("T")


def model_config(**overrides: Any) -> Any:
    """Return the shared Pydantic v2 model configuration with overrides."""
    options: dict[str, Any] = {
        "arbitrary_types_allowed": True,
        "defer_build": True,
    }
    options.update(overrides)
    return ConfigDict(**options) if ConfigDict is not None else options


@overload
def dataclass(cls: type[T]) -> type[T]: ...


@overload
def dataclass(
    *,
    frozen: bool = False,
    slots: bool = False,
    order: bool = False,
    eq: bool = True,
    kw_only: bool = False,
    config: Any = None,
) -> Callable[[type[T]], type[T]]: ...


def dataclass(
    cls: type[T] | None = None,
    *,
    frozen: bool = False,
    slots: bool = False,
    order: bool = False,
    eq: bool = True,
    kw_only: bool = False,
    config: Any = None,
) -> Any:
    """Apply Pydantic v2 validation to a harness record dataclass."""
    options = {
        "frozen": frozen,
        "slots": slots,
        "order": order,
        "eq": eq,
        "kw_only": kw_only,
    }

    def decorate(target: type[T]) -> type[T]:
        if _pydantic_dataclass is None:
            return _stdlib_dataclass(target, **options)
        return _pydantic_dataclass(
            target,
            **options,
            config=model_config() if config is None else config,
        )

    return decorate if cls is None else decorate(cls)


__all__ = ["HarnessModel", "HarnessRecord", "dataclass", "model_config"]
