# Editing BOF3 audio in memory

Depend on the safe crate from a Rust 2024 application. Adjust the path to the
sibling workspace in your checkout or extracted ZIP.

```toml
[dependencies]
bof3-audio = { path = "../tools/rust/bof3-audio/crates/bof3-audio" }
```

Build with the [guest prerequisites](../README.md#build). The caller supplies
media bytes and chooses where to store results. Production calls use no driver
directory, game executable, BIOS, audio device or decoder subprocess. The
[interchange example](../crates/bof3-audio/examples/interchange.rs) reads one
buffer from standard input, exports its editable members, rebuilds them in
memory and compares the complete output with the input.

```sh
rustup run 1.98.1 cargo build --locked --offline --release \
  --manifest-path tools/rust/bof3-audio/Cargo.toml \
  --target-dir build/tools/rust/bof3-audio -p bof3-audio --example interchange
example=build/tools/rust/bof3-audio/release/examples/interchange
"$example" bank < out/extracted/BIN/BGM/BGM000.EMI
"$example" music < out/extracted/BIN/BGM/BGM000.EMI
"$example" xa < out/extracted/BIN/SCE_XA/VOICE.STR
```

## Select an asset

Construct one `catalog::SourceInput` for each complete EMI or extracted STR/XA
file. Give each a distinct nonempty logical name without NUL. Keep the extension
and spelling stable. `Catalog::from_sources` sorts and inventories the sources,
then applies the embedded US driver mappings. `Catalog::resolve` accepts a
`Selector::MusicCue` or a `Selector::Asset` with mode, optional kind and ID.
For example, `second.EMI#entry=1/sequence=2` names one independent sequence.

Use returned IDs verbatim. A bare sample or bank number may name several
physical assets. For an ambiguous selection, present the candidates and retry
with a qualified ID. Matching bytes can establish a renamed original. When
two shipped names share those bytes, an exact disc path can distinguish the
files. An edited archive retains physical entries and load slots. It loses
original-only IDs and dispatch roles until the complete identity matches again.

## Export, edit and rebuild

Each `interchange::export_*` call takes the source slices and its options.
A successful `Delivery` contains a typed report and named `Member` buffers.
Keep the entire set, including all XML, for reconstruction. No original path
needs to remain accessible.

| Operation | Editable members | Constraints |
| --- | --- | --- |
| `export_banks` with `BankOptions` | Mono PCM16 WAV samples and their forward loops | Keep reference rate, channel count and sample allocation. Edits must fit whole PSX blocks. |
| `export_soundfont` with `SoundFontOptions` | One `bank.sf2` with its `soundfont.xml` companion | Set `allow_approximations` and select a bank by `id` if several match. No song sequence is required. The `BOF3 DMA end` sample is read-only. |
| `export_music` with `MusicOptions` | Independent MIDI files and paired SoundFonts | Set a positive loop count and explicitly accept translation approximations. Repeated visits and users of a shared sample must agree. Preserve the original program and event structure except for supported edits. |
| `export_xa` with `XaOptions` | WAV for a stream, a cue or overlapping views | Preserve file, channel, coding, history and sector placement. All views of a sector must encode the same bytes. Shorter input requires explicit zero padding. Longer input fails. |

Use `Member::input` to borrow the complete edited set, then call
`interchange::repack` with `RepackOptions`. Set `music` to `true` for
song and standalone SoundFont exports.
Music uses the [initialized US driver](../README.md#music-pitch) by default.
If you supplied a frozen pitch override on export, supply it again on repack.
[SoundFont edits](../README.md#editing-soundfonts) use that same context
to validate key ranges and tuning together.

Member names are relative to the export root. Absolute paths, duplicate names,
file/directory collisions, escaping references, missing members and unreferenced
inputs fail validation. On error discard the request, inspect `AudioError::kind`
and its diagnostic, correct the affected buffers and retry. No failed call
returns a partial set. In particular, a larger result buffer cannot repair
an edit that exceeds the source allocation.

Unchanged PCM reuses the original encoded sample and predictor history.
An unchanged export returns the entire original file, including unrelated
data. Edited ADPCM can be lossy. Inspect the per-asset report for sample
conversion, encoding, loop reconstruction and padding loss before publishing.
The [format and renderer limits](../README.md#catalog-and-interchange) also
apply to library callers.

## Codecs and verification

- `codecs::Wave` reads and writes PCM16 RIFF/WAVE members.
- `codecs::adpcm` accepts 16-byte PSX blocks representing 28 frames.
  Carry `History` across blocks. Use `decode_sample` and `encode` for a
  whole sample with the original termination, loop and capacity constraints.
- `codecs::xa` works on 2,336-byte extracted sectors. Select a `Stream`
  and an arithmetic policy. Use independent histories for different streams.
  The encoder preserves sector placement and validates the supplied template.

`verification::verify` checks a named source and an optional byte baseline.
Inspect structure, identity, completeness, whole-file equality, translation,
encoding and rendering individually. A truncated source may compare equal to
itself while failing completeness. Missing playback evidence stays explicit.
See [PCM blocks and seeking](playback.md) and the [C ABI](c-abi.md).
