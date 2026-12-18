# text build-index

build or check the retained corpus text index.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
Build or check the retained corpus text index over many archives

Usage: bof3-text build-index [OPTIONS]

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --root <ROOT>              Directory walked recursively for EMI archives and PS-X executables [default: out/extracted/BIN]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --out <OUT>                Index artifact to write, or to check when `--check` is given [default: out/text-index/index.json]
      --check                    Only report whether the existing index still matches the inputs; never write
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --force                    Rebuild even when the index is already fresh
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
      --windows <WINDOWS>        Classified-window registry; a window is a barrier latching must leave alone [default: out/text-windows/registry.json]
      --no-windows               Latch without the classified-window check (for comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Request example:

```json
{"argv":["text","build-index"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
