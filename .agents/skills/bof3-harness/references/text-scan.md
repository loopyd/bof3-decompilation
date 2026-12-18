# text scan

latch candidate raw-text runs in every subfile (heuristic leads).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
Latch candidate raw-text runs in every subfile (heuristic leads)

Usage: bof3-text scan [OPTIONS] <ARCHIVE>

Arguments:
  <ARCHIVE>  Archive to scan

Options:
      --min-run <MIN_RUN>        Minimum decoded characters that can latch a run [default: 12]
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --class <CLASS>            Restrict to subfiles of one text class; other subfiles are the heuristic ones [possible values: dialogue, battle, heuristic]
      --no-payloads              Search without the payload exclusion (for comparison only)
  -e, --entry <ENTRY>            Restrict to one TOC entry index
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --windows <WINDOWS>        Classified-window registry; a window is a barrier latching must leave alone [default: out/text-windows/registry.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
      --no-windows               Latch without the classified-window check (for comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Request example:

```json
{"argv":["text","scan","out/extracted/BIN/WORLD00/AREA000.EMI","--json"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
