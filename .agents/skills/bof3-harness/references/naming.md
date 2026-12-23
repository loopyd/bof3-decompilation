# naming

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

list naming facts or check current identities and consumers.

Owner: `harness.naming.cli` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=profiles,batch,list,check,rename)
Subcommands:
- `profiles`:
  - `limit` (int, default=10)
- `batch`:
  - `plan` (str, required)
  - `jobs` (int, default=4)
  - `json` (flag)
  - `output` (Path)
  - `timings` (flag)
  - `apply` (flag)
  - `capture_pre` (Path)
  - `preview` (Path)
- `list`:
  - `target` (str, required)
  - `json` (flag)
  - `output` (Path)
  - `selectors` (list[str])
  - `offset` (int, default=0)
  - `kind` (str, choices=debt,symbols,identifiers,references,files,all, default='debt')
  - `limit` (int)
- `check`:
  - `target` (str)
  - `json` (flag)
  - `output` (Path)
  - `selectors` (list[str])
  - `preserve_from` (Path)
  - `all` (flag)
  - `targets_file` (str)
  - `summary` (flag)
  - `jobs` (int)
- `rename`:
  - `target` (str, required)
  - `json` (flag)
  - `output` (Path)
  - `old` (str, required)
  - `new` (str, required)
  - `with_target` (list[str], default=[])
  - `dry_run` (flag)
  - `max_files` (int)
  - `max_targets` (int)

Request:

```json
[{"naming":{"command":"list","target":"exe/logo"}}]
```
