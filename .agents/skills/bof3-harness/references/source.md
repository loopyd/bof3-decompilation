# source

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## metadata

list authored function claims or check current native measurements.

Owner: `harness.commands.metadata` entry `main` kind `label`.

Fields:
- `target`
- `limit`
- `json`
- `selectors`

Request:

```json
[{"source metadata":{}}]
```

## splat

regenerate reviewed segment output.

Owner: `harness.commands.splat` entry `main` kind `label`.

Fields:
- `target`
- `verbose`

Request:

```json
[{"source splat":{"target":"exe/logo"}}]
```

## symbols

map check/normalize, bindings and PsyQ import.

Owner: `harness.commands.symbols` entry `main` kind `label`.

Fields:
- `target`
- `write`
- `proposal`
- `selectors`
- `all_qualified`

Request:

```json
[{"source symbols":{}}]
```

## validate

validate source ownership and generated snapshots.

Owner: `harness.commands.validate_sources` entry `main` kind `label`.

Fields:
- `out`

Request:

```json
[{"source validate":{"out":"value"}}]
```
