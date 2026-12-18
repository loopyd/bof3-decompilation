# lift clone

generate a self-contained clone of a byte-identical duplicate lift.

Owner: `harness.commands.clone` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness lift clone [-h] --from SOURCE [--name NAME] [--apply]
                              [--json] [-o OUTPUT] [--root ROOT] [--example]
                              selector
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `selector` (positional required) - clone selector TARGET@0xADDRESS
- `--from` -> `source` (str required) - representative lifted source or TARGET@0xADDRESS; grouped sources require the selector
- `--name` -> `name` (str) - clone function name (default func_<ADDR>)
- `--apply` -> `apply` (flag default=False) - write the wiring and keep it only on a gate PASS
- `--json` -> `json` (flag default=False)
- `-o/--output` -> `output` (str) - write the generated source here
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation

Request example:

```json
{"argv":["lift","clone","emi/bmagic/magic003/03@0xADDRESS","--from","src/bof3/battle/clearSharedWorkCells.c","--json"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
