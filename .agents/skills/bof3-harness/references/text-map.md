# text map

map text-versus-data roles across every archive (read-only).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
Map text-versus-data roles across every archive (read-only report, no config edits)

Usage: bof3-text map [OPTIONS]

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --root <ROOT>              Directory walked recursively for EMI archives [default: out/extracted/BIN]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --out <OUT>                Report destination [default: out/text-format/segment-map.json]
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --windows <WINDOWS>        Classified-window registry; a window is a barrier latching must leave alone [default: out/text-windows/registry.json]
      --no-windows               Latch without the classified-window check (for comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Request example:

```json
{"argv":["text","map"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
