# patch

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

list, apply, check or revert target patches.

Owner: `harness.commands.patch` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness patch [-h] [--root ROOT] [--example]
                         {list,apply,check,revert} ...
```
Fields:
Subcommands:
- `list`: `-h/--help` -> `help` (flag); `--target` -> `target` (str); `--patch` -> `patch` (str); `--status` -> `status` (flag default=False)
- `apply`: `-h/--help` -> `help` (flag); `--target` -> `target` (str); `--patch` -> `patch` (str)
- `check`: `-h/--help` -> `help` (flag); `--target` -> `target` (str); `--patch` -> `patch` (str)
- `revert`: `-h/--help` -> `help` (flag); `--target` -> `target` (str); `--patch` -> `patch` (str)

Request:

```json
{"argv":["patch","check","--target","pcsx-redux"]}
```
