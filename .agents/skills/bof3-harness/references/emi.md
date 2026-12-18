# emi

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## target

preview or create one EMI target.

Owner: `harness.commands.emi_target` entry `main` kind `label`.

Usage:
```text
usage: bin/harness emi target [-h] [--apply] [--root ROOT] [--example] entry
```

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

Usage:
```text
Usage: emi-ex [extract] [OPTIONS] <archive.EMI> [index]
       emi-ex pack -o <archive.EMI> [-J [manifest]] <folder>
       emi-ex pack -o <archive.EMI> [-t N] -i <files...>
       emi-ex list <archive.EMI>
       emi-ex replace-entry <archive.EMI> <index> <payload> -o <output.EMI>
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["emi","archive","list","archive.EMI"]}
```
