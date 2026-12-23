"""Coordinate naming, macro and type work by canonical target."""

from __future__ import annotations

from collections.abc import Iterable, Iterator
from contextlib import ExitStack, contextmanager
from functools import wraps
from hashlib import sha256
from pathlib import Path

from harness.common.lease import ACTIVE_WRITER, acquire_lease, wait_for_writer
from harness.domain.ids import normalize_target_id


@contextmanager
def target_slots(
    root: Path, targets: Iterable[str], *, group: str | None = None
) -> Iterator[None]:
    if ACTIVE_WRITER.get() is not None:
        raise RuntimeError(
            "target preparation cannot start inside a source transaction"
        )
    keys = {"target:" + normalize_target_id(target).value for target in targets}
    if group is not None:
        keys.add("bundle:" + group)
    with wait_for_writer(timeout=900), ExitStack() as stack:
        for key in sorted(keys):
            token = sha256(key.encode()).hexdigest()
            stack.enter_context(
                acquire_lease(root, f"out/reviews/evidence/rename-{token}.lock")
            )
        yield


def coordinated_target(operation):
    @wraps(operation)
    def execute(root: Path, target: str, *args, **kwargs):
        with target_slots(root.resolve(), [target]):
            return operation(root, target, *args, **kwargs)

    return execute
