# lift status

audit exact/partial/invalid lifts.

Owner: `harness.commands.decomp_status` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness lift status [-h] [--root ROOT] [--example] [--json]
                               [--detail {minimal,normal,full}] [--no-cache]
                               [--coverage-only] [-o OUT]
                               [TARGET ...]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
- `--json` -> `json` (flag default=False) - print JSON; complete unless --detail projects it
- `--detail` -> `detail` (str choices=minimal,normal,full) - output detail; defaults to normal text or full JSON
- `--no-cache` -> `no_cache` (flag default=False) - recompute every lift instead of reusing disposable audit summaries
- `--coverage-only` -> `coverage_only` (flag default=False) - report original coverage without builds or writes
- `-o/--out` -> `out` (Path) - write the complete JSON report
- `targets` (positional optional) - target IDs to check

Request example:

```json
{"argv":["lift","status","exe/logo"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
