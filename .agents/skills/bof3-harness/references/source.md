# source

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## metadata

list authored function claims or check current native measurements.

Owner: `harness.commands.metadata` entry `main` kind `label`.

Usage:
```text
usage: bin/harness source metadata [-h] {list,check} ...
```
Fields:
Subcommands:
- `list`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional required); `--limit` -> `limit` (int); `--json` -> `json` (flag default=False)
- `check`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional required); `selectors` (positional optional); `--json` -> `json` (flag default=False)

Request:

```json
{"argv":["source","metadata","list","exe/logo","--limit","10"]}
```

## splat

regenerate reviewed segment output.

Owner: `harness.commands.splat` entry `main` kind `label`.

Usage:
```text
usage: bin/harness source splat [-h] [--root ROOT] [--example] [--verbose]
                                target
```
Fields:
- `target` (positional required) - target id, for example exe/logo
- `--verbose` -> `verbose` (flag default=False) - show full Splat output

Request:

```json
{"argv":["source","splat","exe/logo"]}
```

## symbols

map check/normalize, bindings and PsyQ import.

Owner: `harness.commands.symbols` entry `main` kind `label`.

Usage:
```text
usage: bin/harness source symbols [-h] [--root ROOT] [--example]
                                  {normalize,check,baseline,bindings,psyq-bindings,psyq-report,import-psyq}
                                  ...
```
Fields:
Subcommands:
- `normalize`: `-h/--help` -> `help` (flag); `target` (positional optional); `--write` -> `write` (flag default=False)
- `check`: `-h/--help` -> `help` (flag); `target` (positional optional)
- `baseline`: `-h/--help` -> `help` (flag); `--write` -> `write` (flag default=False)
- `bindings`: `-h/--help` -> `help` (flag); `target` (positional optional); `--write` -> `write` (flag default=False)
- `psyq-bindings`: `-h/--help` -> `help` (flag); `target` (positional optional); `--write` -> `write` (flag default=False)
- `psyq-report`: `-h/--help` -> `help` (flag); `target` (positional optional)
- `import-psyq`: `-h/--help` -> `help` (flag); `proposal` (positional required); `selectors` (positional optional); `--all-qualified` -> `all_qualified` (flag default=False); `--write` -> `write` (flag default=False)

Request:

```json
{"argv":["source","symbols","normalize","exe/logo","--write"]}
```

## validate

validate source ownership and generated snapshots.

Owner: `harness.commands.validate_sources` entry `main` kind `label`.

Usage:
```text
usage: bin/harness source validate [-h] [--root ROOT] [-o OUT]
```
Fields:
- `-o/--out` -> `out` (Path) - write a JSON audit report

Request:

```json
{"argv":["source","validate"]}
```
