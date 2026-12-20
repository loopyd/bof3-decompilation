# combiner

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

source membership, relationships and native checks.

Owner: `harness.combiner.cli` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=list,check)
Subcommands:
- `list`:
  - `target` (str, required)
  - `json` (flag)
  - `limit` (int)
- `check`:
  - `target` (str, required)
  - `json` (flag)
  - `selectors` (list[str])

Request:

```json
[{"combiner":{"command":"list","target":"exe/logo"}}]
```
