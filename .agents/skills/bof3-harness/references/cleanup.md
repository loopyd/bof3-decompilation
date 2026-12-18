# cleanup

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

remove stale outputs with optional history, evidence and worktree scopes.

Owner: `harness.cleanup.cli` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness cleanup [-h] [--root ROOT] [--example] [--dry-run]
                           [--with-worktrees] [--with-session-history]
                           [--with-evidence] [--all]
```

Fields:
- `--dry-run` -> `dry_run` (flag default=False) - print operations without writes
- `--with-worktrees` -> `with_worktrees` (flag default=False) - include clean, merged, inactive local linked worktrees
- `--with-session-history` -> `with_session_history` (flag default=False) - include inactive session history older than 24 hours
- `--with-evidence` -> `with_evidence` (flag default=False) - include eligible historical out/ evidence older than 24 hours
- `--all` -> `all` (flag default=False) - include all optional categories, retaining safeguards

Request:

```json
{"argv":["cleanup","--dry-run"]}
```
