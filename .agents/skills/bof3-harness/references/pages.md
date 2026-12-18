# pages

build progress pages or install the main-push hook.

Owner: `harness.pages.cli` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness pages [-h] [--example]
                         {build,preview,publish,pre-push,install-hook} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--example` -> `example` (flag default=False) - print a minimal invocation
Subcommands:
- `build`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `--revision` -> `revision` (str required); `--output` -> `output` (Path required); `--cache` -> `cache` (Path)
- `preview`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `--revision` -> `revision` (str required); `--output` -> `output` (Path required)
- `publish`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `--revision` -> `revision` (str required); `--remote` -> `remote` (str default="origin")
- `pre-push`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `remote` (positional required); `url` (positional required)
- `install-hook`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))

Request example:

```json
{"argv":["pages","install-hook"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
