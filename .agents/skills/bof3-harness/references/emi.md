# emi

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## target

preview or create one EMI target.

Owner: `harness.commands.emi_target` entry `main` kind `label`.

Fields:
- `entry` (str, required)
- `apply` (flag)

Request:

```json
[{"emi target":{"entry":"BIN/BATTLE/BATL_END.EMI#0"}}]
```

## archive

list, extract or repack EMI archives.

Owner: `harness.emi.archive` entry `main` kind `label`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"emi archive":{"arguments":["list","archive.EMI"]}}]
```
