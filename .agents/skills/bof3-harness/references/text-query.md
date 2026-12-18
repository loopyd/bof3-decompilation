# text query

list, search or scan text; --class heuristic searches raw-text instances.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
List or search verified banks and literal allocations

Usage: bof3-text query [OPTIONS] <ARCHIVE>

Arguments:
  <ARCHIVE>  Source file to read

Options:
  -e, --entry <ENTRY>            Entry index, comma-separated list, or `all` [default: all]
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --class <CLASS>            Restrict to one text class [possible values: dialogue, battle, heuristic]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --grep <GREP>              Text to find. Control commands and their operands are transparent, so a phrase may span a command and raw command bytes are never matched
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
  -i, --ignore-case              Match ASCII letters case-insensitively
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --commands                 Print a command-usage histogram instead of rows
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
      --match-offset             Report the match start instead of the start of the containing string
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --windows <WINDOWS>        Classified-window registry; a window is a barrier latching must leave alone [default: out/text-windows/registry.json]
      --json                     Emit JSON for command output and for log records
      --no-windows               Latch without the classified-window check (for comparison only)
  -h, --help                     Print help
```

Request example:

```json
{"argv":["text","query","out/extracted/BIN/WORLD00/AREA000.EMI","--grep","McNeil"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
