# text extract-corpus

export supported text layouts into a new destination tree.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
Extract supported banks, record names and executable strings into a new tree

Usage: bof3-text extract-corpus [OPTIONS] --output <OUTPUT>

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --root <ROOT>              [default: out/extracted]
      --no-payloads              Search without the payload exclusion (for comparison only)
  -o, --output <OUTPUT>
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Request example:

```json
{"argv":["text","extract-corpus","--root","out/extracted","-o","out/text-export"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
