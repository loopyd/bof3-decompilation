# types

current type declarations, uses and representation checks.

Owner: `harness.types.cli` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness types [-h] [--example] {list,check} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--example` -> `example` (flag default=False) - print a minimal invocation
Subcommands:
- `list`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `target` (positional required); `--json` -> `json` (flag default=False); `--kind` -> `kind` (str choices=declarations,uses,storage,all default="declarations"); `--limit` -> `limit` (int)
- `check`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `target` (positional required); `--json` -> `json` (flag default=False); `selectors` (positional optional)

Request example:

```json
{"argv":["types","list","exe/logo","--limit","10"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
