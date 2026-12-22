# Audio C ABI

Link [bof3audio.h](../crates/bof3-audio-capi/include/bof3audio.h) with `libbof3audio.a` on Linux x86-64. Check that `bof3audio_v1_abi_version()` equals `BOF3AUDIO_ABI_VERSION`. The header declares the types, numeric status codes, limits and ownership rules for every `bof3audio_v1_` entry point. The library reads caller-supplied bytes. Only the examples open paths.

## Build and run

From the repository root, build the archive and link the C11 and C++17 clients. The script tests generated inputs and accepts an optional second argument `out/extracted` for US media.

```sh
cargo +1.98.1 build --locked --offline --release -p bof3-audio-capi \
  --manifest-path tools/rust/bof3-audio/Cargo.toml --target-dir build/tools/rust/bof3-audio
release=build/tools/rust/bof3-audio/release
sh tools/rust/bof3-audio/crates/bof3-audio-capi/tests/check.sh "$release"
```

For your own program, add the package's `include` directory to the compiler search path and link `"$release/libbof3audio.a" -ldl -lpthread -lm` after the object files. Use a fresh output directory for each example. The [C exporter](../crates/bof3-audio-capi/examples/export.c) and [C++ rebuilder](../crates/bof3-audio-capi/examples/repack.cpp) print the JSON report to standard output.

```sh
client=$release/capi
source=out/extracted/BIN/BGM/BGM000.EMI
"$client/export" export '{"schema":"bof3.audio-request/v1","options":{"bank":{"reference_rate":44100}}}' out/bank "$source"
"$client/repack" '{"schema":"bof3.audio-request/v1","options":{"mode":"audio"}}' out/bank out/rebuilt
"$client/export" verify '{"schema":"bof3.audio-request/v1","options":{}}' - out/rebuilt/archives/*.EMI "$source"
```

## Exchange files in memory

Pass an array of `bof3audio_source` values in `bof3audio_input.sources`. Keep stable logical names, including the original filename and extension. Encode names and JSON as UTF-8 without a terminating NUL. Supply the XML, preserved sources and editable files under the exact relative names returned by export. A repack consumes the whole set. Keep diagnostic JSON outside it.

For each operation, supply `request_json` with schema `bof3.audio-request/v1` and an `options` object. Use the same input on every pass. Zero all unused fields. An empty `pitch_context` (null pointer and size zero) selects the initialized US driver. Music export, music repack and PC archive playback also accept a frozen pitch JSON override in that byte span. Use the same override when repacking.

1. Pass a zeroed `bof3audio_output`. On success, read `count` and `report_json.size`.
2. If `count` is positive, provide that many zeroed `bof3audio_file` descriptors and set `capacity` to the descriptor count. Call again for each `name.size` and `bytes.size`.
3. Supply all name, payload and report buffers together, with capacities in bytes. Call again and consume only the reported sizes after success.

Each pass runs the operation. A short array or buffer returns `BOF3AUDIO_INSUFFICIENT_CAPACITY` with required sizes for the descriptors that fit. No failure publishes any file or report bytes. Keep writable regions separate from one another and from inputs. The caller owns all these buffers.

## Select and edit assets

The table shows the `options` object only. Use stable IDs from the catalog when an abbreviated ID matches several sources.

| Operation | Options | Input and report |
| --- | --- | --- |
| `catalog` | `{}` | Named EMI and STR sources. `bof3.audio-catalog/v1` lists assets, sources and mappings. |
| `select` | `{"asset":{"mode":"audio","kind":"xa_cue","id":"8192"}}` or `{"music_cue":1}` | Same sources. `bof3.audio-selection/v1` contains one `source` and one `asset`. |
| `export` | `{"bank":{"reference_rate":44100}}` | EMI banks. `bof3.audio-extract-report/v2` records the WAV reference rate and selection. |
| `export` | `{"soundfont":{"id":"0","allow_approximations":true}}` | One EMI bank. `bof3.soundfont-extract-report/v1` identifies the bank and its playback approximations. Repack the complete set with `{"mode":"music"}`. |
| `export` | `{"music":{"loops":2,"allow_approximations":true}}` | Music EMI. `bof3.music-extract-report/v1` describes MIDI and SoundFont conversion. |
| `export` | `{"xa":{"kind":"cue","id":"8192","arithmetic":"split_floor","history":"continuous_selected_stream"}}` | STR payloads. `bof3.xa-extract-report/v1` records the XA arithmetic and initial state. |
| `repack` | `{"mode":"audio"}` or `{"mode":"music"}` | Complete named export. Returns rebuilt sources and `pack.json` with `bof3.audio-pack-report/v1`, `bof3.music-pack-report/v1` or `bof3.xa-pack-report/v1`. |
| `verify` | `{}` | Test source followed by an optional original. Read individual checks in `bof3.audio-verification/v3` even when the operation succeeds. |

For asset selection, choose mode `audio` or `music`. Optional `kind` accepts `bank`, `sample`, `song`, `sequence`, `xa_stream` and `xa_cue`. Each export accepts an optional string `id`. Banks also accept `role` set to `sfx`. The reference rate must represent a nonzero 14-bit SPU pitch exactly.

XA export accepts `stream`, `cue` or `views`. Choose `split_floor` or `combined_rounded` and `zero_per_exported_asset` or `continuous_selected_stream`. The `views` option requires continuous history. Overlapping views must agree on shared sectors. XA repack accepts `padding` set to `zero` to pad short WAVs. The default `reject` requires the original length. Neither setting allows longer audio.

## Render and stream PCM

Both `render` and `decoder_open` use a single `selection` in `options`. The [C++ playback client](../crates/bof3-audio-capi/examples/playback.cpp) writes interleaved signed PCM16 to standard output. This example selects the first PSX sequence.

```sh
request='{"schema":"bof3.audio-request/v1","options":{"selection":{"psx":{"sequence":0,"body":{"kind":"duration","value":44100},"release_frames":8820,"safety_frames":26460000}}}}'
"$client/playback" "$request" "$source" > out/song.pcm
"$client/export" render "$request" out/song "$source"
```

Use one of these keys under `selection`. All five take `release_frames` and `safety_frames`. Each count uses output frames at the selected rate. See [PCM playback](playback.md) for timing limits, stop conditions and the raw DATA track and TOC requirements.

| Key | Sources in order | Other fields | Render report |
| --- | --- | --- | --- |
| `psx` | Music EMI | `sequence`, optional `layout`, `body` with `kind` set to `duration` or `loops` and an integer `value` | `bof3.psx-render/v6` |
| `effects` | Bank EMI | `header_entry`, `body_entry`, optional `layout`, `history` set to `cold`, `duration_frames`, `selection` as shown below | `bof3.psx-effects-render/v5` |
| `xa` | Raw DATA track, disc TOC JSON | Packed integer `cue`, `history` set to `cold`, optional `duration_frames` | `bof3.xa-render/v4` |
| `midi` | MIDI, SoundFont 2 | `sample_rate`, `repeats`, optional `duration_frames` | `bof3.audio.pc-render/v1` |
| `pc_archive` | Music EMI | `sequence`, optional `loops`, `allow_approximations` set to `true`, `playback` containing all MIDI fields including release and safety | `bof3.audio.pc-archive-render/v2` |

For `effects.selection`, use `{"kind":"game_cue","auxiliary_entry":1,"row":0}` or `{"kind":"sdk_note","note":{"voice":7,"program":0,"tone":0,"key":24,"fine":0,"left":100,"right":100}}`. Supply entry numbers and keys for the selected bank.

Offline rendering always delivers `render.wav`. Set `encoding` alongside `selection` to `ogg` or `mp3` to request an additional compressed file. A decoder accepts the default `wav` only. After opening, release the input buffers and keep the opaque handle. Query its sample rate and next frame with `decoder_format` and `decoder_position`. Check `end_known` before using the exclusive end.

Use one active caller per handle on a worker thread. Request up to 65,536 frames per `decoder_read`, with room for two `int16_t` samples per frame, left first. Passing null PCM and zero capacity queries the required frames. A short buffer leaves the PCM and position untouched. Consume only `block.frames` and stop when `block.end` is one. A seek may replay from zero. Failed seeks preserve the previous stream. After an engine fault, restart or release. Call `decoder_release` exactly once.

## Handle failures

Check `result.status` on every call. `BOF3AUDIO_EDIT_CAPACITY` means the edit violates the medium's allocation. `BOF3AUDIO_EDIT_CONFLICT` means the inputs disagree. Increasing a destination buffer only helps with `BOF3AUDIO_INSUFFICIENT_CAPACITY`.

The NUL-terminated summary fits 1,024 bytes including the terminator. `message_size` gives the original UTF-8 byte count excluding NUL. To obtain full domain details, supply a zeroed `error_json` descriptor and repeat with its requested byte capacity. The status remains the original error. `bof3.audio-error/v1` includes the kind, detail and causes. For a live decoder, query and fill `decoder_error` before the next successful read, seek or restart. Invalid storage and caught panics return a summary only.
