# lift next

select the next easiest lift candidate.

Owner: `harness.commands.next_lift` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
usage: bin/harness lift next [-h] [--limit LIMIT] [--json] target

Return the first liftable candidate for a target in one call. Consolidates the
per-lane sequence measured in the fan-out runs: run ``rev-query quick-wins``,
then screen every row's original bytes for ``div``/``break`` trap opcodes,
then take the first survivor. Lanes repeated that loop for up to 8 rows on
every mission.

positional arguments:
  target         target id, e.g. emi/battle/battle/15

options:
  -h, --help     show this help message and exit
  --limit LIMIT  initial rows to screen; the pool doubles while nothing
                 survives
  --json
```

Request example:

```json
{"argv":["lift","next","emi/battle/battle/15"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
