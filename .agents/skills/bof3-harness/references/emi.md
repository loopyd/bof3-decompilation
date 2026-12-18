# emi

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## target

preview or create one EMI target.

Owner: `harness.commands.emi_target` entry `main` kind `label`.

Fields:
- `entry`
- `apply`

Request:

```json
[{"emi target":{"entry":"value"}}]
```

## archive

list, extract or repack EMI archives.

Owner: `harness.emi.archive` entry `main` kind `label`.

Fields:

Request:

```json
[{"emi archive":{}}]
```
