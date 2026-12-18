# cleanup

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

remove stale outputs with optional history, evidence and worktree scopes.

Owner: `harness.cleanup.cli` entry `main` kind `passthrough`.

Fields:
- `dry_run` (flag)
- `with_worktrees` (flag)
- `with_session_history` (flag)
- `with_evidence` (flag)
- `all` (flag)

Request:

```json
[{"cleanup":{"dry_run":"true"}}]
```
