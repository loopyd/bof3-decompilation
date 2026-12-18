# audio build

Cargo build; optionally run a Rust audio operation.

Owner: `harness.commands.audio` entry `build_main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness audio build [-h] [--example] ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--example` -> `example` (flag default=False) - print a minimal invocation
- `arguments` (positional required)

Request example:

```json
{"argv":["audio","build"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
