# setup

prepare repository toolchains.

Owner: `harness.commands.setup` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: setup [-h] [--root ROOT]
             [--component {all,bios,pcsx-redux,psyqo,rz-psxdec,decomp-permuter,textures,audio}]
             [--psyq-archive PSYQ_ARCHIVE] [--psyq-url PSYQ_URL] [--force]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--component` -> `component` (str choices=all,bios,pcsx-redux,psyqo,rz-psxdec,decomp-permuter,textures,audio default="all") - prepare everything or one toolchain component
- `--psyq-archive` -> `psyq_archive` (Path) - PsyQ 4.7 archive under inputs/
- `--psyq-url` -> `psyq_url` (str) - explicit PsyQ 4.7 archive URL
- `--force` -> `force` (flag default=False)

Request example:

```json
{"argv":["setup","--component","pcsx-redux"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
