# emi

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## target

preview or create one EMI target.

Owner: `harness.commands.emi_target` entry `main` kind `label`.

Fields:
- `entry` (positional required) - archive slot, for example BIN/BATTLE/BATL_END.EMI#0
- `--apply` -> `apply` (flag default=False) - create the previewed files

Request:

```json
{"argv":["emi","target","BIN/BATTLE/BATL_END.EMI#0"]}
```

## archive

list, extract or repack EMI archives.

Owner: `harness.emi.archive` entry `main` kind `label`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["emi","archive","list","archive.EMI"]}
```
