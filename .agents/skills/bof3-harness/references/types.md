# types

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

current type declarations, uses and representation checks.

Owner: `harness.types.cli` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=list,check)
Subcommands:
- `list`:
  - `target` (str, required)
  - `json` (flag)
  - `kind` (str, choices=declarations,uses,storage,all, default='declarations')
  - `limit` (int)
- `check`:
  - `target` (str, required)
  - `json` (flag)
  - `selectors` (list[str])

Request:

```json
[{"types":{"command":"list","target":"exe/logo"}}]
```
