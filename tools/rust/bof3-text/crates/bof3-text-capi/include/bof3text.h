#ifndef BOF3TEXT_H
#define BOF3TEXT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BOF3TEXT_ABI_VERSION 1
#define BOF3TEXT_MESSAGE_BYTES 1024
#define BOF3TEXT_MAX_FILES 65536
#define BOF3TEXT_MAX_SOURCE_NAME_BYTES 1024
#define BOF3TEXT_MAX_REQUEST_BYTES 1048576

typedef uint32_t bof3text_status;
enum {
    BOF3TEXT_OK = 0,
    BOF3TEXT_INVALID_INPUT = 1,
    BOF3TEXT_MISSING_SOURCE = 2,
    BOF3TEXT_EDIT_CONFLICT = 3,
    BOF3TEXT_INSUFFICIENT_CAPACITY = 4, /* Caller buffer too small. */
    BOF3TEXT_VERIFICATION_FAILED = 5,
    BOF3TEXT_UNSUPPORTED = 6,
    BOF3TEXT_STALE = 7, /* Original or protected metadata changed. */
    BOF3TEXT_CODEC_ERROR = 8,
    BOF3TEXT_INCOMPLETE = 9, /* No verified layout. */
    BOF3TEXT_INTERNAL_ERROR = 10,
    BOF3TEXT_AMBIGUOUS = 11,
    BOF3TEXT_EDIT_CAPACITY = 12 /* Edit exceeds or violates a media allocation. */
};

typedef struct {
    bof3text_status status;
    size_t message_size;
    char message[BOF3TEXT_MESSAGE_BYTES];
} bof3text_result;

typedef struct {
    const uint8_t *data;
    size_t size;
} bof3text_bytes;

typedef struct {
    bof3text_bytes name;
    bof3text_bytes bytes;
} bof3text_source;

typedef struct {
    const bof3text_source *items;
    size_t count;
} bof3text_sources;

typedef struct {
    bof3text_sources sources;
    bof3text_bytes request_json;
    bof3text_bytes document_json;
    bof3text_bytes rebuilt;
} bof3text_input;

typedef struct {
    uint8_t *data;
    size_t capacity;
    size_t size;
} bof3text_buffer;

/*
 * On Linux x86-64 link objects with libbof3text.a -ldl -lpthread -lm.
 * All storage belongs to the caller. Keep initialized descriptors naturally
 * aligned and each span live in one contiguous allocation until return.
 * Inputs must be readable and stable. Every writable span, including each
 * output descriptor, must be disjoint from every other span. Independent
 * calls may run concurrently. The library retains no pointers.
 *
 * count measures source descriptors. All other lengths and capacities count
 * bytes. A null data or items pointer requires zero length. No extent may
 * exceed PTRDIFF_MAX bytes or wrap an address. The BOF3TEXT_MAX_* limits above
 * also apply. The library cannot check allocation bounds or dangling pointers.
 *
 * Use nonempty UTF-8 source names with no NUL. Pass UTF-8 JSON without a
 * terminator. The request requires {"schema":"bof3.text-request/v1"}.
 * Optional selectors are source, entry, layout, bank and row. Layouts are
 * dialogue, battle, inline, record-names, monster-names and executable-ascii.
 * Bank rows start at 1. Other indices start at 0. Search accepts grep,
 * ignore_case and limit. Supply a nonempty grep for search. Zero-initialize
 * unused inputs.
 *
 * Each operation has one required output descriptor. Pass a zeroed descriptor
 * to query its size. Allocate that many bytes, set data and capacity, then
 * repeat the same call. A short buffer returns INSUFFICIENT_CAPACITY with the
 * required size. No failure writes output payload bytes. JSON has no final NUL.
 *
 * message contains a NUL-terminated UTF-8 summary. message_size is its full
 * length before truncation, excluding NUL. For full domain errors pass a
 * zeroed error_json descriptor, then repeat with the indicated size to get
 * bof3.text-error/v1. The original status persists. A short diagnostic buffer
 * receives only the required size. Pass NULL to omit diagnostics. Invalid
 * descriptors, invalid source names, limit violations and internal errors
 * return only the summary. Ignore sizes in those cases. See docs/c-abi.md.
 */
uint32_t bof3text_v1_abi_version(void);

/* Select and analyze return bof3.text-selection/v1 with physical offsets. */
bof3text_result bof3text_v1_select(
    bof3text_input input, bof3text_buffer *selection_json, bof3text_buffer *error_json);

/* Search returns bof3.text-search/v1 with ordered literal byte spans. */
bof3text_result bof3text_v1_search(
    bof3text_input input, bof3text_buffer *hits_json, bof3text_buffer *error_json);

bof3text_result bof3text_v1_analyze(
    bof3text_input input, bof3text_buffer *analysis_json, bof3text_buffer *error_json);

/*
 * Export returns the complete editable layout as bof3.dialogue-text/v3,
 * bof3.inline-text/v59, bof3.record-text/v1, bof3.monster-text/v1 or
 * bof3.executable-text/v19. Keep the original name and bytes for all edits.
 */
bof3text_result bof3text_v1_export(
    bof3text_input input, bof3text_buffer *document_json, bof3text_buffer *error_json);

/*
 * Supply document_json and omit bank and row for the remaining operations.
 * Validate returns bof3.text-validation/v1. Repack returns the full binary.
 */
bof3text_result bof3text_v1_validate(
    bof3text_input input, bof3text_buffer *validation_json, bof3text_buffer *error_json);

bof3text_result bof3text_v1_repack(
    bof3text_input input, bof3text_buffer *rebuilt, bof3text_buffer *error_json);

/*
 * Also supply rebuilt for verification. A completed comparison returns OK
 * and bof3.text-verification/v1. Check matches and first_difference.
 */
bof3text_result bof3text_v1_verify(
    bof3text_input input, bof3text_buffer *report_json, bof3text_buffer *error_json);

#ifdef __cplusplus
}
#endif

#endif
