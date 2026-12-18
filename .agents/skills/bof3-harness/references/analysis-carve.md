# analysis carve

probe a bin->asm carve in isolation (evidence only).

Owner: `harness.analysis.carve` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness analysis carve [-h] [--name NAME] [--json] [-o OUTPUT]
                                  [--root ROOT] [--example]
                                  selector range
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `selector` (positional required) - TARGET@0xADDRESS (target-qualified)
- `range` (positional required) - START:END file offsets of the carve
- `--name` -> `name` (str) - C identifier for the carved asm range
- `--json` -> `json` (flag default=False)
- `-o/--output` -> `output` (str) - new out/**/*.json report
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation

Request example:

```json
{"argv":["analysis","carve","emi/etc/shop/00@0xADDRESS","0x2C28:0x2D78","--json"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
