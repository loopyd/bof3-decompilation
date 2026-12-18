# build

build all lifts, one TARGET, or one TARGET@0xADDRESS.

Owner: `harness.commands.build` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness build [-h] [--example] [selector]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `selector` (positional optional default="all")
- `--example` -> `example` (flag default=False) - print a minimal invocation

Request example:

```json
{"argv":["build","exe/logo@0xADDRESS"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
