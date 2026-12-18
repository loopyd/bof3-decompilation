# plans

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

persistent repository plan management.

Owner: `harness.commands.plans` entry `main` kind `passthrough`.

Fields:
- `plan`
- `review`
- `apply`
- `backup_dir`

Request:

```json
[{"plans":{}}]
```
