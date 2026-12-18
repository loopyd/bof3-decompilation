# build variants

resolve and stage per-object compiler variants.

Owner: `harness.commands.compiler_variants` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness build variants [-h] {list,install,verify,path} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
Subcommands:
- `list`: `-h/--help` -> `help` (flag); `--no-validate` -> `validate` (flag default=True)
- `install`: `-h/--help` -> `help` (flag); `id` (positional required); `--force` -> `force` (flag default=False)
- `verify`: `-h/--help` -> `help` (flag); `id` (positional required)
- `path`: `-h/--help` -> `help` (flag); `id` (positional required)

Request example:

```json
{"argv":["build","variants","path","gcc-2.7.2-psx"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
