# cleanup

remove stale outputs with optional history, evidence and worktree scopes.

Owner: `harness.cleanup.cli` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness cleanup [-h] [--root ROOT] [--example] [--dry-run]
                           [--with-worktrees] [--with-session-history]
                           [--with-evidence] [--all]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
- `--dry-run` -> `dry_run` (flag default=False) - print operations without writes
- `--with-worktrees` -> `with_worktrees` (flag default=False) - include clean, merged, inactive local linked worktrees
- `--with-session-history` -> `with_session_history` (flag default=False) - include inactive session history older than 24 hours
- `--with-evidence` -> `with_evidence` (flag default=False) - include eligible historical out/ evidence older than 24 hours
- `--all` -> `all` (flag default=False) - include all optional categories, retaining safeguards

Request example:

```json
{"argv":["cleanup","--dry-run"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
