# audio extract

run Rust audio extract.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness audio [--example]
                         {index,query,map,extract,render,pack,compile,verify}
                         ...
```
Parsed arguments:
- `--example` -> `example` (flag default=False) - print a minimal invocation
- `operation` (positional required choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (positional required)

Request example:

```json
{"argv":["audio","extract","--help"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
