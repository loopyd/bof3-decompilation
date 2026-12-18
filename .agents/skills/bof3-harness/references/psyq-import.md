# psyq import

stage PsyQ build headers.

Owner: `harness.commands.psyq_import` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness psyq import [-h] [--root ROOT] [--example]
                               [--version VERSION] [--archive ARCHIVE]
                               [--archive-url ARCHIVE_URL] [--dest DEST]
                               [--private-root PRIVATE_ROOT] [--force]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
- `--version` -> `version` (str default="4.7")
- `--archive` -> `archive` (Path)
- `--archive-url` -> `archive_url` (str)
- `--dest` -> `dest` (Path)
- `--private-root` -> `private_root` (Path)
- `--force` -> `force` (flag default=False)

Request example:

```json
{"argv":["psyq","import","--archive","inputs/external/psyq-4.7.zip"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
