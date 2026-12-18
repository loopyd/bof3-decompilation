# source metadata

list authored function claims or check current native measurements.

Owner: `harness.commands.metadata` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness source metadata [-h] {list,check} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
Subcommands:
- `list`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `target` (positional required); `--limit` -> `limit` (int); `--json` -> `json` (flag default=False)
- `check`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `target` (positional required); `selectors` (positional optional); `--json` -> `json` (flag default=False)

Request example:

```json
{"argv":["source","metadata","list","exe/logo","--limit","10"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
