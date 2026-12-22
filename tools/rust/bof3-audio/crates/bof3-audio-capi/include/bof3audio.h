#ifndef BOF3AUDIO_H
#define BOF3AUDIO_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BOF3AUDIO_ABI_VERSION 1
#define BOF3AUDIO_MESSAGE_BYTES 1024
#define BOF3AUDIO_MAX_FILES 65536
#define BOF3AUDIO_MAX_SOURCE_NAME_BYTES 1024
#define BOF3AUDIO_MAX_REQUEST_BYTES 1048576
#define BOF3AUDIO_MAX_BLOCK_FRAMES 65536
#define BOF3AUDIO_LEFT_RIGHT 1

typedef uint32_t bof3audio_status;
enum {
    BOF3AUDIO_OK = 0,
    BOF3AUDIO_INVALID_INPUT = 1,
    BOF3AUDIO_MISSING_SOURCE = 2,
    BOF3AUDIO_EDIT_CONFLICT = 3,
    BOF3AUDIO_INSUFFICIENT_CAPACITY = 4, /* Caller storage is short. */
    BOF3AUDIO_VERIFICATION_FAILED = 5,
    BOF3AUDIO_UNSUPPORTED = 6,
    BOF3AUDIO_STALE = 7, /* Reserved for stale evidence. */
    BOF3AUDIO_CODEC_ERROR = 8,
    BOF3AUDIO_INCOMPLETE = 9, /* Reserved for incomplete evidence. */
    BOF3AUDIO_INTERNAL_ERROR = 10,
    BOF3AUDIO_AMBIGUOUS = 11,
    BOF3AUDIO_EDIT_CAPACITY = 12, /* The edit exceeds a media limit. */
    BOF3AUDIO_INVALID_SEEK = 13,
    BOF3AUDIO_TIMEOUT = 14
};

typedef struct {
    bof3audio_status status;
    size_t message_size;
    char message[BOF3AUDIO_MESSAGE_BYTES];
} bof3audio_result;

typedef struct {
    const uint8_t *data;
    size_t size;
} bof3audio_bytes;

typedef struct {
    bof3audio_bytes name;
    bof3audio_bytes bytes;
} bof3audio_source;

typedef struct {
    const bof3audio_source *items;
    size_t count;
} bof3audio_sources;

typedef struct {
    bof3audio_sources sources;
    bof3audio_bytes request_json;
    bof3audio_bytes pitch_context;
} bof3audio_input;

typedef struct {
    uint8_t *data;
    size_t capacity;
    size_t size;
} bof3audio_buffer;

typedef struct {
    bof3audio_buffer name;
    bof3audio_buffer bytes;
} bof3audio_file;

typedef struct {
    bof3audio_file *files;
    size_t capacity;
    size_t count;
    bof3audio_buffer report_json;
} bof3audio_output;

/*
 * Link independently on Linux x86-64 with libbof3audio.a -ldl -lpthread -lm.
 * The caller owns all descriptors and buffers. Keep them live, naturally
 * aligned and stable until return. Each nonempty span must fit in one
 * accessible allocation, occupy at most PTRDIFF_MAX bytes and not wrap an
 * address. Initialize all descriptors and input bytes. Writable spans,
 * including descriptors, must be exclusive and disjoint from all other
 * spans. The library cannot detect dangling pointers or allocation bounds.
 * Independent calls can run concurrently.
 *
 * A null data or items pointer requires zero length. Lengths and capacities
 * count bytes except source counts and output file counts and capacities,
 * which count descriptors. Both arrays obey BOF3AUDIO_MAX_FILES. Names are
 * nonempty UTF-8 without NUL. Input names and requests obey the byte limits
 * above. JSON and output names have no terminator. Zero unused fields.
 *
 * Use {"schema":"bof3.audio-request/v1","options":{...}}. Supply all named
 * inputs on every call. Use {NULL, 0} for initialized US pitch. Music and
 * SoundFont export, music repack and PC archive playback accept a pitch JSON
 * override. Use the same override when repacking. See docs/c-abi.md for
 * selectors, option fields, report schemas and complete examples.
 *
 * First pass a zeroed output to query count and report_json.size. For a
 * file set, provide count zeroed files and set capacity to count. Repeat to
 * obtain all name.size and bytes.size values. Allocate every name, payload
 * and report together, set data and capacity, then repeat to fill. A short
 * array or buffer returns INSUFFICIENT_CAPACITY with count, report size and
 * both sizes for each fitting descriptor. No failure writes names, payloads
 * or report bytes. The order is stable for unchanged inputs.
 *
 * message is a NUL-terminated UTF-8 summary. message_size counts its original
 * bytes before truncation, excluding NUL. Pass NULL to omit error_json.
 * For domain failures, pass a zeroed descriptor, then repeat with the
 * indicated capacity to obtain bof3.audio-error/v1. A short diagnostic
 * buffer receives only its required size. The original error status persists.
 * Invalid storage and caught panics return only the summary. Ignore output
 * fields in those cases.
 */
uint32_t bof3audio_v1_abi_version(void);

/* Empty options. Returns bof3.audio-catalog/v1 with game mappings. */
bof3audio_result bof3audio_v1_catalog(
    bof3audio_input input, bof3audio_output *output, bof3audio_buffer *error_json);

/* Select by asset or music_cue. Returns bof3.audio-selection/v1. */
bof3audio_result bof3audio_v1_select(
    bof3audio_input input, bof3audio_output *output, bof3audio_buffer *error_json);

/* Select bank, soundfont, music or xa. Returns editable members and an extract report. */
bof3audio_result bof3audio_v1_export(
    bof3audio_input input, bof3audio_output *output, bof3audio_buffer *error_json);

/* Supply the entire named export. Returns complete sources and pack.json. */
bof3audio_result bof3audio_v1_repack(
    bof3audio_input input, bof3audio_output *output, bof3audio_buffer *error_json);

/* Select psx, effects, midi, pc_archive or xa. Returns render.wav, optional
 * render.mp3 or render.ogg, and the renderer's report. */
bof3audio_result bof3audio_v1_render(
    bof3audio_input input, bof3audio_output *output, bof3audio_buffer *error_json);

/* Empty options. Supply the test file first and an optional original second.
 * OK means the comparison ran. Inspect each bof3.audio-verification/v3 check. */
bof3audio_result bof3audio_v1_verify(
    bof3audio_input input, bof3audio_output *output, bof3audio_buffer *error_json);

typedef struct bof3audio_decoder bof3audio_decoder;

typedef struct {
    uint32_t sample_rate;
    uint16_t channels;
    uint16_t order;
} bof3audio_format;

typedef struct {
    uint64_t frame;
    uint64_t end_frame;
    uint32_t end_known;
} bof3audio_position;

typedef struct {
    uint64_t required_frames;
    uint64_t frames;
    uint32_t end;
} bof3audio_block;

/*
 * Open uses the render selection without a compressed encoding. It retains
 * its own inputs. Release the caller's buffers after return. A successful
 * open transfers one opaque handle. Use one active caller per handle,
 * including release. Pass the handle unchanged. Never free it yourself.
 * Schedule playback and replay on a worker without a real-time deadline.
 *
 * Format reports frames per second and two interleaved signed PCM16 samples
 * in BOF3AUDIO_LEFT_RIGHT order. Position is the next zero-based output
 * frame. When end_known is one, end_frame is the exclusive end including
 * release. All counts and capacities below are frames, never bytes.
 */
bof3audio_result bof3audio_v1_decoder_open(
    bof3audio_input input, bof3audio_decoder **decoder, bof3audio_buffer *error_json);

bof3audio_result bof3audio_v1_decoder_format(
    bof3audio_decoder *decoder, bof3audio_format *format);

bof3audio_result bof3audio_v1_decoder_position(
    bof3audio_decoder *decoder, bof3audio_position *position);

/*
 * Request at most BOF3AUDIO_MAX_BLOCK_FRAMES. Pass NULL, 0 for a size query.
 * A query or short capacity reports required_frames without writing PCM
 * or advancing. A successful read initializes only the reported number of
 * complete frames. The final block may be short. end is one on that block
 * and later empty reads.
 * After an engine fault, restart before reading again or release the handle.
 */
bof3audio_result bof3audio_v1_decoder_read(
    bof3audio_decoder *decoder, uint64_t requested_frames,
    int16_t *pcm, uint64_t capacity_frames, bof3audio_block *block);

/* Seek accepts the exclusive end. Failed replay preserves position and PCM. */
bof3audio_result bof3audio_v1_decoder_seek(bof3audio_decoder *decoder, uint64_t frame);

bof3audio_result bof3audio_v1_decoder_restart(bof3audio_decoder *decoder);

/* Query and fill the last read, seek or restart domain failure without
 * replay. The next successful read, seek or restart clears it. A size
 * query leaves it unchanged. */
bof3audio_result bof3audio_v1_decoder_error(
    bof3audio_decoder *decoder, bof3audio_buffer *error_json);

/* Release once, including after an error. The handle becomes invalid. */
bof3audio_result bof3audio_v1_decoder_release(bof3audio_decoder *decoder);

#ifdef __cplusplus
}
#endif

#endif
