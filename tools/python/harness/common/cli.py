"""Shared argument parsing, dispatch and command checks."""

from __future__ import annotations

import argparse
import sys
from collections.abc import Sequence
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path
from typing import Any, Callable, Generic, TypeVar

from harness.common.process import ProcessCleanupError
from harness.domain.ids import FunctionId
from harness.domain.manifests import TargetManifest, load_target_manifests
from harness.common.io import repo_layout
from harness.common.logging import emit_error, emit_text

try:
    from harness.common.config import ActionInput, ActionOutput
except ImportError:
    # stdlib-only execution (``agent context`` under ``-S``) carries no
    # third-party packages, so dispatch on the parsed namespace instead.
    ActionInput = None
    ActionOutput = None

ParserBuilder = Callable[[], argparse.ArgumentParser]

T = TypeVar("T")


class SingleValue(argparse.Action):
    """Reject repeated scalar options rather than silently replacing their value."""

    def __call__(self, parser, namespace, values, option_string=None):
        if getattr(namespace, self.dest, None) is not None:
            parser.error(f"{option_string} may be supplied only once")
        setattr(namespace, self.dest, values)


@dataclass(frozen=True)
class Check(HarnessRecord, Generic[T]):
    """One ordered setup/doctor-style check and its runner."""

    label: str
    run: Callable[[T], str]


def register_check(
    label: str, tasks: list[Check[T]]
) -> Callable[[Callable[[T], str]], Callable[[T], str]]:
    """Register a check runner in a command's ordered task list."""

    def register(run: Callable[[T], str]) -> Callable[[T], str]:
        tasks.append(Check(label, run))
        return run

    return register


def resolve_function_selector(
    value: str,
) -> tuple[FunctionId, TargetManifest, Path | None]:
    """Return one known target and its authored source path, or None.

    Facts come from the domain registry; this tuple shape is kept for
    command ergonomics.  No path is fabricated for a missing source; callers
    report the explicit absence.
    """

    return resolve_function_selectors([value])[0]


def resolve_function_selectors(
    values: Sequence[str],
) -> list[tuple[FunctionId, TargetManifest, Path | None]]:
    """Resolve one ordered group against a single current manifest inventory."""
    from harness.domain.registry import resolve_function

    root = repo_layout().root
    manifests = load_target_manifests(root) if len(values) > 1 else None
    results = []
    for value in values:
        resolved = resolve_function(root, value, manifests=manifests)
        results.append((resolved.id, resolved.manifest, resolved.source))
    return results


def add_root_argument(
    parser: argparse.ArgumentParser, *, default: Path | None = None
) -> None:
    parser.add_argument("--root", type=Path, default=default or repo_layout().root)


def resolved_root(args: argparse.Namespace) -> Path:
    """Resolve the shared --root argument once for command handlers."""
    return args.root.resolve()


def render_task(status: str, label: str, detail: str, tasks: Sequence[Any]) -> None:
    """Render one setup/doctor-style task line with aligned labels."""
    emit_text(f"[{status}] {label:<{max(len(task.label) for task in tasks)}}  {detail}")


def add_example_argument(parser: argparse.ArgumentParser, text: str) -> None:
    """Add a --example flag whose text run_main prints before dispatch."""
    parser.add_argument(
        "--example", action="store_true", help="print a minimal invocation"
    )
    parser.set_defaults(example_text=text)


#: Parser-carried dispatch fields kept out of an action's input config.
_CONTROL_FIELDS = frozenset({"handler", "argument_validator"})


def run_main(
    build_parser: ParserBuilder,
    argv: list[str] | None = None,
) -> int:
    parser = build_parser()
    raw = sys.argv[1:] if argv is None else argv
    example = parser.get_default("example_text")
    if example is not None and "--example" in raw:
        emit_text(example)
        return 0
    args = parser.parse_args(raw)
    # Bind the serializable input config object when pydantic is available;
    # stdlib-only execution (agent context under -S) dispatches on the parsed
    # namespace directly.
    action_input = (
        args
        if ActionInput is None
        else ActionInput.model_validate(
            {
                key: value
                for key, value in vars(args).items()
                if key not in _CONTROL_FIELDS
            }
        )
    )
    validator = getattr(args, "argument_validator", None)
    if validator is not None:
        validator(parser, action_input)
    handler = getattr(args, "handler", None)
    if handler is None:
        parser.error("missing command handler")
    try:
        code = handler(action_input)
    except BrokenPipeError:
        return 0
    except ProcessCleanupError:
        raise
    except (FileNotFoundError, RuntimeError, ValueError) as exc:
        emit_error(f"{getattr(action_input, 'error_prefix', 'error: ')}{exc}")
        return 2
    if ActionOutput is None:
        return code
    return ActionOutput(exit_code=code, status="ok" if not code else "error").exit_code
