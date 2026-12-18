# macros

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

macro facts and native consumer checks.

Owner: `harness.macros.cli` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness macros [-h] [--example] {list,check} ...
```
Fields:
Subcommands:
- `list`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional required); `--json` -> `json` (flag default=False); `--kind` -> `kind` (str choices=definitions,uses,repetitions,byte-repeats,all default="definitions"); `--limit` -> `limit` (int)
- `check`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional required); `--json` -> `json` (flag default=False); `selectors` (positional optional)

Request:

```json
{"argv":["macros","list","exe/logo","--limit","10"]}
```
