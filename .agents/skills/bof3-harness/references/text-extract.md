# text extract

write one text block or raw-text instance as an editable JSON document.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
Write text objects as JSON: one archive, many entries, or all of them

Usage: bof3-text extract [OPTIONS] --output <OUTPUT> <ARCHIVE>

Arguments:
  <ARCHIVE>  Archive to read

Options:
  -o, --output <OUTPUT>          Destination file (single entry) or directory (many)
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
  -e, --entry <ENTRY>            Entry index, comma-separated list, or `all` [default: all]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --layout <LAYOUT>          Select a literal layout when an entry contains more than one [possible values: record-names, inline]
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --class <CLASS>            Restrict to one text class [possible values: dialogue, battle, heuristic]
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --latch <LATCH>            Raw-text instance extent `ENTRY:OFFSET+LENGTH` (heuristic class only)
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Request example:

```json
{"argv":["text","extract","out/extracted/BIN/WORLD00/AREA000.EMI","-o","out/text/AREA000.json"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
