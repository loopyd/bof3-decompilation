# combiner

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

list invocation_families by target, definition and compiler profile; review variant_candidates and source_members; check native consumers with explicit selectors.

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
