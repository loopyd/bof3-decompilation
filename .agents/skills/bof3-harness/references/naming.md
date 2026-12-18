# naming

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

list naming facts or check current identities and consumers.

Owner: `harness.naming.cli` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness naming [-h] [--example] {batch,list,check,rename} ...
```
Fields:
Subcommands:
- `batch`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `--plan` -> `plan` (str required); `--jobs` -> `jobs` (int default=4); `--json` -> `json` (flag default=False); `--output` -> `output` (Path); `--apply` -> `apply` (flag default=False); `--capture-pre` -> `capture_pre` (Path); `--preview` -> `preview` (Path)
- `list`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional required); `--json` -> `json` (flag default=False); `--output` -> `output` (Path); `--kind` -> `kind` (str choices=debt,symbols,identifiers,references,files,all default="debt"); `--limit` -> `limit` (int)
- `check`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional optional); `--json` -> `json` (flag default=False); `--output` -> `output` (Path); `selectors` (positional optional); `--preserve-from` -> `preserve_from` (Path); `--all` -> `all` (flag default=False); `--targets-file` -> `targets_file` (str); `--summary` -> `summary` (flag default=False); `--jobs` -> `jobs` (int)
- `rename`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `target` (positional required); `old` (positional required); `new` (positional required); `--with` -> `with_target` (str default=[]); `--dry-run` -> `dry_run` (flag default=False); `--max-files` -> `max_files` (int); `--max-targets` -> `max_targets` (int)

Request:

```json
{"argv":["naming","list","emi/battle/battle/15","--limit","10"]}
```
