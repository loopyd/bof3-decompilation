# naming

list naming facts or check current identities and consumers.

Owner: `harness.naming.cli` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness naming [-h] [--example] {batch,list,check,rename} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--example` -> `example` (flag default=False) - print a minimal invocation
Subcommands:
- `batch`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `--plan` -> `plan` (str required); `--jobs` -> `jobs` (int default=4); `--json` -> `json` (flag default=False); `--output` -> `output` (Path); `--apply` -> `apply` (flag default=False); `--capture-pre` -> `capture_pre` (Path); `--preview` -> `preview` (Path)
- `list`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `target` (positional required); `--json` -> `json` (flag default=False); `--output` -> `output` (Path); `--kind` -> `kind` (str choices=debt,symbols,identifiers,references,files,all default="debt"); `--limit` -> `limit` (int)
- `check`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `target` (positional optional); `--json` -> `json` (flag default=False); `--output` -> `output` (Path); `selectors` (positional optional); `--preserve-from` -> `preserve_from` (Path); `--all` -> `all` (flag default=False); `--targets-file` -> `targets_file` (str); `--summary` -> `summary` (flag default=False); `--jobs` -> `jobs` (int)
- `rename`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple')); `target` (positional required); `old` (positional required); `new` (positional required); `--with` -> `with_target` (str default=[]); `--dry-run` -> `dry_run` (flag default=False); `--max-files` -> `max_files` (int); `--max-targets` -> `max_targets` (int)

Request example:

```json
{"argv":["naming","list","emi/battle/battle/15","--limit","10"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
