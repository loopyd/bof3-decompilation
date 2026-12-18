# text pack

repack an edited JSON document into a separate EMI output.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
Repack edited text objects into a separate EMI or supported executable output

Usage: bof3-text pack [OPTIONS] --original <ORIGINAL> --text <TEXT> --output <OUTPUT>

Options:
      --original <ORIGINAL>      Original archive the documents came from
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --text <TEXT>              Edited document (single entry) or directory of `<entry>.json` files
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
  -o, --output <OUTPUT>          Destination archive (created; never overwritten)
  -e, --entry <ENTRY>            Entry index, comma-separated list, or `all` [default: all]
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --class <CLASS>            Restrict to one text class [possible values: dialogue, battle, heuristic]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
      --latch <LATCH>            Raw-text instance extent `ENTRY:OFFSET+LENGTH` (heuristic class only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Request example:

```json
{"argv":["text","pack","--original","out/extracted/BIN/WORLD00/AREA000.EMI","--text","out/text/AREA000.json","-o","out/text/AREA000.EMI"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
