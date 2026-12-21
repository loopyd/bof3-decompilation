#ifndef BOF3TEXTURES_H
#define BOF3TEXTURES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BOF3TEXTURES_ABI_VERSION 1
#define BOF3TEXTURES_MESSAGE_BYTES 1024
#define BOF3TEXTURES_NAME_BYTES 64
#define BOF3TEXTURES_MAX_FILES 65536
#define BOF3TEXTURES_MAX_SOURCE_NAME_BYTES 1024
#define BOF3TEXTURES_MAX_REQUEST_BYTES 1048576

typedef uint32_t bof3textures_status;
enum {
    BOF3TEXTURES_OK = 0,
    BOF3TEXTURES_INVALID_INPUT = 1,
    BOF3TEXTURES_MISSING_SOURCE = 2,
    BOF3TEXTURES_EDIT_CONFLICT = 3,
    BOF3TEXTURES_INSUFFICIENT_CAPACITY = 4,
    BOF3TEXTURES_VERIFICATION_FAILED = 5,
    BOF3TEXTURES_UNSUPPORTED_RELEASE = 6,
    BOF3TEXTURES_STALE_INDEX = 7,
    BOF3TEXTURES_CODEC_ERROR = 8,
    BOF3TEXTURES_INCOMPLETE = 9,
    BOF3TEXTURES_INTERNAL_ERROR = 10
};

typedef struct {
    bof3textures_status status;
    size_t message_size;
    char message[BOF3TEXTURES_MESSAGE_BYTES];
} bof3textures_result;

typedef struct {
    const uint8_t *data;
    size_t size;
} bof3textures_bytes;

typedef struct {
    bof3textures_bytes name;
    bof3textures_bytes bytes;
} bof3textures_source;

typedef struct {
    const bof3textures_source *items;
    size_t count;
} bof3textures_sources;

typedef struct {
    uint8_t *data;
    size_t capacity;
    size_t size;
} bof3textures_buffer;

typedef struct {
    bof3textures_buffer bytes;
    char name[BOF3TEXTURES_NAME_BYTES];
} bof3textures_archive;

/*
 * Pass initialized, naturally aligned descriptors and live, contiguous spans.
 * Sizes and capacities count bytes, except for array counts, which count items.
 * A source or archive array may hold up to BOF3TEXTURES_MAX_FILES entries.
 * A null data pointer requires zero length. Every writable span, including
 * descriptors and count, must be disjoint from all other spans. Keep memory
 * stable for the call. The caller owns all storage and frees it after use.
 *
 * Pass UTF-8 without a terminator for source names and JSON requests. Each
 * name is limited to BOF3TEXTURES_MAX_SOURCE_NAME_BYTES and each request to
 * BOF3TEXTURES_MAX_REQUEST_BYTES. Oversized inputs return INVALID_INPUT.
 * The returned message is NUL-terminated UTF-8. message_size counts all
 * bytes before truncation. Use bof3textures_v1_conflicts for full conflicts.
 * An error may update required sizes and count but never writes payloads or names.
 *
 * Zero-initialize every output descriptor to query all required sizes.
 * Supply all buffers together to fill them. Each size receives the required
 * byte count. A short buffer prevents all copies. JSON outputs omit the NUL.
 */
bof3textures_result bof3textures_v1_resolve(
    bof3textures_sources sources, bof3textures_bytes request_json,
    bof3textures_buffer *target_json);

bof3textures_result bof3textures_v1_export(
    bof3textures_sources sources, bof3textures_bytes request_json,
    bof3textures_buffer *image, bof3textures_buffer *companion);

/*
 * First pass NULL, 0 and a valid count pointer. Next pass count zeroed
 * descriptors to obtain NUL-terminated logical names and byte sizes.
 * Finally assign every data pointer and capacity and repeat to fill.
 */
bof3textures_result bof3textures_v1_repack(
    bof3textures_bytes image, bof3textures_bytes companion,
    bof3textures_archive *archives, size_t capacity, size_t *count);

/*
 * Repeat an edit-conflict check on the same pair. Query and fill detail
 * as above. OK returns every conflict as UTF-8 without a trailing NUL, or
 * zero bytes for a valid pair with no conflict. Other errors propagate.
 */
bof3textures_result bof3textures_v1_conflicts(
    bof3textures_bytes image, bof3textures_bytes companion,
    bof3textures_buffer *detail);

bof3textures_result bof3textures_v1_verify(
    bof3textures_bytes image, bof3textures_bytes companion,
    bof3textures_sources archives, bof3textures_buffer *report_json);

#ifdef __cplusplus
}
#endif

#endif
