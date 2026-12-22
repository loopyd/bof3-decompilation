# Edit BOF3 text in Rust

Use the `bof3-text` package in `tools/rust/bof3-text/crates/bof3-text`.
The crate imports as `bof3_text`. It borrows original bytes, logical source names
and policy inputs. The caller owns the buffers and all file access.

The [memory editor](../crates/bof3-text/examples/memory_editor.rs) creates an EMI
archive, locates a bank row, finds a phrase, edits the exported document and
checks the resulting bytes. It needs no disc files. Run it from the repository root.

```sh
rustup run 1.98.1 cargo run --offline --locked \
  --manifest-path tools/rust/bof3-text/Cargo.toml \
  --target-dir build/tools/rust/bof3-text \
  --package bof3-text --example memory_editor
```

## Select a row

1. Construct `catalog::Source::new(name, bytes)` for each complete original. Keep
   the name and bytes unchanged throughout an edit. The name is an identifier,
   even when it looks like a path.
2. Inspect `catalog::index(source)` for entry numbers, layout, row counts and
   individual bank parse failures. A valid EMI with no supported layouts returns
   an empty list. A malformed container returns an error.
3. Use `catalog::select(&sources, &selector)` to obtain a checked selection.
   A `catalog::Selector` can constrain `source`, `entry`, `layout`, `bank` and
   `row`. The selection must identify one source and one layout. Select the
   bank explicitly for a row in a two-bank layout. Bank numbers start at zero
   and banked row numbers at one. Literal row numbers are zero-based positions
   in the document, independent of family-specific indexes.
4. Call `analysis::analyze(&selection)`. The result includes the source digest,
   absolute allocation offsets, capacity, commands, operands, terminators,
   trailing strings and shared rows or literal references. Command offsets are
   relative to the row. A bank slot without an allocation has no file offset.
   A trailing segment needs consumer evidence before it can be called a choice.
   Use `analysis::report(source)` for the complete CLI analysis.

`codecs::decode` and `codecs::encode` convert between bank bytes and editable
text. Unmapped bytes use `{byte(0xNN)}`. A complete command can carry zero-valued
operands. `codecs::decode_literal` and `codecs::encode_literal` operate on a
single game character.

## Export and verify

`interchange::export(&selection)` returns a complete UTF-8 JSON document.
The selected bank or row restricts analysis. Export keeps every row of the
layout so references and shared allocations can be checked together.

| Layout | Editable schema | Allocation rule |
| --- | --- | --- |
| `Dialogue`, `Battle` | `bof3.dialogue-text/v3` | Original pointer span including commands and choice strings |
| `RecordNames` | `bof3.record-text/v1` | Twelve-byte GAME equipment and ability fields |
| `MonsterNames` | `bof3.monster-text/v1` | Eight-byte encounter-template fields |
| `Inline` | `bof3.inline-text/v59` | Per-allocation codec, size, format and renderer constraints |
| `ExecutableAscii` | `bof3.executable-text/v19` | Supported US executable strings, original references and final NUL |

Edit only allocated `text` fields. Keep addresses, row order, references, codec,
source digest and fingerprints intact. Each copy of a shared span must encode
the same bytes. Reserve room for the final `{end}` in terminated bank rows.
A zero command operand cannot end a row. Writes stay in the original allocation. See [formats.md](formats.md)
for format directives and the supported layouts.

- `interchange::inspect(json, commands)` checks syntax and codecs without the original.
- `interchange::validate(source, json)` checks the edit against the complete original.
- `interchange::repack(source, json)` returns a new complete file. For several
  documents exported from one original, use `interchange::repack_all(source, &documents)`.
  A conflict rejects the entire edit.
- `verification::verify(source, json, rebuilt)` reconstructs the authorized output
  and compares every byte. Check `matches` and `first_difference`. A mismatch
  yields a completed comparison. An invalid edit yields an error.

`Layout::Heuristic` cannot produce a verified selection. To work with an
explicit raw extent, use `interchange::export_latch(source, entry, extent)`.
The offset is payload-relative. Repacking requires exactly the original encoded
length, with no relocation or padding.

Errors expose `kind()` and `diagnostic()`. Source, entry, bank, affected rows,
file offset and required and available byte counts are included when known.

## Search original bytes

`search::search(&sources, &options)` returns verified hits for a visible phrase.
Use `SearchOptions::selector` to restrict results. Hits never cross independent
rows. `hit.match_offset` and `hit.match_length` give the envelope.
`hit.literal_spans` contains the ordered physical runs, excluding intervening
commands and operands. Language guesses include confidence and reliability.

For corpus search, parse supplied JSON with `discovery::WindowIndex::parse`,
`KnownPayload::parse` and `Vocabulary::parse`. Pass the results to
`discovery::compose` with the desired readability policy. Use `search::build`
or load a retained document with `search::parse`. Pass the same complete source
set and filters to `search::search_index`. It checks the source content and
interpretation before resolving hits. A changed source or policy returns
`ErrorKind::Stale` and leaves the index intact. The caller chooses when to
rebuild. The CLI refreshes during ordinary search, while `build-index --check`
only reports freshness. Rebuild a stale parser registry with `windows` or
`prepare`.

## Native request format

The native adapter calls `interchange::execute` with a typed operation,
the original sources, a UTF-8 request, an editable document when required
and the rebuilt bytes for verification. Use empty slices for unused inputs.

```json
{"schema":"bof3.text-request/v1","source":"memory.EMI","entry":0,"layout":"dialogue","bank":0,"row":1}
```

The layout values are `dialogue`, `battle`, `inline`, `record-names`,
`monster-names` and `executable-ascii`. Search accepts `grep`, `ignore_case`
and `limit`. Validation, repack and verification use the entire layout and
reject row or bank selectors. Select and analyze return `bof3.text-selection/v1`,
search returns `bof3.text-search/v1`, validation returns `bof3.text-validation/v1`
and verification returns `bof3.text-verification/v1`. Export returns the editable
schema above. Repack returns the complete binary source. Diagnostics use
`bof3.text-error/v1`.
