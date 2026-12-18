# audio package

package Rust sources, local crates, lockfiles and licenses.

Owner: `harness.commands.audio` entry `package_main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness audio package [-h] [--example] [output]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--example` -> `example` (flag default=False) - print a minimal invocation
- `output` (positional optional)

Request example:

```json
{"argv":["audio","package","out/bof3-audio-source.zip"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
