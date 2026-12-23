# macros

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

Whole-function cutoff: ≥90%. Review [selection](../../bof3-macros/references/selection.md) before extraction. Similarity is not native proof.

inspect definitions and uses; byte-repeats reports whole-function similarity and ordinal_stems alongside blocks. Check consumers separately from native gates.

Owner: `harness.macros.cli` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=list,check)
Subcommands:
- `list`:
  - `target` (str, required)
  - `json` (flag)
  - `defer_refresh` (flag)
  - `kind` (str, choices=definitions,uses,repetitions,byte-repeats,all, default='definitions')
  - `limit` (int)
  - `member` (str)
- `check`:
  - `target` (str, required)
  - `json` (flag)
  - `defer_refresh` (flag)
  - `selectors` (list[str])

Request:

```json
[{"macros":{"command":"list","target":"exe/logo"}}]
```
