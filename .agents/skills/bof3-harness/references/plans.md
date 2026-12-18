# plans

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

persistent repository plan management.

Owner: `harness.commands.plans` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness plans [-h] [--root ROOT] {list,status,consolidate} ...
```
Fields:
Subcommands:
- `list`: `-h/--help` -> `help` (flag)
- `status`: `-h/--help` -> `help` (flag); `plan` (positional optional)
- `consolidate`: `-h/--help` -> `help` (flag); `review` (positional required); `--apply` -> `apply` (flag default=False); `--backup-dir` -> `backup_dir` (Path)

Request:

```json
{"argv":["plans","list"]}
```
