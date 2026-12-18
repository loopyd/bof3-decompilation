# lift sweep

measure many clean-C candidate shapes in one call.

Owner: `harness.commands.sweep` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness lift sweep [-h] [--keep-best] [--subprocess] [--example]
                              selector source variants [variants ...]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `selector` (positional required) - TARGET@0xADDRESS
- `source` (positional required) - source file the variants replace
- `variants` (positional required) - candidate clean-C files
- `--keep-best` -> `keep_best` (flag default=False) - leave the best variant installed
- `--subprocess` -> `subprocess` (flag default=False) - force the legacy per-variant subprocess measurement route
- `--example` -> `example` (flag default=False) - print a minimal invocation

Request example:

```json
{"argv":["lift","sweep","exe/logo@0xADDRESS","SRC.c","v1.c","v2.c"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
