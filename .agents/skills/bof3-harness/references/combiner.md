# combiner

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

source membership, relationships and native checks.

Owner: `harness.combiner.cli` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness combiner [-h] [--example] {list,check} ...
```
Fields:
Subcommands:
- `list`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional required); `--json` -> `json` (flag default=False); `--limit` -> `limit` (int)
- `check`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional required); `--json` -> `json` (flag default=False); `selectors` (positional optional)

Request:

```json
{"argv":["combiner","list","exe/logo","--limit","10"]}
```
