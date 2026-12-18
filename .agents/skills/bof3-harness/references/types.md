# types

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

current type declarations, uses and representation checks.

Owner: `harness.types.cli` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness types [-h] [--example] {list,check} ...
```
Fields:
Subcommands:
- `list`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional required); `--json` -> `json` (flag default=False); `--kind` -> `kind` (str choices=declarations,uses,storage,all default="declarations"); `--limit` -> `limit` (int)
- `check`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional required); `--json` -> `json` (flag default=False); `selectors` (positional optional)

Request:

```json
{"argv":["types","list","exe/logo","--limit","10"]}
```
