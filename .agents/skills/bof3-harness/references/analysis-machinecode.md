# analysis machinecode

derive bounded MIPS-I leaf schedules from function bytes.

Owner: `harness.commands.analysis_machinecode` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness analysis machinecode [-h] --address ADDRESS
                                        [--offset OFFSET] [--length LENGTH]
                                        [--member MEMBER]
                                        [--kind {zero-return,empty-return,byte-comparison,all}]
                                        [--json] [--example]
                                        source
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `source` (positional required)
- `--address` -> `address` (_integer required)
- `--offset` -> `offset` (_integer default=0)
- `--length` -> `length` (_integer)
- `--member` -> `member` (str)
- `--kind` -> `kind` (str choices=zero-return,empty-return,byte-comparison,all default="all")
- `--json` -> `json` (flag default=False)
- `--example` -> `example` (flag default=False) - print a minimal invocation

Request example:

```json
{"argv":["analysis","machinecode","out/unit.bin","--address","0x80010000","--length","8","--json"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
