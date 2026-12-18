# analysis rz-project

isolated Rizin analyze/status/open.

Owner: `harness.commands.rz_project` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness analysis rz-project [-h] [--root ROOT] [--example]
                                       {open,status,analyze,query} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
Subcommands:
- `open`: `-h/--help` -> `help` (flag); `target` (positional required)
- `status`: `-h/--help` -> `help` (flag); `target` (positional required); `--json` -> `json` (flag default=False)
- `analyze`: `-h/--help` -> `help` (flag); `target` (positional required)
- `query`: `-h/--help` -> `help` (flag); `target` (positional required); `-c/--execute` -> `execute` (str required)

Request example:

```json
{"argv":["analysis","rz-project","analyze","exe/logo"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
