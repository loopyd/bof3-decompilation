# build prelude

emit or stage the explicit C89 typedef prelude.

Owner: `harness.commands.build_prelude` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness build prelude [-h] [--output OUTPUT] [--json] [--example]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--output` -> `output` (Path)
- `--json` -> `json` (flag default=False)
- `--example` -> `example` (flag default=False) - print a minimal invocation

Request example:

```json
{"argv":["build","prelude","--output","out/include/stdint.h"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
