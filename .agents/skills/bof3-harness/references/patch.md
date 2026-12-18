# patch

list, apply, check or revert target patches.

Owner: `harness.commands.patch` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness patch [-h] [--root ROOT] [--example]
                         {list,apply,check,revert} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
Subcommands:
- `list`: `-h/--help` -> `help` (flag); `--target` -> `target` (str); `--patch` -> `patch` (str); `--status` -> `status` (flag default=False)
- `apply`: `-h/--help` -> `help` (flag); `--target` -> `target` (str); `--patch` -> `patch` (str)
- `check`: `-h/--help` -> `help` (flag); `--target` -> `target` (str); `--patch` -> `patch` (str)
- `revert`: `-h/--help` -> `help` (flag); `--target` -> `target` (str); `--patch` -> `patch` (str)

Request example:

```json
{"argv":["patch","check","--target","pcsx-redux"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
