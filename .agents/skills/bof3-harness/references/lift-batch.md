# lift batch

select disjoint lift lanes with the data-head and SDK screens.

Owner: `harness.commands.lift_batch` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
usage: bin/harness lift batch [-h] [--limit LIMIT] [--pool POOL]
                              [--exclude EXCLUDE] [--json]

Select a batch of lift lanes across targets with the measured screens. ``lift
next`` answers one target. Campaign runs need ten disjoint targets per wave,
and two failure classes are cheap to reject before a lane starts: an in-
payload code-pointer run at the candidate address (a data head, not a
function) and an address that the SDK map already owns. Lanes come out as
``{key, target, refs}``, ready for ``.pi/workflows/bof3-lift-lanes.js``.

options:
  -h, --help         show this help message and exit
  --limit LIMIT      lanes to return (default: 10)
  --pool POOL        unlifted rows to consider before giving up (default: 400)
  --exclude EXCLUDE  selector to skip; repeat for several
  --json
```

Request example:

```json
{"argv":["lift","batch","--limit","10","--json"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
