"""Unified JSON event/object logging framework for harness output.

Every harness operation emits its operational output through this module:
structured results, findings and receipts as JSON objects and events, status
and human-readable lines as text, and errors and warnings on the error
stream. Routing all operational output through one emission path keeps the
harness uniform and machine-readable. Static help and usage text is not
operational logging and stays with argparse/direct output.

The receipt convention is preserved here: an operation run with ``--output``
(which implies ``--json``) writes the exact result JSON to an exclusively
reserved receipt stream in addition to stdout (see :meth:`HarnessLog.receipt`).
"""

from __future__ import annotations

import json
import sys
from typing import Any, TextIO


class HarnessLog:
    """Single emission path for one harness operation's operational output.

    Structured values leave as JSON objects/events, status and summary lines
    leave as text, and errors and warnings leave on the error stream. When a
    ``receipt`` stream is bound, :meth:`receipt` writes the exact result JSON
    to it as well as to stdout.
    """

    def __init__(
        self,
        stdout: TextIO | None = None,
        stderr: TextIO | None = None,
        receipt: TextIO | None = None,
    ) -> None:
        self._stdout = stdout
        self._stderr = stderr
        self._receipt: TextIO | None = receipt

    @property
    def stdout(self) -> TextIO:
        # Resolve at write time so an installed capture (pytest capsys, a
        # redirected stream) is honored instead of an import-time binding.
        return self._stdout if self._stdout is not None else sys.stdout

    @property
    def stderr(self) -> TextIO:
        return self._stderr if self._stderr is not None else sys.stderr

    @property
    def receipt_stream(self) -> TextIO | None:
        """The bound receipt stream, if any."""
        return self._receipt

    def bind_receipt(self, receipt: TextIO | None) -> "HarnessLog":
        """Return a copy of this log bound to ``receipt``."""
        return HarnessLog(self._stdout, self._stderr, receipt)

    def json(
        self,
        value: Any,
        *,
        indent: int | None = None,
        sort_keys: bool = True,
        end: str = "\n",
        flush: bool = False,
    ) -> None:
        """Emit a JSON object or row (a structured event) on stdout."""
        stream = self.stdout
        stream.write(json.dumps(value, indent=indent, sort_keys=sort_keys) + end)
        if flush:
            stream.flush()

    def event(self, kind: str, payload: Any = None, **fields: Any) -> None:
        """Emit a named JSON event object on stdout."""
        record: dict[str, Any] = {"event": kind}
        if isinstance(payload, dict):
            record.update(payload)
        elif payload is not None:
            record["value"] = payload
        record.update(fields)
        self.json(record)

    def text(
        self, message: object = "", *, end: str = "\n", flush: bool = False
    ) -> None:
        """Emit a human-readable status or summary line on stdout."""
        stream = self.stdout
        stream.write(f"{message}{end}")
        if flush:
            stream.flush()

    def error(self, message: object, *, end: str = "\n", flush: bool = False) -> None:
        """Emit an error line on the error stream."""
        stream = self.stderr
        stream.write(f"{message}{end}")
        if flush:
            stream.flush()

    def warning(self, message: object, *, end: str = "\n", flush: bool = False) -> None:
        """Emit a warning line on the error stream."""
        stream = self.stderr
        stream.write(f"{message}{end}")
        if flush:
            stream.flush()

    def receipt(self, result: dict, *, indent: int = 2) -> None:
        """Write the exact result JSON to the bound receipt stream and stdout."""
        text = json.dumps(result, indent=indent, sort_keys=True) + "\n"
        if self._receipt is not None:
            self._receipt.write(text)
            self._receipt.flush()
        self.stdout.write(text)


_DEFAULT = HarnessLog()


def get_log() -> HarnessLog:
    """The process-default operational log."""
    return _DEFAULT


def set_log(log: HarnessLog) -> None:
    """Install the process-default operational log."""
    global _DEFAULT
    _DEFAULT = log


def emit_json(
    value: Any,
    *,
    indent: int | None = None,
    sort_keys: bool = True,
    end: str = "\n",
    flush: bool = False,
) -> None:
    """Emit a JSON object or row through the default log."""
    _DEFAULT.json(value, indent=indent, sort_keys=sort_keys, end=end, flush=flush)


def emit_text(message: object = "", *, end: str = "\n", flush: bool = False) -> None:
    """Emit a human-readable line through the default log."""
    _DEFAULT.text(message, end=end, flush=flush)


def emit_error(message: object, *, end: str = "\n", flush: bool = False) -> None:
    """Emit an error line through the default log."""
    _DEFAULT.error(message, end=end, flush=flush)


def emit_warning(message: object, *, end: str = "\n", flush: bool = False) -> None:
    """Emit a warning line through the default log."""
    _DEFAULT.warning(message, end=end, flush=flush)


def emit_receipt(result: dict, *, indent: int = 2) -> None:
    """Write the exact result JSON through the default log's receipt binding."""
    _DEFAULT.receipt(result, indent=indent)
