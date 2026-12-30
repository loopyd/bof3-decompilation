"""Compact JSON result, receipt and diagnostic emission."""

from __future__ import annotations

import argparse
import json
import logging
import os
import sys
from contextlib import contextmanager
from contextvars import ContextVar
from dataclasses import field
from enum import Enum
from functools import cache
from typing import Any, Mapping, TextIO

from harness.common.models import HarnessRecord, dataclass


class LogLevel(str, Enum):
    """Supported harness logging verbosity levels."""

    CRITICAL = "critical"
    ERROR = "error"
    WARNING = "warning"
    INFO = "info"
    DEBUG = "debug"


DEFAULT_LOG_LEVEL = "INFO"
LEVEL_NAMES = {
    "critical": logging.CRITICAL,
    "error": logging.ERROR,
    "warning": logging.WARNING,
    "info": logging.INFO,
    "debug": logging.DEBUG,
}


class JsonFormatter(logging.Formatter):
    def format(self, record: logging.LogRecord) -> str:
        return json.dumps(
            {
                "level": record.levelname.lower(),
                "source": record.name,
                "message": record.getMessage(),
            },
            separators=(",", ":"),
            ensure_ascii=False,
        )


@dataclass(frozen=True)
class LogSettings(HarnessRecord):
    """Pydantic-validated process logging configuration."""

    verbosity: str | None = None
    quiet: bool = False
    no_color: bool = False


class Logger:
    """Process-wide harness logging configuration (llamacpp Logger port)."""

    _instance: "Logger | None" = None

    def __new__(cls) -> "Logger":
        if cls._instance is None:
            cls._instance = super().__new__(cls)
            cls._instance._level = logging.INFO
            cls._instance._use_color = False
            cls._instance._configured = False
        return cls._instance

    def configure(
        self,
        settings: LogSettings | None = None,
        *,
        verbosity: str | None = None,
        quiet: bool = False,
        no_color: bool = False,
    ) -> None:
        selected = settings or LogSettings(
            verbosity=verbosity, quiet=quiet, no_color=no_color
        )
        handler = logging.StreamHandler()
        handler.setFormatter(JsonFormatter())
        self._level = self.resolve_level(selected.verbosity, quiet=selected.quiet)
        self._use_color = False
        self._configured = True
        root = logging.getLogger()
        root.handlers.clear()
        root.addHandler(handler)
        root.setLevel(self._level)

    @contextmanager
    def isolated(self):
        """Restore the caller's handlers before closing action capture streams."""
        root = logging.getLogger()
        handlers, level = root.handlers[:], root.level
        settings = self._level, self._use_color, self._configured
        try:
            yield
        finally:
            for handler in root.handlers[:]:
                if handler not in handlers:
                    root.removeHandler(handler)
                    handler.close()
            root.handlers[:] = handlers
            root.setLevel(level)
            self._level, self._use_color, self._configured = settings

    def configure_from_args(self, args: argparse.Namespace) -> None:
        self.configure(
            verbosity=getattr(args, "verbosity", None),
            quiet=bool(getattr(args, "quiet", False)),
            no_color=bool(getattr(args, "no_color", False)),
        )

    @property
    def use_color(self) -> bool:
        return self._use_color

    def enabled(self, level: int) -> bool:
        return level >= self._level

    def emit(
        self,
        level: int,
        message: object,
        *,
        stream: TextIO | None = None,
        container: str | None = None,
    ) -> bool:
        """Emit one diagnostic through the configured level/color policy."""
        if not self.enabled(level):
            return False
        target = stream if stream is not None else sys.stderr
        record = logging.LogRecord(
            container or "harness", level, __file__, 0, str(message), (), None
        )
        target.write(JsonFormatter().format(record) + "\n")
        return True

    def get(self, name: str) -> logging.Logger:
        return logging.getLogger(name)

    def resolve_level(
        self, verbosity: str | None = None, *, quiet: bool = False
    ) -> int:
        if quiet:
            return logging.WARNING
        selected = (
            verbosity or os.environ.get("HARNESS_LOG_LEVEL") or DEFAULT_LOG_LEVEL
        ).lower()
        return LEVEL_NAMES.get(selected, logging.DEBUG)

    def set_level(self, name: str, level: int) -> int:
        logger = self.get(name)
        previous = logger.level
        logger.setLevel(level)
        return previous


def add_logging_arguments(parser: argparse.ArgumentParser) -> None:
    """Add shared verbosity/quiet/color options to an argparse parser."""
    parser.add_argument(
        "--verbosity",
        choices=[level.value for level in LogLevel],
        default=None,
        help="diagnostic logging verbosity",
    )
    parser.add_argument(
        "--quiet",
        action="store_true",
        help="raise the logging threshold to warnings",
    )
    parser.add_argument(
        "--no-color",
        action="store_true",
        help="disable colored log diagnostics",
    )


LOG = Logger()


@dataclass(frozen=True)
class LogEvent(HarnessRecord):
    """Pydantic-validated structured JSON event emitted by HarnessLog."""

    kind: str
    payload: Any = None
    fields: Mapping[str, Any] = field(default_factory=dict)

    def to_record(self) -> dict[str, Any]:
        record: dict[str, Any] = {"event": self.kind}
        if isinstance(self.payload, dict):
            record.update(self.payload)
        elif self.payload is not None:
            record["value"] = self.payload
        if self.fields:
            record.update(self.fields)
        return record


class HarnessLog:
    """Single emission path for one harness operation's operational output.

    Results and diagnostics are compact JSON objects. When a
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
        stream.write(
            json.dumps(
                value,
                separators=(",", ":"),
                allow_nan=False,
                ensure_ascii=False,
                sort_keys=sort_keys,
            )
            + end
        )
        if flush:
            stream.flush()

    def event(self, kind: str, payload: Any = None, **fields: Any) -> None:
        """Emit a named JSON event object on stdout."""
        self.json(LogEvent(kind=kind, payload=payload, fields=fields).to_record())

    def error(self, message: object, *, end: str = "\n", flush: bool = False) -> None:
        """Emit an error line on stderr when the configured level admits it."""
        if not LOG.enabled(logging.ERROR):
            return
        LOG.emit(logging.ERROR, message, stream=self.stderr)
        if flush:
            self.stderr.flush()

    def warning(self, message: object, *, end: str = "\n", flush: bool = False) -> None:
        """Emit a warning line on stderr when the configured level admits it."""
        if not LOG.enabled(logging.WARNING):
            return
        LOG.emit(logging.WARNING, message, stream=self.stderr)
        if flush:
            self.stderr.flush()

    def receipt(self, result: dict, *, indent: int = 2) -> None:
        """Write the exact result JSON to the bound receipt stream and stdout."""
        text = (
            json.dumps(result, separators=(",", ":"), allow_nan=False, sort_keys=True)
            + "\n"
        )
        if self._receipt is not None:
            self._receipt.write(text)
            self._receipt.flush()
        self.stdout.write(text)


_DEFAULT = HarnessLog()
_RESULT_SINK = ContextVar("harness_result_sink", default=None)


@cache
def _result_adapter():
    from pydantic import ConfigDict, JsonValue, TypeAdapter

    return TypeAdapter(JsonValue, config=ConfigDict(strict=True, allow_inf_nan=False))


@contextmanager
def collect_results(stream):
    rows = []
    token = _RESULT_SINK.set((stream, rows))
    try:
        yield rows
    finally:
        _RESULT_SINK.reset(token)


def get_log() -> HarnessLog:
    """The process-default operational log."""
    return _DEFAULT


def emit_json(
    value: Any,
    *,
    indent: int | None = None,
    sort_keys: bool = True,
    end: str = "\n",
    flush: bool = False,
) -> None:
    """Emit a JSON object or row through the default log."""
    sink = _RESULT_SINK.get()
    if (
        sink is not None
        and sink[0] is sys.stdout
        and isinstance(value, (dict, list))
        and not (
            isinstance(value, dict)
            and (
                "level" in value
                and "message" in value
                or value.get("event") == "status"
            )
        )
    ):
        try:
            row = _result_adapter().validate_python(value)
        except ValueError:
            pass
        else:
            sink[1].append(row)
            return
    _DEFAULT.json(value, indent=indent, sort_keys=sort_keys, end=end, flush=flush)


def emit_error(message: object, *, end: str = "\n", flush: bool = False) -> None:
    """Emit an error line through the default log."""
    _DEFAULT.error(message, end=end, flush=flush)


def emit_warning(message: object, *, end: str = "\n", flush: bool = False) -> None:
    """Emit a warning line through the default log."""
    _DEFAULT.warning(message, end=end, flush=flush)


def emit_receipt(result: dict, *, indent: int = 2) -> None:
    """Write the exact result JSON through the default log's receipt binding."""
    _DEFAULT.receipt(result, indent=indent)
