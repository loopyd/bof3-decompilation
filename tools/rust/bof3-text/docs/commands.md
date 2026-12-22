# Text commands

Use the [build instructions](getting-started.md) for `bof3-text`. From the
checkout, `bin/harness text COMMAND` runs the corresponding CLI command.
The examples use the standalone executable in one Bash session. Start from
the repository root with your extracted US disc and an unused work directory.

```bash
tool=build/tools/rust/bof3-text/release/bof3-text
root=out/extracted
area="$root/BIN/WORLD00/AREA000.EMI"
work=out/text-guide
mkdir -p "$work"
```

Use `"$tool" --version` to check the installed version and
`"$tool" COMMAND --help` for the full option list. Exit status 0 means
success, 1 signals a failed check or operation, and 2 signals invalid command
syntax. Logs go to stderr. Use `--json` for structured reports and
[log records](logging.md). For `extract`, read the document at the output
path. Standard output can contain a progress message.

The standalone executable accepts global flags before or after the command. With `bin/harness text`, put the operation first, for example `bin/harness text index -v "$area"`. `-v`, `-vv` and
`-vvv` select info, debug and trace logging. `-vvvv` also selects trace.
Use `-n`, `--no-color`, `-nc` or `NO_COLOR` to disable colour.
The [search filters](#search-filters) include the other global options.

## Check a bank round trip

AREA000 contains eight monster name slots in entry 10 and a dialogue bank
in entry 11. Extract the dialogue, validate it and compare the unchanged
rebuild with the original.

```bash
"$tool" index "$area" --json
"$tool" analyze "$area" > "$work/area-analysis.json"
"$tool" extract "$area" --entry 11 -o "$work/area.json"
"$tool" validate "$work/area.json" --json
"$tool" pack --original "$area" --text "$work/area.json" -o "$work/AREA000.EMI" --json
cmp "$area" "$work/AREA000.EMI"
```

A successful `cmp` prints nothing. To try an edit, change an allocated
`text` field in `area.json`. Run `validate` again, then run `pack` with a
new output path. Keep the original filename spelling, source hash, row
numbers, references and codec metadata unchanged.

## `index SOURCE [--entry N] [--class CLASS]`

List the supported layouts in one EMI archive or PS-X executable. `-e`
abbreviates `--entry`. Entry numbers start at zero. Matching rows show
the file offset, load argument, size, class, row count and parse status.
Bank rows also report bank, used-row and option counts. Check `status`
for parse failures. Executables use offset zero with no entry or EMI
load argument. Omit both selectors for an executable.

The JSON report contains `archive`, `archive_sha256` and `entries`.
For a valid EMI with no supported layout, an unfiltered `index --json`
returns `"status":"no-verified-layout"` and an empty array. A malformed
container or an explicit selection with no matching layout fails.

| Index class | Editable schema | What to select |
| --- | --- | --- |
| `dialogue`, `battle` | `bof3.dialogue-text/v3` | [Bank entries](formats.md#bank-layout), including both banks of a battle or system entry |
| `inline_text` | `bof3.inline-text/v59` | [Inline labels, formats and fixed fields](formats.md#inline-overlay-text) |
| `record_names` | `bof3.record-text/v1` | [GAME equipment and ability names](formats.md#record-names) |
| `monster_names` | `bof3.monster-text/v1` | [Encounter-template names](formats.md#monster-names) |
| `executable_ascii` | `bof3.executable-text/v19` | [US executable strings](executables.md) in `SLUS_004.22` and `LOGO/LOGO.EXE` |

Use `--class dialogue` or `--class battle` to filter bank entries. Select
literal layouts by entry. The `heuristic` class describes an explicitly
selected raw extent or a scanner lead. It cannot identify a verified layout.

## `analyze INPUT`

Read the original allocations as a `bof3.text-analysis/v1` report. Use
`extract` to create the editable document. EMI reports split layouts into
`entries`, `inline_entries`, `record_entries` and `monster_entries`.
Executable reports expose `strings` directly.

For banks, inspect the file and payload offsets, encoded size, capacity,
shared rows and decoded text. Bank numbers start at zero and row numbers
at one. A slot without an allocation has zero capacity and no file offset.
Commands include the row-relative offset, opcode and operand bytes. A zero
operand cannot terminate a row. `trailing_string_segments` lists nonempty
strings after a terminator. Check the consumer before treating these as
[choice options](formats.md#option-lists).

For literal layouts, `source_schema` names the editable format. Each string
or name includes its file offset, capacity, encoded size, original bytes in
hexadecimal and any references. Subtract `required_terminator_bytes` and
`required_length_bytes` from `capacity` to get `max_encoded_size`.
`remaining_capacity` measures spare bytes in the original field. Some
codecs require the exact width. Check the row's `codec`, `commands`,
`max_formatted_size` and `max_nonblank_glyphs` where present. An expanded
number can need more bytes than its format string.

## `extract SOURCE --output PATH`

Use `-o` or `--output` for a new file. For a selection of several banks,
choose a new directory. Its members are named `ENTRY.json`. The CLI
rereads the staged documents and verifies the unchanged source before
publishing them. Existing destinations and symlinks in the output path
are refused. Re-extract older documents before editing.

| Selector | Effect |
| --- | --- |
| `--entry N` | Select one bank or literal layout by EMI index. |
| `--entry N,M` or `--entry all` | Select bank entries. `all` is the default. For an archive containing banks and inline layouts, choose the inline entry explicitly. |
| `--class dialogue` or `--class battle` | Restrict bank selection. All requested entries must exist and match. |
| `--layout record-names` | Select GAME record names with entry 0 or `all`. |
| `--layout inline` | Select one inline layout by entry number. |
| `--latch ENTRY:OFFSET+LENGTH` | Export one raw extent as a `heuristic` dialogue document. Offset is relative to the payload. Decimal and `0x` numbers are accepted. |

For an executable, omit EMI selectors. For a literal entry, omit `--class`
and `--latch`. GAME entry 0 has two layouts, so choose one explicitly.
The following commands also select the battle menu by entry number.

```bash
game="$root/BIN/ETC/GAME.EMI"
"$tool" extract "$game" --entry 0 --layout record-names -o "$work/records.json"
"$tool" extract "$game" --entry 0 --layout inline -o "$work/game-labels.json"
"$tool" extract "$root/BIN/BATTLE/BATTLE.EMI" --entry 3 -o "$work/messages.json"
```

To combine GAME edits, pack one document, extract the other layout again
from that rebuilt archive, then pack the second edit against that copy.
Each source name and whole-file SHA-256 must match the selected original.

### Finding inline fields

Use `index` on each archive. Identical payloads can occupy different
entries in different files. Each copy needs its own document. Identify
a label by its source, address and references. Document order can differ
from the original table order.

| US source under `BIN` | Entry | Editing notes |
| --- | ---: | --- |
| `BATTLE/BATTLE.EMI` | 3 | The [battle menu](battle-menu.md) has twelve message records, four ASCII fields and seven command labels. The records at `0x801EB00D` and `0x801EB027` allow five encoded bytes plus NUL. The other seven bytes in each of those records stay protected. |
| `BATTLE/BATTLE.EMI` | 15 | Three category tables, stat labels, command captions and numeric formats have separate capacities. Use [inline formats](formats.md#inline-overlay-text) for the limits. |
| `BATTLE/BATL_END.EMI` | 0 | [Battle results](formats.md#battle-results-text) contain six decimal formats and a currency glyph. |
| `ETC/BATE.EMI`, `ETC/SHISU.EMI` | 0 | Each [menu](minigames.md) has 23 command labels. The original groups select 22. The pointer at index 13 addresses the editable `Bttn` label. BATE also has training names, raw glyph rows and score formats. SHISU includes its title. |
| `ETC/SISYOU.EMI` | 0 | Four stat labels, two status labels and three numeric formats. Each format must retain one `%3d`. |
| `ETC/SHOP.EMI` | 0 | See [SHOP](shop.md) for its command labels, memory-card title and fixed filename keys. |
| `ETC/START.EMI`, `ETC/STATUS.EMI` | 8, 0 | See [menu layouts](menus.md) for default names, keyboard cells, settings, labels and formats. Use `index` on each [community menu](menus.md#community-menus), including COMMU02B. Some use separate text resources. |
| AREA030, AREA089 and AREA129 | 4, 5 | The fishing menu and help strings occupy entry 4. Each [companion](field.md#fishing-companion) in entry 5 contains a separate five-byte `*%2d` format including NUL. |

## `validate DOCUMENT [--commands]`

Check a JSON document without its original source. For bank documents,
validation checks the schema, banks, row numbering and command syntax.
`--commands` adds summaries for nonempty rows. Bank capacity, shared
allocations and identity against the original are checked during `pack`.

For literal documents, validation checks the layout, row identities, codec,
references and encoded capacity. The JSON summary counts `names` or
`strings`. With `--commands`, inline glyph commands contribute to the
command count. Preserve the recorded `renderers` array even when empty.
These are the principal edit rules.

| Field | What must fit |
| --- | --- |
| Terminated literal | Reserve one byte for NUL. Game spaces encode as `0xFF`, ASCII spaces as `0x20`. |
| `game-fixed-literal` | Use up to the full width. Shorter edits leave zero fill. Default character names allow five game bytes. |
| `game-counted-literal`, `game-prefixed-literal` | Reserve one length byte at the end of a counted field or the start of a prefixed field. Packing updates the count and clears unused body bytes. |
| `game-keyboard-character` | Use one character from the active US keyboard. |
| `game-exact-literal`, `ascii-credits-literal` | Fill the entire field. Pad shorter wording with the matching kind of space. Credits accept ASCII letters and spaces only. |
| Equipment, ability and monster names | Use up to twelve game bytes for equipment or abilities, eight for monster names. Shorter names get zero fill. Keep all eight encounter slots. |
| `game-glyphs` | Each `{glyph(0xNN)}` occupies two bytes. The operand must be nonzero. Reserve NUL as well. |
| `game-raw-glyphs`, `game-fixed-glyphs` | Each supported `{byte(0xNN)}` occupies one byte. The codec restricts the allowed values. Reserve NUL for raw glyphs. Fixed glyphs can fill the entire allocation. |
| `uppercase-glyphs` | Keep the final `{nul}`. Use uppercase letters, `!`, spaces or permitted byte tokens within both the byte limit and the nonblank glyph limit. |
| `ascii-decimal-format` | Keep exactly one `%3d` and no other percent sequences. |
| Other number and format fields | Preserve the number, order and types of arguments. Observe the codec's width, padding, encoded size and formatted output rules. Output bounds exclude NUL. |
| SHOP Shift-JIS fields | Each [digit](shop.md#memory-card-title) is one full-width character. Keep all seven `%s` conversions in the title and its 64-byte body. |
| Executable strings | Keep the [required directives](executables.md#editing-diagnostics), widths, argument order and final NUL. |

For example, the BATE training score allows at most five encoded bytes
before NUL. With one unsigned halfword, two spaces and `%3d` can expand
to seven bytes. A third space and `%d` would still fit the input field
but exceed the output limit.

## `pack --original SOURCE --text DOCUMENT --output PATH`

Pass the same logical source name used at extraction. The tool checks the
whole-file `source_sha256`, layout and allocation metadata against that
source. For a single document, leave `--entry all` or supply the recorded
EMI entry. An optional `--class` or `--latch` must match the document.
Omit both for literal layouts. For executables, leave the entry at `all`.

For a directory of bank documents, select the same entries with `--entry`
and `--class` as during extraction. Each selected entry needs its own
`ENTRY.json`. A raw extent requires a single document.

Packing checks each bank's fingerprint, load address, class, row count and
original spans. Include the final `{end}` when the original row ends with
one. A command operand of zero cannot replace it. Keep choice strings within
the same span. Rows sharing an allocation must encode identically. A slot
with no extent cannot receive text. Conflicting or overlapping writes fail.
A raw edit must encode to exactly its original length.

The CLI applies the writes to a copy, preserving all bytes outside the
allocations, including headers and pointer tables. It rereads the staged
file and compares it with the planned edit before publishing to a new
destination. It refuses to overwrite the original or an existing output.
These checks establish byte placement. Test visual fit and selection
separately in the game.

## `extract-corpus [--root DIR] --output DIR`

Export every supported layout under the source root, which defaults to
`out/extracted`. Use a new output directory outside the input tree with an
existing parent. The following example writes the JSON report beside the
exported files.

```bash
"$tool" extract-corpus --root "$root" --output "$work/documents" > "$work/export.json"
```

The CLI discovers EMI archives by extension and PS-X executables by header.
Paths in the export mirror the source tree.

| Kind | Example member |
| --- | --- |
| Bank, inline or monster names | `BIN/WORLD00/AREA000.EMI/11.json`, `BIN/ETC/START.EMI/8.json`, `BIN/WORLD00/AREA000.EMI/10.json` |
| GAME record names | `BIN/ETC/GAME.EMI/records.json` |
| Executable | `SLUS_004.22.json`, `LOGO/LOGO.EXE.json` |

Each staged document must repack to the full original file byte for byte.
On success, `manifest.json` records the sources, SHA-256 values, layouts,
document paths and round trips. An archive failure sets `failures` in the
`bof3.text-export/v1` report, marks other staged documents
`not-published`, leaves the destination unpublished and returns exit 1.
Unverified scanner leads stay outside this export.

## `coverage [--root DIR] [--strict]`

Check the complete extracted tree, including files outside `BIN`. The
default root is `out/extracted`. Keep reports and edited outputs outside
that tree. Use `--payloads tools/rust/bof3-text/data/payload-inventory.json`
to use the shipped policy directly, or run `prepare` to create the default
inventory. `--no-payloads` is refused. Even a valid alternate inventory
prevents completion if its bytes differ from the shipped policy.

The command writes a `bof3.text-coverage/v1` JSON report to stdout.
It can be large. Save it to a separate file and inspect `complete`,
`blockers`, `unresolved_ranges` and `verification.failures` first.
Without `--strict`, a report can succeed with unresolved data.
`--strict` prints the same report and exits 1 if `complete` is false.

Completion requires all of the following.

1. Every US original matches the relative path, size and SHA-256 in
   [the disc inventory](../../../../config/original-us-disc.json).
   See `disc_membership.missing_files` and `disc_membership.changed_files`.
2. Every additional file matches a verified derivative. These include
   extracted EMI payloads and `emi.json`, the disc project XML,
   `license_data.dat` and [track 2 audio](formats.md#cdda-audio-export).
   `derived_from` records the parent. These files add no original bytes.
   See `disc_membership.unqualified_additional_files` for unexpected inputs.
3. The policy matches, all expected EMI descriptors verify and every
   original byte has a role. Each range gives its absolute file offset,
   length, status, evidence and EMI entry where applicable. Inspect
   `unresolved` ranges alongside `known-text` and `known-nontext`.
   The texture reader validates each source range before coverage merges
   adjacent nontext spans in the same EMI entry. Use `bof3-textures ranges`
   for individual texture boundaries.
   `verification.resolved_bytes` must equal `verification.original_bytes`.
4. Each of the six verified layouts has at least one selected document.
   Every selected document repacks byte for byte. Each layout also needs
   a successful bounded edit and a rejected overflow. The per-layout
   counters and flags appear under `verification.documents`.

The report checks [inline pointer targets](formats.md#inline-pointer-coverage),
[graphics ranges](formats.md#graphics-owner) and executable identities.
With the original `SLUS_004.22` it can also qualify the
[XA streams](formats.md#xa-payload-coverage), including sector fields,
channel boundaries, interleave fill and CAPCOM frame packets. An editable
copy can retain a recognizable layout while failing original-disc identity.
Runtime rendering and playback do not determine completion. EU and JP
support remain unverified.

Corpus walks require readable regular files and UTF-8 relative paths.
Symlinks and special files fail. Relative path components in coverage and
the export manifest preserve a literal backslash on Unix.

## `verify [--root DIR]` and `probe ARCHIVE [--round-trip]`

`verify` rebuilds known dialogue and battle banks and compares them with
their original payloads. Failures list each archive, entry and reason and
produce a nonzero exit. `probe` tests all entries of one archive for the
same bank structure regardless of load address. Add `--round-trip` for
a byte comparison of each successful parse.

```bash
"$tool" verify --root "$root" --json
"$tool" probe "$area" --round-trip --json
```

Use `coverage` for all six layouts and original-disc accounting. A probe
can establish structure alone. It cannot identify a consumer or exclude a
different layout.

## `prepare [--root DIR] [--targets DIR] [--out-dir DIR]`

Prepare the search inputs before using `query`, `scan`, `search`,
`build-index` or `map`. The default search root is `out/extracted/BIN`.
To include both executables, use `out/extracted` consistently. The examples
below use a separate output directory. Keep the Bash array for later
commands.

```bash
"$tool" prepare --root "$root" --out-dir "$work" --json
index="$work/text-index/index.json"
filters=(
  --payloads "$work/text-payloads/inventory.json"
  --vocabulary "$work/text-vocabulary/vocabulary.json"
  --windows "$work/text-windows/registry.json"
)
```

`prepare` reads verified bank rows to build the vocabulary, installs the
bundled payload inventory only if absent, builds a registry of protected
ranges and builds or reuses the retained index. The default targets
directory is `config/targets/emi` and the default output parent is `out`.
The JSON summary gives paths, archive and executable counts, indexed
instances and `regenerated`. Invalid banks, invalid reviewed target records
or skipped subfiles fail preparation. Filter opt-outs and custom global
inventory or vocabulary paths are refused during preparation.

### Search filters

Use the following paths when overriding the defaults. `--windows` and
`--no-windows` belong to the commands that consume the registry. The other
filter options are global.

| Artifact | Default path | Override |
| --- | --- | --- |
| Known payloads | `out/text-payloads/inventory.json` | `--payloads PATH` |
| Verified bank vocabulary | `out/text-vocabulary/vocabulary.json` | `--vocabulary PATH` |
| Protected ranges | `out/text-windows/registry.json` | `--windows PATH` |
| Retained index | `out/text-index/index.json` | `build-index --out PATH` or `search --index PATH` |

Missing required artifacts fail the command. For filter comparisons,
`--no-windows` removes the range barrier, `--no-payloads` disables inventory
exclusions, `--no-readable` reports candidates below the readability floor
and `--no-vocabulary` skips vocabulary checks. Use a separate index for
comparisons. Changes to filters affect freshness.

## `query SOURCE [--entry N] [--class CLASS] [--grep TEXT]`

List rows from one original source. Without a class filter, results include
bank rows and verified literal allocations. Select a single EMI entry,
a comma-separated list or `all`. Use `--class dialogue` or `--class battle`
to return only those bank rows. Omit entry and class selectors for an
executable. Use `--commands` for command counts. `-i` or `--ignore-case`
folds ASCII letters.

```bash
"$tool" query "$area" --entry 11 --grep "heroes, eh? Saved the village" \
  --match-offset "${filters[@]}" --json
"$tool" query "$root/SLUS_004.22" --grep Exception -i "${filters[@]}" --json
"$tool" query "$root/BIN/ETC/SISYOU.EMI" --entry 0 --grep Pwr "${filters[@]}" --json
```

The JSON `results` array separates layouts. Literal reports use
`bof3.literal-query/v1` and retain source identity, schema, codec, references
and allocation metadata. The label's full allocation includes any NUL and
reserved space. A hit never continues into another label.

### Querying scanner leads

Use `--class heuristic` to scan the selected EMI entries. A missing entry
or a repeated index fails. Without `--grep`, the reported range covers
the whole candidate group, even with `--match-offset`. Human output previews
up to 20 groups. JSON includes every matching group under `matches`,
with `"heuristic": true` and the number of individual runs under `scanned`.

To compare a known dialogue bank with scanner output, disable its range
barriers and readability check for this command only.

```bash
"$tool" query "$area" --class heuristic --entry 11 --commands \
  --no-windows --no-readable --payloads "$work/text-payloads/inventory.json" \
  --vocabulary "$work/text-vocabulary/vocabulary.json" --json
```

`--commands` returns `usage` in place of `matches`. Each decoded command
counts once per candidate group, even if it occurs several times. A raw
`{byte(0xNN)}` token does not count. The histogram remains heuristic.
Use the verified bank query for editing decisions.

### Searching across commands

`query` and `search` match readings. Within a bank row a control command
can disappear or supply a single space. A search for `Saved the` or
`Savedthe` can match `Saved{nl}the`. Token names and operand bytes are
excluded. Whitespace runs collapse, with leading and trailing separators
preserved. Independent bank rows never join. Adjacent raw runs split by
the scanner's size limit can join within the same entry.

For a phrase match, use the following byte coordinates in the original
file. `--match-offset` changes the reported position and length together.

| JSON fields | Meaning |
| --- | --- |
| `string_offset`, `string_length` | Whole containing bank row, literal allocation or raw run. This is the default anchor. |
| `match_offset`, `match_length` | From the first matched byte through the last, including any intervening commands. |
| `literal_spans` | Ordered `offset` and `length` pairs for just the literal bytes. |
| `reported_offset`, `reported_length` | The range selected by `anchor`, either `string` or `match`. |

In the AREA000 example, bank 0 row 50 begins at `0xB8C65`. The match
starts at `0xB8C91` and spans 30 bytes. Its three literal runs contain
6, 11 and 11 bytes. The remaining two bytes are commands. In `query`,
the separate `offset` field is relative to the bank for verified rows
and to the payload for raw runs. In `search`, `offset` is file-relative.

## `search [--root DIR] [--index PATH] [--grep TEXT]`

Query the retained corpus index with the same matcher. To check freshness
first, use the same root, index and filters for both commands.

```bash
"$tool" build-index --root "$root" --out "$index" "${filters[@]}" --check --json
"$tool" search --root "$root" --index "$index" "${filters[@]}" \
  --grep McNeil --class dialogue --limit 2 --json
```

Use `--archive TEXT` for a substring of the relative source path,
`--entry N` for one EMI index, `--script Latin` for a Unicode script and
`--language eng` for a reliable language guess. Executables have no EMI
entry. Literal rows report `"class": null` and retain their source schema.
Any `--class` filter excludes literal rows. Use `--class heuristic` for
scanner leads. `--ignore-case` and `--match-offset` work as in `query`.

Results sort by relative source path, EMI entry and file offset before
`--limit N` applies. The default, `--limit 0`, displays every hit in both
human and JSON output. The JSON report includes `indexed`, `matched`,
`shown`, `regenerated` and `results`.
Bank and raw hits reproduce their readings from the archive. Literal hits
check the whole indexed document against the selected source.

`--verify-entries` checks every selected instance against its own source.
It ignores the search phrase and result limit. The JSON fields `verified`
and `of_selected` count instances. One group can contain several raw runs.

```bash
"$tool" search --root "$root" --index "$index" "${filters[@]}" \
  --archive ETC/SISYOU.EMI --verify-entries --json
```

## `build-index [--root DIR] [--out PATH] [--check] [--force]`

Build or refresh a `bof3.text-index/v2` corpus index. `instances` holds
bank and raw readings and their source extents. `literals` holds verified
inline, record, monster and executable documents. The index includes
per-schema counts. Keep this file private with the other extracted data.

Freshness depends on source names, sizes and bytes, even if modification
times are unchanged. `inputs.filters_hash` binds the registry, inventory,
vocabulary, readability policy, literal schemas and the texture reader's
interpretation. Rebuild the registry with `windows` or `prepare` if the
bank parser changes.

`--check` never writes and exits nonzero for a missing or stale index.
Otherwise `build-index` and ordinary `search` refresh missing or stale
indexes. `--force` rebuilds a fresh index. Cache replacement requires a
regular file of the same schema family with a single link. Choose a new
path for a different artifact.

## `scan ARCHIVE [--entry N] [--class CLASS] [--min-run N]`

Find candidate raw text. A run must meet the scanner's length, byte and
quality thresholds. The default minimum is 12 decoded characters.
`--entry` restricts results to one EMI entry. `--class` restricts entries
by known bank class. The JSON report marks the results as heuristic and
gives each run's payload-relative offset, length and measurements.
Use `query --class heuristic --grep TEXT` to search those leads in one
archive. A missing match cannot establish that an entry contains no text.

Each protected range stops a run at its start. Scanning resumes after its
end. The report distinguishes skipped bytes, removed runs and splits.
Do not infer a safe edit from a raw match. `extract --latch` requires a
specific bounded extent.

## `map [--root DIR] [--out PATH]`

Write a `bof3.text-segment-map/v1` report. The default output is
`out/text-format/segment-map.json`. The command leaves target configuration
unchanged.

```bash
"$tool" scan "$area" --entry 10 "${filters[@]}" --json
"$tool" map --root "$root" --out "$work/segment-map.json" "${filters[@]}" --json
```

Only a known bank that parses and rebuilds identically gets the `text`
role. The `data` role includes inline strings and other layouts. Check
`coverage` for the verified physical ranges. Candidate runs in the map
remain heuristic.

## Search artifact commands

These commands inspect or rebuild individual inputs. The default EMI root
is `out/extracted/BIN`. Default paths match the [filter table](#search-filters).

| Command | Purpose |
| --- | --- |
| `windows [--root DIR] [--targets DIR] [--out PATH]` | Build ranges from bank payloads, pointer tables and rows, eligible inventory records and reviewed `textbin` records checked against target load addresses. Every range needs an owner. |
| `payloads [--root DIR]` | List inventory matches with the family, record and structural check in `bof3.identified-payloads/v1`. |
| `vocabulary [--index PATH] [--out PATH]` | Derive lowercase ASCII words of at least three letters from verified bank rows. |
| `readability [--text TEXT]... [--index PATH]` | Evaluate shape and vocabulary checks on the supplied strings or, with no text, on verified bank readings. |

Current whole-VRAM recognition uses the linked texture library and the
current archive. It creates no unconditional registry windows.

## `package OUTPUT [--source-root DIR]`

Create a reproducible source ZIP for an offline build. Run from the source
root or supply `--source-root`. Install `zip` and `unzip` first. Choose
a new file in an existing directory. The package includes the sibling
texture and EMI sources. Populate the Cargo cache separately using the
included lockfile. See the [build instructions](../README.md#build).
