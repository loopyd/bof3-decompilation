# text search

search the retained corpus text index.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
Search the retained corpus text index over every archive

Usage: bof3-text search [OPTIONS]

Options:
      --index <INDEX>            Index artifact to query [default: out/text-index/index.json]
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --root <ROOT>              Directory the index was built from, for the freshness check [default: out/extracted/BIN]
      --grep <GREP>              Text to find. Control commands and their operands are transparent, so a phrase may span a command and raw command bytes are never matched
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
  -i, --ignore-case              Match ASCII letters case-insensitively
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --class <CLASS>            Restrict to one text class [possible values: dialogue, battle, heuristic]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
      --script <SCRIPT>          Restrict to one Unicode script, e.g. `Latin`
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
      --language <LANGUAGE>      Restrict to one language code reported as reliable, e.g. `eng`
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
  -e, --entry <ENTRY>            Restrict to one TOC entry index
      --json                     Emit JSON for command output and for log records
      --archive <ARCHIVE>        Restrict to archives whose relative path contains this text
      --limit <LIMIT>            Report at most this many hits; 0 reports every hit [default: 0]
      --match-offset             Report the match start instead of the start of the containing string
      --windows <WINDOWS>        Classified-window registry, used when the index has to be regenerated [default: out/text-windows/registry.json]
      --no-windows               Regenerate without the classified-window check (for comparison only)
      --verify-entries           Resolve every selected instance against its archive and prove it reproduces; an integrity check for the index, not a text search
  -h, --help                     Print help
```

Request example:

```json
{"argv":["text","search","--grep","spring"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
