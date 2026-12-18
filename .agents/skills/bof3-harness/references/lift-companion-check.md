# lift companion-check

gate a lift through a declared EMI companion call.

Owner: `harness.commands.companion_check` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness lift companion-check [-h] [--root ROOT] function
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `function` (positional required) - TARGET@0xADDRESS; EMI targets may use BIN/FAMILY/ARCHIVE.EMI#INDEX@0xADDRESS
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))

Request example:

```json
{"argv":["lift","companion-check","exe/logo@0xADDRESS"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
