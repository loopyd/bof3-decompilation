# BOF3 audio

Use the safe [Rust library](docs/interchange.md) to catalog, export, edit and
rebuild banks, songs and XA streams. The [playback API](docs/playback.md)
renders offline or supplies PCM blocks at an exact frame position.
The [C ABI](docs/c-abi.md) exposes these operations to C and C++.
The `bof3-audio` command handles files and standalone packages.

## Choose an audio workflow

| Goal | Start here |
| --- | --- |
| Locate a bank, song or XA cue | [Catalog and interchange](#catalog-and-interchange) |
| Change samples or sequences and rebuild the source | [Interchange API](docs/interchange.md) |
| Render PCM or seek to a frame | [Playback](docs/playback.md) |
| Build a PlayStation player with the original executable | [Standalone player](#standalone-player) |

The CLI embeds the guest driver at build time. Use `bin/harness audio build` in the checkout, then run `build/tools/rust/bof3-audio/release/bof3-audio doctor --json` to inspect the embedded guest. The repository doctor checks the installed toolchain and build products separately.

## Build

Run from the repository or extracted source root. Install Rust 1.98.1
(edition 2024, minimum Rust 1.98), GNU Make, `sha256sum` and the
[MIPS binutils required by the driver](driver/README.md).
The checkout uses `toolchains/psyqo/bin/` by default. Outside the checkout
set `CROSS_COMPILE` to the absolute prefix ending in `mipsel-none-elf-`,
or to `mipsel-none-elf-` when the tools are on `PATH`.
An offline build requires the crates in `Cargo.lock` in the Cargo cache.

```sh
rustup run 1.98.1 cargo build --workspace --release --locked --offline \
  --manifest-path tools/rust/bof3-audio/Cargo.toml \
  --target-dir build/tools/rust/bof3-audio
build/tools/rust/bof3-audio/release/bof3-audio doctor --json
sh tools/rust/bof3-audio/crates/bof3-audio-capi/tests/check.sh build/tools/rust/bof3-audio/release
```

Cargo builds the guest from source in each target directory and verifies its
image, symbols and manifest before embedding it. The resulting host products
are `libbof3_audio.rlib`, `libbof3audio.a` and `bof3-audio`. Use the matching
[header](crates/bof3-audio-capi/include/bof3audio.h) with the static archive.
The last command builds the C11 and C++17 examples on Linux x86-64.

The `context` and `recovery` examples convert existing inputs to pitch JSON
and XA media. Build either with `-p bof3-audio --features player --example NAME`.
The conformance tests that use game media or independent consumers such
as FFmpeg require the inputs named by each ignored test.

## Source package

Install `zip` and `unzip`. Choose a new output name in an existing directory.

```sh
build/tools/rust/bof3-audio/release/bof3-audio package bof3-audio-source.zip --source-root .
```

The ZIP preserves the repository layout. It includes the three Rust packages,
the local EMI crate, qualification data, lockfiles, tests, authored guest and
player sources, and license notices. Supply your own media. See
[LICENSE](LICENSE) and [third-party licenses](THIRD_PARTY_LICENSES.txt).

## Commands

In the full repository, `bin/harness audio build` builds the workspace.
`bin/harness setup --component audio` checks the prerequisites and builds,
and `bin/harness doctor --component audio` checks existing products without
rebuilding. The harness forwards `audio package OUTPUT` and the media commands
to the Rust CLI. Replace `bin/harness audio` in the examples with
`build/tools/rust/bof3-audio/release/bof3-audio` in a standalone build.

```sh
bin/harness audio index --mode music --disc-root out/extracted --json
bin/harness audio verify --mode audio --archive out/extracted/BIN/BGM/BGM000.EMI --json
bin/harness audio render --help
```

The embedded guest supplies US loader, music and XA mappings to `index`,
`query` and `map` automatically. Use `query --mode music --cue NUMBER` for
music cues 0 through 164. These commands reject external executables and
BIOS files. The separate development command `compile` uses the original
US executable to build a player. Follow the [driver guide](driver/README.md)
for an explicit export of the guest files.

## Catalog and interchange

Original US identities require the expected complete size and SHA-256.
A structurally valid edited bank keeps its physical load slot. Its game ID,
song IDs and dispatch roles remain unresolved. Renamed originals can resolve
by content. Use a qualified source ID if the same bytes match multiple inputs.

For bank and sample references used by the original local effects dispatcher, use
`index --mode audio --type sfx` with your media selection.
Add `--kind bank` or `--kind sample` to select one asset kind. `query` accepts
the same filter and a qualified `--id` from the index. Numeric IDs fail when
several selected assets match.

Each selected bank's `roles` records the qualified auxiliary table, reference
rows and original dispatcher and handler addresses. The scope is
`local_dispatch_reference`. Samples referenced through those rows use
`local_dispatch_sample_reference`. Their `sample_references` retain the row,
ordered layer, program, physical tone, VH sample-reference offset and original
SDK sample-reader address. Physical slots beyond a program's declared tone
count remain eligible. Repeated tone selections remain separate layers.

These roles require one resolved body, one bounded auxiliary table, local
record shapes and populated programs. Sample roles also require bounded cue
attribute reads and an in-bank physical sample reference. Zero references do
not key on; out-of-bank references remain unresolved. A reference can select
a silent tone. Roles do not establish active layout, loaded state, arbitration,
audibility or independent PCM. Shared payloads do not transfer roles.
Unreferenced samples remain unresolved. The [SoundFont exporter](#editing-soundfonts)
can reproduce a tone that reads the end of an SPU transfer even when the
bank has no corresponding sample allocation.

Use `index` or `query --mode audio --type vocals` to select
observed vocal cues. Currently this selects only cue `0x2000` from the complete
original US `BIN/SCE_XA/VOICE.STR`. Its whole-file SHA-256 is
`f4f9d8ce9a2849501e8cd44dfcfee85aad4bc92cd9ff5113acde43c9362c65cc`.
The `source_qualified_content_observation` role records the user's confirmation
of Japanese vocals, the source and decoded WAV hashes, cue and sector identities,
coding byte, language and decoder context. Renaming the complete source preserves
its identity. Other cues, whole streams, altered sources and banks receive no
vocal role. Content observation does not establish the active caller, game
history, audible endpoint or native playback fidelity. Use an unfiltered index
to inspect unresolved content. `extract --type vocals` remains unsupported;
extract a qualified `--kind xa_cue --id ID` from the vocal index instead.

`extract --mode audio --kind bank --type sfx` uses the same bank-role filter.
Use a qualified bank `--id` from the index to select one bank. Extraction retains
every sample in each selected bank, including samples with unresolved roles, so
the complete bank remains editable and packable. Its report records
`selection_role` and `selected_banks` with their source-qualified role evidence.
The WAVs use the explicit export reference rate and do not represent cue playback.

Without `--id` or `--type`, bank extraction also preserves every supplied EMI
file that has no cataloged audio assets. The bank root `audio.xml` uses
`bof3.audio-extraction/v2`. Its `archive` children retain complete source bytes,
lengths and hashes, including reserved table fields, padding and tails. Packing
reconstructs these files unchanged without opening their original paths.
The `bof3.audio-extract-report/v2` report counts all source `archives` and the
subset `preserved_archives` without audio assets. These snapshots do not assign
an audio role. Regenerate older bank roots; standalone `bank.xml` folders retain
their current format. XA roots keep their separate format and workflow.

XA extraction requires `--xa-arithmetic split-floor|combined-rounded` and
`--xa-history zero|continuous`. Zero history starts each asset independently.
Continuous history carries a zero-start decode of preceding sectors of the selected
file/channel/coding stream. Both are export contexts; game seek/reset behavior
remains unverified. Strict XA decoding, extraction and packing reject emphasis.
Native-reference playback accepts coding bit 6 and deliberately omits de-emphasis;
this does not establish hardware fidelity.

XA asset XML uses `bof3.xa-asset/v2`, records initial channel
histories, and validates them against the preserved source during packing. Regenerate
older manifests. Edited partial cues require matching continuous entry history and
original exit history before following audio. Packing rejects shorter WAV input
by default. For XA roots, `pack --xa-padding zero` fills shorter or empty input
with zero targets to the original capacity and reports input and padding loss
separately per channel. Longer input fails. Sector count, cue placement, history
boundaries and overlapping-sector agreement still apply.

Use `extract --kind xa_views --xa-history continuous`
to retain streams and verified cues in one XA root. Without `--id`, it exports
both kinds; a qualified ID selects one view. Packing accepts both kinds in that
root and publishes one STR only when overlapping views request identical sector
bytes and retain their source-derived entry histories after merging. Update every
selected view of an edited sector consistently. Mixed roots require continuous
history and the owned driver during extraction and packing.

Bank and SoundFont sample packing reports include `loop_reconstruction` with
original and output loop metadata and the applied policy. Unchanged samples use
`preserve_original_encoding`, including loops with carried predictor history.
Edited loops use `stabilize_pcm_loop`: a predictor-zero entry makes decoded PCM
repeat on every traversal. This can replace the original changing loop trajectory;
encoding loss measures the supplied first-pass PCM. Removing a loop or editing a
nonlooping sample uses `reencode_without_loop`.

`verify --json` writes `bof3.audio-verification/v3`. Its `checks` object reports
each category with a `status` of `pass`, `fail`, or `missing_evidence` and a
`reason` describing the evidence or limitation.

| Category | Evidence checked |
| --- | --- |
| `structure` | Container layout accepted by the EMI or XA parser, excluding audio semantics. |
| `identity` | Qualified asset bindings. These remain unverified. |
| `completeness` | A known whole-file XA hash matched against the complete original disc extent. |
| `whole_file` | Every byte and the length compared with `--against FILE`. |
| `translation` | MIDI and SoundFont semantics. No comparison is performed by this command. |
| `encoding` | Independently decoded samples and codec quality. No comparison is performed by this command. |
| `rendering` | Independent runtime traces and pre-lossy PCM. No comparison is performed by this command. |

`byte_equality` retains comparison sizes and the first differing byte.
`media_completeness` retains the known extent and missing-sector details.
An optional `source_profile` records original US provenance supplied by the
validated owned driver. It does not establish the archive's asset bindings.
Matching bytes do not override a completeness failure. Unknown media
and omitted comparisons report `missing_evidence`. Exit code 1 indicates a failed
check; exit code 0 means no performed check failed and does not establish accepted
playback. Invalid inputs fail before an evidence report is produced.

Use the embedded driver to render a music sequence with PSX timing.

```sh
bin/harness audio render --mode music --engine psx \
  --archive out/extracted/BIN/BGM/BGM000.EMI \
  --sequence 0 --loops 2 --tail 2 --output out/music-render --json
```

`--sequence` is an independent SEP index within the named archive. Output is a
new directory containing `render.wav` and `render.json`; the report records
media identities, loop progress, timing limits and playback limitations.
The `bof3.psx-render/v6` report includes owned startup and artifact hashes.
Reports include `native_output_settings` and `pcm16_delivery`, whose `peak`
records the float peak before conversion and `clipped_samples` counts channel
samples saturated for PCM16 delivery. The renderer fixes native settings to
volume 3, stereo and unmuted. Reports include `native_key_on_delay`, the
configured signed delay in output frames. Production rendering uses six frames.
The music clock starts before the first owned reset instruction.
The CPU starts with zeroed RAM and executes the owned ROM loader before kernel
startup. CPU timing, synthesis, transfers and counters advance during image
loading, sound initialization, bank upload and callback preparation. The WAV
excludes these initial frames.
Header, sequence and auxiliary cue copies from the read-only host media port to
their live layout addresses execute guest instructions. Each padded sample
chunk also executes a guest copy into the owned 2,048-byte transfer buffer
before guest DMA uploads it. The guest dispatcher loads the routine address and
arguments, builds the o32 outgoing frame and runs each call. The host publishes
commands at `0x1F700000` and media at `0x1F710000` only at a dispatcher return.
Publication adds no guest cycles; CPU reads and copies advance the selected
clocks. The input ABI requires no host RAM or register edits.
PCM output begins before play without resetting phase or device state.
`capture_start_frame` records that absolute frame origin. Body, progress, stop
and `executed_frames` counts are relative to it; `output_clock` retains absolute
counters. `ram_control_model` records the explicit emulator-reference policy.
It preserves the RAM-control latch while allowing 512 KiB accesses at any latch
value, as the native SPU does. Unconfigured components still require `0x0004`.
Hardware RAM-control modes remain unverified.
Reports identify the execution context; they do not themselves establish PCM
agreement. Bounded native comparisons cover the declared cold and combined
contexts described below. Hardware timing remains unverified.
The PSX renderer runs the embedded driver. It rejects `--executable` and
`--bios`. The conformance tests use original media for comparison.
The renderer automatically selects the first game layout (0, 1, then 2) whose
header, sequence and SPU bank capacities fit the archive. Selection uses archive
sizes and bank slot, never filenames or cue IDs. `--layout 0|1|2` overrides this
choice; oversized uploads fail. The report records requested and selected layouts.
This host capacity policy does not establish original gameplay layout selection.
Default playback traverses infinite sequence loops twice and stops non-looping
sequences at their first end marker. `--loops N` changes the infinite-loop limit;
encoded finite repeat counts stay intact. `--duration SECONDS` selects a fixed
body length instead and cannot be combined with `--loops`. The default release
tail is two seconds, included in the reported 600-second audio safety limit.
If loop/end stopping cannot complete within that limit, rendering fails without
publishing a truncated song. Guest calls also have transition limits, including
guest instructions and service calls.
SFX rendering accepts an explicit SDK note or one local game cue in a fresh bank:

```sh
bin/harness audio render --mode sfx --engine psx \
  --archive out/extracted/BIN/BATTLE/COMN_SE.EMI \
  --header-entry 0 --body-entry 2 --history cold --duration 0.25 --tail 0.2 \
  --voice 7 --program 0 --tone 0 --key 24 --fine 0 --left 100 --right 100 \
  --output out/sfx-render --json
```

All seven note values are required. They select SDK playback directly and do not
establish a game cue mapping or classify the sample. To execute one local game
cue instead, replace those options with `--auxiliary-entry 1 --cue-row 0`.
The entries and cue row belong to the named archive. Unsupported cross-bank
records and unresolved sample references fail without publishing output.

`--history cold` and a positive `--duration` are required. Repeated-event
histories and multi-bank playback remain unsupported in SFX mode.
The renderer polls game voice status before playback and after the body. It
releases the explicit SDK voice, or all 24 voices for a game cue in the otherwise
empty machine. The fixed tail includes guest release and safe-call delay and may
end before silence. The `bof3.psx-effects-render/v5` report records the selected
bank, note or cue, cutoff, release timing and clock limits.
Bounded native comparisons cover cold loading, note and cue playback, release
and retrigger behavior. They do not establish arbitrary incoming bank histories.

XA cues use the separate cold renderer, without an original executable or BIOS:

```sh
bin/harness audio render --mode xa --engine psx \
  --track /path/to/data.bin --toc /path/to/disc-toc.json \
  --cue 0x2000 --history cold \
  --output out/xa-render --json
```

Supply the whole first DATA track as raw 2352-byte sectors and explicit
`bof3.disc-toc/v1` JSON. The disc directory must contain the three supported XA
source paths. The selected complete STR extent must match its original US hash.
These checks identify that extent, not the whole DATA track. Output is stereo
at 44,100 Hz; incoming and repeated histories remain unsupported.

The TOC gives sector LBAs and exclusive ends. For the original supported US disc:

```json
{
  "schema": "bof3.disc-toc/v1",
  "tracks": [
    {"kind": "data", "pregap_lba": 0, "start_lba": 0, "end_lba": 188324},
    {"kind": "audio", "pregap_lba": 188324, "start_lba": 188474, "end_lba": 204224}
  ],
  "lead_out_lba": 204224
}
```

The DATA track must start at zero and end at the supplied file's sector count.
Subsequent AUDIO tracks supply position metadata; their audio is not attached.

Cue IDs accept decimal or `0x` hexadecimal. `--duration SECONDS` selects a
positive fixed body and pulses the guest cancellation input at its boundary.
Without it, the body ends at guest idle after Pause. `--tail` defaults to two
seconds; `--timeout` defaults to, and cannot exceed, 600 seconds. Publication
waits for idle, retains exactly body plus tail frames and fails on timeout.
The fixed tail may cut queued audio. The `bof3.xa-render/v4` report records
the source, disc layout, cue, stop request, idle frame, final queue and clock
state. The guest reads disc locations and both edges of the cancellation pulse
through the read-only media port. The report omits per-instruction traces,
command histories and guest call lists.
XA rendering clocks the CD queue and the SPU from the same guest cycles.
The report records the sample phase, elapsed ticks and frame count.
Before each XA tick, the guest executes the owned original `VSync(2)` wait.
Its live callback counter and previous-wait state determine the return boundary.
The report records `tick_wait_vblanks` rather than a nominal CPU-cycle period.
The surrounding game frame loop and its variable work are not executed.
Bounded native comparisons cover continuous PCM through guest idle or declared
cancellation. Guest idle does not establish an unspecified hardware audible
endpoint or equivalence for surrounding game-frame workloads.

PC rendering accepts the same archive/sequence with `--engine pc`,
and `--allow-approximations`, without BIOS or layout. It shares
music extraction's MIDI/SF2 translation, defaults to two infinite-loop traversals,
retains the intro once and preserves finite loop counts. `--duration` instead
expands enough loops for the requested body. PC MIDI/SoundFont input remains
available and now defaults to one file play, so already-expanded exports are not
repeated again. Explicit `--repeats` requests whole-file restarts only in that
input mode. After the requested file plays, extra fixed-duration time advances
the final synth state without restarting.

### Music pitch

Music extraction, PC rendering from an archive and music packing derive pitch
from the embedded US driver. Some keys read the 86 bytes between two pitch
tables. The library runs the game's tick initializer, translates the relocated
scheduler pointer back to its US address and verifies the entire region against
the bytes after US sound initialization. No executable or RAM dump is needed.
The RAM hash in the song XML identifies this isolated driver state.

To reproduce a different captured state, use `--pitch-context CONTEXT_JSON`.
The [context example](crates/bof3-audio/examples/context.rs) validates the
US executable, pitch routine and tables in a supplied 2 MiB RAM image and
writes `bof3.audio-pitch-context/v1`. The library imports only the 86 bytes
and records their hash and the supplied RAM hash. Use the same override for
packing. A malformed or mismatched context fails. Neither mode establishes
how often a state occurs during gameplay or hardware PCM fidelity.

### Editing SoundFonts

To edit a single bank without a song sequence, export it with `--kind bank`.
If the input contains several banks, select one with `--id`. Keep
`soundfont.xml` beside `bank.sf2` when you edit and repack the SoundFont.

```sh
bin/harness audio extract --mode music --kind bank --allow-approximations \
  --archive out/extracted/BIN/BPLCHAR/DRG04_00.EMI --output out/dragon-bank
bin/harness audio pack --mode music --input out/dragon-bank --output out/dragon-rebuilt
```

In the US `DRG04_00.EMI` bank, program 2, tone 0 selects the address
immediately after the two allocated samples. The final DMA transfer places
32 bytes of padding there. With layout 1, PCSX-Redux decodes the first
block at SPU address `0x5EE10` as 28 PCM frames and stops. Cue `0x0305`
selected voice 18 in PCSX-Redux. Console behavior remains unverified.

The SoundFont labels this read-only sample `BOF3 DMA end`. It appends 20
silent frames to reach 48 frames. You can edit the two allocated samples.
Packing preserves the original transfer padding, selector 3, and program
layout. Export rejects unrecognized padding and other unresolved references.

Packing a key-range change and a tuning change together uses the same pitch
context as export. Each key must map exactly to a representable VAB tuning
after integer-cent quantization. If no center and shift reproduce all the
requested keys, packing fails.

With `--allow-approximations`, an initial zero pitch produces a silent
SoundFont zone. The export identifies the affected keys and keeps their
original sample PCM. A later pitch change can activate the PSX source
while the SoundFont zone stays silent. Packing rejects incompatible edits
to pitch, sample assignment and initial PCM.

Music exports include all 128 VAB program slots. Empty programs play silence.
To populate one, assign 1–16 existing tone instruments to its SF2 preset and
make the same assignments to its bank-128 percussion alias, then run `pack`.
Layers must share their source program controls. Edits to a shared instrument
also affect its original users. Packing checks each VAB, EMI and game layout
capacity before writing. Use the XML from the current export.

### Encoded delivery

Add `--format ogg` or `--format mp3` to a supported render mode to publish
`render.ogg` or `render.mp3` alongside the inspectable WAV and report. Vorbis
uses quality 0.7 with stereo coupling disabled; optional `--quality 0.7` states
that setting explicitly. MP3 uses 192 kbit/s, optionally stated with
`--bitrate 192`. Other qualities or bitrates fail. PC encoded delivery accepts
32000, 44100 and 48000 Hz; PSX requires 44100 Hz. No rate conversion is implicit.

The report's `delivery` object records encoder identity, settings, hashes and
presentation frames. Every MP3 output is decoded in Rust before publication;
its report also retains delay, padding, decoder identity and per-channel error.
Nonzero channels require at least 30 dB SNR and absolute gain error at most
0.01. Silent channels permit decoded peak at most one PCM16 unit. Failed
presentation or content quality publishes nothing, including the retained
full-band noise case. Vorbis uses independent representative quality evidence
and does not measure decoded error per output. This numerical policy does not
establish perceptual transparency or game playback fidelity.

### Standalone player

The full repository's GCC 2.7.2 toolchain builds a PS-X EXE for the selected
song. For example, run the following command with the original US files.

```sh
bin/harness audio compile --mode music \
  --archive out/extracted/BIN/BGM/BGM000.EMI \
  --executable out/extracted/SLUS_004.22 --sequence 0 \
  --disc-root out/extracted --output out/music-player --json
```

The new output directory contains `player.exe`, build sources, embedded assets,
`player.json`, and `build.log`. Music and SFX play from embedded assets. Vocal mode
uses the original US disc, declared with `--disc CUE` and mounted at playback.
The console or emulator supplies the BIOS. The extracted disc root must contain the original
US `BIN/ETC/FIRST.EMI` and `BIN/ETC/DEMO.EMI` for the font and title logo. It defaults
to the executable's directory. The executable must match the supported US profile.
Use `--repo-root PATH` when running a source-package build outside the full checkout.
`--layout 0|1|2` uses the same capacity rules as PSX rendering.

Use `--mode sfx` with one or more DRG EMI banks for the effects view. Cross
dispatches an unambiguous local game cue for the selected physical sample.
Use `--mode vocal --disc CUE` to play the qualified Japanese vocal cue `0x2000`
through the original XA driver. See the [player build instructions](player/README.md)
for the supported media layout, controls, and rebuild commands.

The C89 player retains the original runtime image and calls its audio driver and
8x8 glyph renderer. One note-call hook associates SPU voices with the selected
sequence's 16 MIDI channels. Each channel has a pulsing activity icon and a vertical
meter derived from voice volume and envelope levels, with visual decay. These
meters do not measure mixed PCM. The screen shows 30-frame non-drop SMPTE timecode
(`HH:MM:SS:FF`) and a smaller `bar:beat:tick` display, the EMI basename, the reduced
game logo, player version, and author `deitydragon`. SMPTE advances once per two
NTSC VBlanks. Musical time uses the live driver's elapsed delta and remaining
delay, the selected sequence's PPQN, and its time signature; it follows tempo
changes. Bars and beats start at 1, ticks at 0. Musical time continues across
controller loops and resets on a whole-sequence restart. The glyph renderer
supports separate width and height scaling; the player uses 8x8 and 6x6 glyphs.
Archive basenames must fit 36 ASCII bytes using letters, digits, spaces, periods,
underscores or hyphens. Lowercase and underscore glyphs are copied from the game's
font into its ASCII slots.

Encoded loops continue through the original driver. When a sequence ends, the
player restarts it indefinitely; SMPTE time continues across restarts. The output
retains the complete original US runtime, with the note-call hook, rather than
claiming a separately linked driver. Keep generated media and executable files
local. See [player build instructions](player/README.md) to rebuild the generated
project. Emulator playback does not establish hardware audio fidelity.

### Playback scope

The owned driver covers the documented music, repeated SFX and vocal/XA
playback contexts. Those checks use
[PCSX-Redux Agentic](https://github.com/loopyd/pcsx-redux-agentic) as the
reference. Arbitrary incoming game state and hardware fidelity remain
unverified.

## PSX playback timing

For PSX music and XA, `output_clock.model` is `pcsx_redux_cycles`. The SPU produces
one stereo frame every 768 guest cycles at 44,100 Hz. A note can start and
release on successive sequencer ticks even when the caller reads both in
one PCM block. For XA, each sample boundary reads the next queued CD frame
or silence if the queue is empty. The sample phase continues from startup
through playback and the release tail.

Cold-bank effects use `pcsx_redux_cooperative`. The scheduler primes
the producer before the first guest instruction. Every 200,000 retired
opcodes and at CPU audio waits, the consumer delivers 441 frames at normal
speed, then the producer refills the queue.

Both clocks preserve state across guest calls. The guest reads voice
envelopes at the CPU access cycle. Playback starts from reset and omits the
rest of the game frame loop. See the
[playback API](docs/playback.md) for decoding and seeking.
