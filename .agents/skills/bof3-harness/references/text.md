# text

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## coverage

account for complete extracted inputs and unresolved text coverage.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
Account for every extracted file and EMI payload, preserving unresolved coverage

Usage: bof3-text coverage [OPTIONS]

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --root <ROOT>              Complete extracted disc tree, including executable and non-EMI files [default: out/extracted]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --strict                   Fail after reporting if any source or range remains unresolved
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","coverage","--root","out/extracted","--strict"]}
```

## extract-corpus

export supported text layouts into a new destination tree.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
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

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","extract-corpus","--root","out/extracted","-o","out/text-export"]}
```

## analyze

describe original text allocations, commands and shared references.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
Describe original allocations, encoded commands, and shared references

Usage: bof3-text analyze [OPTIONS] <ARCHIVE>

Arguments:
  <ARCHIVE>  

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","analyze","out/extracted/BIN/WORLD00/AREA000.EMI"]}
```

## prepare

prepare corpus search artifacts from extracted US archives.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
Prepare corpus search artifacts from extracted US archives

Usage: bof3-text prepare [OPTIONS]

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --root <ROOT>              Directory containing extracted archives [default: out/extracted/BIN]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --targets <TARGETS>        Target configuration containing reviewed textbin records [default: config/targets/emi]
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --out-dir <OUT_DIR>        Parent directory for the text artifact directories [default: out]
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","prepare","--root","out/extracted/BIN"]}
```

## index

list the text subfiles of an EMI archive and their classes.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
List supported text layouts in an EMI archive or PS-X executable

Usage: bof3-text index [OPTIONS] <ARCHIVE>

Arguments:
  <ARCHIVE>  Archive to inspect

Options:
      --class <CLASS>            Restrict to one text class [possible values: dialogue, battle, heuristic]
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
  -e, --entry <ENTRY>            Restrict to one TOC entry index
      --no-payloads              Search without the payload exclusion (for comparison only)
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","index","out/extracted/BIN/WORLD00/AREA000.EMI"]}
```

## extract

write one text block or raw-text instance as an editable JSON document.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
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

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","extract","out/extracted/BIN/WORLD00/AREA000.EMI","-o","out/text/AREA000.json"]}
```

## validate

check an edited dialogue text document.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
Check one JSON text-object document

Usage: bof3-text validate [OPTIONS] <DOCUMENT>

Arguments:
  <DOCUMENT>  Document to check

Options:
      --commands                 Print one summary line per non-empty row
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","validate","out/text/AREA000.json"]}
```

## scan

latch candidate raw-text runs in every subfile (heuristic leads).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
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

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","scan","out/extracted/BIN/WORLD00/AREA000.EMI","--json"]}
```

## probe

probe every subfile for text-bank structure.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
Probe every subfile of an archive for text-bank structure, whatever its class

Usage: bof3-text probe [OPTIONS] <ARCHIVE>

Arguments:
  <ARCHIVE>  Archive to probe

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --round-trip               Also try an unedited round trip and report whether it reproduces the payload
      --no-payloads              Search without the payload exclusion (for comparison only)
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","probe","out/extracted/BIN/WORLD00/AREA000.EMI","--round-trip"]}
```

## windows

build the classified-window registry.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
Build the classified-window registry: the byte ranges an existing owner already accounts for

Usage: bof3-text windows [OPTIONS]

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --root <ROOT>              Directory of extracted archives [default: out/extracted/BIN]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --targets <TARGETS>        Target configuration root holding the reviewed records [default: config/targets/emi]
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --out <OUT>                Registry to write [default: out/text-windows/registry.json]
      --json                     Print the summary as JSON instead of a table
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","windows","--root","out/extracted/BIN"]}
```

## vocabulary

derive the readability vocabulary from the verified rows.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
Derive the readability vocabulary from the verified rows (the artifact the rule reads)

Usage: bof3-text vocabulary [OPTIONS]

Options:
      --index <INDEX>            Index holding the verified rows the words come from [default: out/text-index/index.json]
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --out <OUT>                Where to write the vocabulary [default: out/text-vocabulary/vocabulary.json]
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","vocabulary"]}
```

## readability

apply the readability rule to text (a calibration diagnostic).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
Apply the readability rule to text and report the verdicts (a calibration diagnostic)

Usage: bof3-text readability [OPTIONS]

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --text <TEXT>              Text to judge, repeatable. With none, every verified row's reading from the index
      --index <INDEX>            Index holding the verified rows to judge when no text is given [default: out/text-index/index.json]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","readability","--text","Worker CTTTT"]}
```

## payloads

list the payloads the inventory identifies, per archive.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
List the payloads the inventory identifies, per archive, for the registry generator

Usage: bof3-text payloads [OPTIONS]

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --root <ROOT>              Directory of extracted archives [default: out/extracted/BIN]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","payloads","--root","out/extracted/BIN"]}
```

## verify

round-trip every text subfile of a known class.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
```text
Round-trip every text subfile of a known class across the corpus

Usage: bof3-text verify [OPTIONS]

Options:
      --payloads <PAYLOADS>      Payload inventory: families known not to be text, skipped before they are parsed [default: out/text-payloads/inventory.json]
      --root <ROOT>              Directory walked recursively for EMI archives [default: out/extracted/BIN]
      --no-payloads              Search without the payload exclusion (for comparison only)
      --no-readable              Report every candidate the scanner forms, without the readability floor (comparison only)
      --vocabulary <VOCABULARY>  Vocabulary the readability rule checks its words against [default: out/text-vocabulary/vocabulary.json]
      --no-vocabulary            Report words without checking them against the vocabulary (comparison only)
  -v, --verbose...               Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
  -n, --no-color                 Disable coloured output (also honours NO_COLOR)
      --json                     Emit JSON for command output and for log records
  -h, --help                     Print help
```

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","verify"]}
```

## map

map text-versus-data roles across every archive (read-only).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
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

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","map"]}
```

## build-index

build or check the retained corpus text index.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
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

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","build-index"]}
```

## search

search the retained corpus text index.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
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

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","search","--grep","spring"]}
```

## pack

repack an edited JSON document into a separate EMI output.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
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

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","pack","--original","out/extracted/BIN/WORLD00/AREA000.EMI","--text","out/text/AREA000.json","-o","out/text/AREA000.EMI"]}
```

## query

list, search or scan text; --class heuristic searches raw-text instances.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Usage:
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

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","query","out/extracted/BIN/WORLD00/AREA000.EMI","--grep","McNeil"]}
```
