# plans

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

persistent repository plan management.

Owner: `harness.commands.plans` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=list,status,consolidate)
Subcommands:
- `list`:
  - no fields
- `status`:
  - `plan` (str)
- `consolidate`:
  - `review` (Path, required)
  - `apply` (flag)
  - `backup_dir` (Path)

Request:

```json
[{"plans":{"command":"list"}}]
```
