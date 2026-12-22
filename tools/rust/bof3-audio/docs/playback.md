# PCM playback

Use `bof3_audio::render::Decoder` on a worker thread. A decoder has one active caller. It has no audio device, background thread or real-time deadline. A host can queue completed blocks for its audio callback.

## Read and seek

Run the [example](../crates/bof3-audio/examples/playback.rs) from the repository root with a US music archive. It reads 1,024 frames, seeks back to frame 440, checks 256 frames against that first block and reports frame 696 as the next position.

```sh
rustup run 1.98.1 cargo run --manifest-path tools/rust/bof3-audio/Cargo.toml \
  --target-dir build/tools/rust/bof3-audio --locked --offline --release -p bof3-audio --example playback -- out/extracted/BIN/BGM/BGM000.EMI
```

`Decoder::open(selection)` prepares the supplied bytes and starts playback. To separate parsing from startup, call `Prepared::try_from(selection)` and then `prepared.open()`. The caller can release all input buffers after preparation. A source name identifies a buffer in reports and errors. The library never opens that name as a path.

Each output frame contains two signed 16-bit samples, left then right. Counts, positions, duration, release and safety limits use **frames** at `decoder.format().sample_rate`. Frame zero starts the delivered audio. `position()` identifies the next frame. `end()` returns an exclusive bound including the release tail, or `None` until the renderer discovers the stop.

- Pass up to 65,536 frames to `read`. Size the destination with `block_samples(requested)`. A zero request returns the end status without advancing.
- Consume only the first `2 * block.frames` samples. The last block can be short. `block.end` is true on the final block and on subsequent empty reads.
- A short destination or invalid size leaves the output and position unchanged. A failed engine read writes no samples. Use `restart()` to recover from that fault.
- `seek(frame)` accepts zero through the exclusive end. The decoder starts a fresh renderer, replays up to the requested frame in blocks of at most 4,096 frames and replaces the active state only on success. Seeking to the current position does no work. An invalid target, timeout or replay failure preserves the previous stream.
- `restart()` opens the original selection again at frame zero. A seek or restart can briefly retain two active renderer states. Seek cost grows with the destination frame, including for backward seeks.

The decoder keeps parsed media, timing and synthesis state, a bounded PCM block and any remainder from the current guest call. A short read can run a whole guest call or synthesizer block. Opening a decoder does not generate a complete PCM track.

## Select a renderer

| Selection | Input | Output and stop condition |
| --- | --- | --- |
| `Psx` | US music EMI and independent sequence index 0 through 3 | 44,100 Hz. Choose a fixed body or a bound on infinite-loop traversals. Finite loops keep their encoded counts and an end marker can stop the body. |
| `Effects` | EMI header and body entries with one cold SDK note or local cue row | 44,100 Hz. Supply a duration and release. Repeated histories and cross-bank cues are unsupported. |
| `Xa` | Complete first raw DATA track, TOC bytes and packed US cue ID | 44,100 Hz. Start cold, play to idle after Pause or request cancellation at a duration. |
| `Midi` | SMF and SoundFont 2 bytes | 16,000 through 192,000 Hz. Each repeat resets synthesis. A fixed duration cuts the song short or sustains its final state. |
| `PcArchive` | Music EMI, sequence index and explicit `allow_approximations` consent | Same rates as MIDI. Choose a duration or bounded loop expansion. Play the expanded sequence once. Leave `pitch_context` unset to use initialized US pitch data. |

XA requires 2,352-byte sectors with original headers. Extracted STR payloads lack those headers. The decoder owns a copy of the DATA track and shares it across replays. Allow memory for both the caller buffer and that copy when opening. The TOC is UTF-8 JSON with schema `bof3.disc-toc/v1`, a `tracks` array and `lead_out_lba`. Each track has `kind`, `pregap_lba`, `start_lba` and `end_lba`. The first track has kind `data`, starts at LBA zero and ends at the raw sector count. Subsequent `audio` tracks describe geometry only. The selected XA extent must match a complete recognized US source.

Set `safety_frames` to cover the body and release. PSX music, effects and XA accept at most 600 seconds. XA needs time to finish cancellation and reach idle. Guest execution has separate instruction limits. PC playback also checks the RIFF size limit. These budgets bound media work and output length. They do not impose a wall-clock deadline.

## Render files

The CLI uses the guest embedded in the build. To inspect its identity before comparing renders, run `build/tools/rust/bof3-audio/release/bof3-audio doctor --json`. Use the [driver guide](../driver/README.md) to compare the hashes with an explicit guest export. For PC music, retain any pitch context you supplied at extraction.

`render::offline(selection)` drains the same playback logic into a complete PCM16 wave and a report. The decoder and the WAV contain the same frames. Use the decoder for incremental playback.

Use `rendered.deliver(Encoding::Wave)` for WAV bytes. `Encoding::Vorbis` adds Ogg Vorbis at quality 0.7 without coupling. `Encoding::Mp3` adds MP3 at 192 kbit/s after timing and quality checks. Both compressed encoders accept 32,000, 44,100 and 48,000 Hz without resampling. Publish only after success and call `delivery.verify` on reopened files.

The report records timing, conversion statistics and renderer limitations. For PC archive playback, `bof3.audio.pc-archive-render/v2` includes the selected sequence, tempo, loop limits and pitch context. Use [music export](interchange.md) for event-to-source mappings and preservation XML.

PC synthesis approximates the game. Agreement between streaming and offline output checks consistency within this library. Independent hardware fidelity remains unverified.
