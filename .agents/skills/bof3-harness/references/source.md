# source

`ActionInput`/`ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## metadata

list authored function claims or check current native measurements.

Owner: `harness.commands.metadata` entry `main` kind `label`.

Fields:
- `command` (str, required, choices=list,check)
Subcommands:
- `list`:
  - `target` (str, required)
  - `limit` (int)
  - `json` (flag)
- `check`:
  - `target` (str, required)
  - `selectors` (list[str])
  - `json` (flag)

Request:

```json
[{"source metadata":{"command":"list","target":"exe/logo"}}]
```

## splat

regenerate reviewed segment output.

Owner: `harness.commands.splat` entry `main` kind `label`.

Fields:
- `target` (str, required)
- `verbose` (flag)

Request:

```json
[{"source splat":{"target":"exe/logo"}}]
```

## symbols

map check/normalize, bindings and PsyQ import.

Owner: `harness.commands.symbols` entry `main` kind `label`.

Fields:
- `command` (str, required, choices=normalize,check,preflight,baseline,bindings,psyq-report,import-psyq)
Subcommands:
- `normalize`:
  - `target` (str)
  - `write` (flag)
- `check`:
  - `target` (str)
- `preflight`:
  - `target` (str)
  - `source` (str)
  - `json` (flag)
- `baseline`:
  - `write` (flag)
- `bindings`:
  - `target` (str)
  - `write` (flag)
  - `check` (flag)
- `psyq-report`:
  - `target` (str)
- `import-psyq`:
  - `proposal` (Path, required)
  - `selectors` (list[str])
  - `all_qualified` (flag)
  - `write` (flag)

Request:

```json
[{"source symbols":{"command":"check","target":"exe/logo"}}]
```

## validate

validate source ownership and generated snapshots.

Owner: `harness.commands.validate_sources` entry `main` kind `label`.

Fields:
- `out` (Path)

Request:

```json
[{"source validate":{"out":"out/validation.json"}}]
```
