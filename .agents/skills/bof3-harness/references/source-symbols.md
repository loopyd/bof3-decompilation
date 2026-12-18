# source symbols

map check/normalize, bindings and PsyQ import.

Owner: `harness.commands.symbols` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness source symbols [-h] [--root ROOT] [--example]
                                  {normalize,check,baseline,bindings,psyq-bindings,psyq-report,import-psyq}
                                  ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
Subcommands:
- `normalize`: `-h/--help` -> `help` (flag); `target` (positional optional); `--write` -> `write` (flag default=False)
- `check`: `-h/--help` -> `help` (flag); `target` (positional optional)
- `baseline`: `-h/--help` -> `help` (flag); `--write` -> `write` (flag default=False)
- `bindings`: `-h/--help` -> `help` (flag); `target` (positional optional); `--write` -> `write` (flag default=False)
- `psyq-bindings`: `-h/--help` -> `help` (flag); `target` (positional optional); `--write` -> `write` (flag default=False)
- `psyq-report`: `-h/--help` -> `help` (flag); `target` (positional optional)
- `import-psyq`: `-h/--help` -> `help` (flag); `proposal` (positional required); `selectors` (positional optional); `--all-qualified` -> `all_qualified` (flag default=False); `--write` -> `write` (flag default=False)

Request example:

```json
{"argv":["source","symbols","normalize","exe/logo","--write"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
