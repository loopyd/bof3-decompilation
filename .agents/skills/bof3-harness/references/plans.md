# plans

persistent repository plan management.

Owner: `harness.commands.plans` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness plans [-h] [--root ROOT] {list,status,consolidate} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
Subcommands:
- `list`: `-h/--help` -> `help` (flag)
- `status`: `-h/--help` -> `help` (flag); `plan` (positional optional)
- `consolidate`: `-h/--help` -> `help` (flag); `review` (positional required); `--apply` -> `apply` (flag default=False); `--backup-dir` -> `backup_dir` (Path)

Request example:

```json
{"argv":["plans","list"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
