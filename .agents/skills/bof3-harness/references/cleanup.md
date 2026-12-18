# cleanup

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

remove stale outputs with optional history, evidence and worktree scopes.

Owner: `harness.cleanup.cli` entry `main` kind `passthrough`.

Fields:
- `dry_run`
- `with_worktrees`
- `with_session_history`
- `with_evidence`
- `all`

Request:

```json
[{"cleanup":{"dry_run":"true"}}]
```
