# macros

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

macro facts and native consumer checks.

Owner: `harness.macros.cli` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=list,check)
Subcommands:
- `list`:
  - `target` (str, required)
  - `json` (flag)
  - `kind` (str, choices=definitions,uses,repetitions,byte-repeats,all, default='definitions')
  - `limit` (int)
- `check`:
  - `target` (str, required)
  - `json` (flag)
  - `selectors` (list[str])

Request:

```json
[{"macros":{"command":"list","target":"exe/logo"}}]
```
