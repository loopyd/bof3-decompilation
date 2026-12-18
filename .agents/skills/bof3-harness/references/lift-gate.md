# lift gate

run the combined per-selector native gates.

Owner: `harness.commands.gate` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness lift gate [-h] [--target TARGET_ID] [--naming-check FILE]
                             [--example]
                             [selectors ...]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `selectors` (positional optional) - TARGET@0xADDRESS selectors; the legacy form appends the target id
- `--target` -> `target_id` (str) - target id; required for multiple selectors so target stages run once
- `--naming-check` -> `naming_check` (Path) - use every affected function record from this saved naming check, including discovered callers
- `--example` -> `example` (flag default=False) - print a minimal invocation

Request example:

```json
{"argv":["lift","gate","exe/logo@0xADDRESS"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
