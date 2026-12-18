# combiner

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

source membership, relationships and native checks.

Owner: `harness.combiner.cli` entry `main` kind `passthrough`.

Fields:
Subcommands:
- `list`: `target` (positional required); `--json` -> `json` (flag default=False); `--limit` -> `limit` (int)
- `check`: `target` (positional required); `--json` -> `json` (flag default=False); `selectors` (positional optional)

Request:

```json
{"argv":["combiner","list","exe/logo","--limit","10"]}
```
