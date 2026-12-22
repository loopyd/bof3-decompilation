# Text tools and formats

The [Rust library](rust-api.md) edits caller-owned buffers in memory.
The `bof3-text-cli` package provides the `bof3-text` executable used by
`bin/harness text`.

Use `index` to list supported layouts in an EMI archive or executable. Use `analyze` to inspect original allocations, references and command operands. The [format guide](formats.md) distinguishes dialogue and battle banks from record names, inline strings and executable text. `scan` labels unverified candidates as `heuristic`.

For a full extraction, `coverage` accounts for the source tree and `extract-corpus` writes supported records. The text binary links [the graphics range reader](../../bof3-textures/docs/byte-ranges.md) to exclude known graphics. The texture executable is optional.

## Documentation

| Document | Covers |
| --- | --- |
| [rust-api.md](rust-api.md) | Typed selection, command-aware search, JSON schemas and in-memory editing |
| [getting-started.md](getting-started.md) | Build, publish, run, harness integration, environment overrides |
| [commands.md](commands.md) | Every mode, flag, output shape and exit status |
| [formats.md](formats.md) | Dialogue subfile layout, terminators, character and command tables, the JSON codec and the `source` property |
| [logging.md](logging.md) | `-v`..`-vvvv` levels, colour control, JSON logs |
| [development.md](development.md) | Module layout, invariants, how to extend safely, validation commands |

The repository-wide format authority remains
[`docs/specs/formats/dialogue-text.md`](../../../../docs/specs/formats/dialogue-text.md);
these documents describe the tool that implements it.

## Quick start

```sh
mkdir -p out/text
# Prepare search artifacts after extracting the US disc
bin/harness text prepare

# search every extracted archive; phrases can cross game control codes
bin/harness text search --grep "it'll be a good" -i --limit 20

# restrict results and retain source locations in JSON
bin/harness text search --grep McNeil -i --class dialogue --json

# list the text subfiles in an archive
bin/harness text index out/extracted/BIN/WORLD00/AREA000.EMI

# extract to an editable JSON document, edit it, repack to a new archive
bin/harness text extract out/extracted/BIN/WORLD00/AREA000.EMI -o out/text/AREA000.json
$EDITOR out/text/AREA000.json
bin/harness text validate out/text/AREA000.json
bin/harness text pack --original out/extracted/BIN/WORLD00/AREA000.EMI \
    --text out/text/AREA000.json -o out/text/AREA000.EMI
```

Corpus search uses `out/extracted/BIN` and refreshes its retained index when
archive bytes, ownership windows, payload inventory, vocabulary, filter settings
or the texture owner's interpretation change. Each hit names its archive, entry
and containing string’s byte range. Use `--match-offset` for the phrase’s range
and `literal_spans` for its physical bytes without commands. See
[commands.md](commands.md) for filters and [getting-started.md](getting-started.md)
for the Rust build and required local inputs.

`extract` writes the editable JSON document to the output file. Its standard output can contain progress text even with `--json`. Read [logging and JSON](logging.md) before scripting these commands.

## Which checks to run

| Question | Command | Limit |
| --- | --- | --- |
| Which bytes have a known owner? | `windows` and `payloads` | The scanner uses classified ranges and payloads to exclude known data. |
| Does an entry resemble a bank? | `probe ARCHIVE --round-trip` | A structural match alone cannot establish a writable text class. |
| Can the known banks round-trip? | `verify` | Checks dialogue and battle payloads. Use `coverage` for the wider tree. |
| Is the retained index current? | `build-index --check` | Reports stale data without replacing the index. A normal search refreshes stale data. |
| Can an edit fit? | `validate DOCUMENT`, then `pack` with the original | Packing checks source identity, shared allocations and encoded size. |

## Search and edit boundaries

The [qualification filters](../crates/bof3-text/src/qualification/filters.rs) separate classified bytes from heuristic candidates. Vocabulary and frequency can help rank a scan hit. They cannot establish that the game reads it as a string.

`--grep` matches visible text across control commands. It skips command names and operands. Use `--match-offset` for the start of the match and `literal_spans` for its physical bytes. See the [command guide](commands.md) for the output of each search mode.

A row must fit its original allocation, including any choice list. Shared extents must agree. Raw text without a proven allocation must retain its byte length. Use a new destination for each extraction and replacement. Keep the original bytes until verification succeeds.
