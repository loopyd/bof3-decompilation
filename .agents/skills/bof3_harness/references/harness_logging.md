# harness.logging
Purpose: unified operational output plus ported llamacpp logging.

- `HarnessLog(stdout=None, stderr=None, receipt=None)` methods: `json(value, *, indent=None, sort_keys=True, end="\n", flush=False)`, `event(kind, payload=None, **fields)`, `text(message="", *, end="\n", flush=False)`, `error(message, *, end="\n", flush=False)`, `warning(...)`, `receipt(result, *, indent=2)`.
- Helpers: `emit_json`, `emit_text`, `emit_error`, `emit_warning`, `emit_receipt`, `get_log`, `set_log`.
- `Logger()` singleton: `configure(settings=None, *, verbosity=None, quiet=False, no_color=False)`, `configure_from_args(args)`, `resolve_level(verbosity=None, *, quiet=False)`, `get(name)`, `set_level(name, level)`, `emit(level, message, *, stream=None, container=None) -> bool`, `enabled(level)`, `use_color`.
- `ColorFormatter(*, use_color)`; `LogSettings(verbosity, quiet, no_color)`; `LogLevel`; `LOG`.
- CLI flags added by `add_logging_arguments(parser)`: `--verbosity {critical,error,warning,info,debug}`, `--quiet`, `--no-color`; env `HARNESS_LOG_LEVEL`, `HARNESS_NO_COLOR`.
Return/error: emit methods return None; Logger.emit returns bool whether emitted; level threshold suppresses lower diagnostics.
