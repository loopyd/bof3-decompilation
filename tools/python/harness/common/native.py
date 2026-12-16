"""Execution helper for repository-owned native tool adapters."""

from __future__ import annotations

import errno
import os
from collections.abc import Sequence
from typing import NoReturn

from harness.logging import emit_error


def exec_tool(executable: str, argv: Sequence[str]) -> NoReturn:
    """Replace this process with ``executable`` and never return.

    Mirrors POSIX ``exec``: a PATH search applies to names without a slash, a
    missing executable exits 127, and an existing-but-not-executable target
    exits 126.  The shell convention is preserved so migrated native commands
    keep the retired wrappers' launch-failure statuses.
    """

    try:
        os.execvp(executable, [executable, *argv])
    except OSError as error:
        status = 127 if error.errno == errno.ENOENT else 126
        emit_error(f"{executable}: {error.strerror}")
        raise SystemExit(status) from error
