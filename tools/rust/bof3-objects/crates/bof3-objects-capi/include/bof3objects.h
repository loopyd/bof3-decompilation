#ifndef BOF3OBJECTS_H
#define BOF3OBJECTS_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

#define BOF3OBJECTS_ABI 1u
enum {
    BOF3OBJECTS_OK, BOF3OBJECTS_INCOMPATIBLE, BOF3OBJECTS_INVALID,
    BOF3OBJECTS_MISSING, BOF3OBJECTS_STALE, BOF3OBJECTS_CONFLICT,
    BOF3OBJECTS_CAPACITY, BOF3OBJECTS_VERIFICATION, BOF3OBJECTS_INTERNAL
};
enum { BOF3OBJECTS_ORIGINAL, BOF3OBJECTS_PACKAGE, BOF3OBJECTS_CANDIDATE, BOF3OBJECTS_REQUIRED };
enum { BOF3OBJECTS_COUNT, BOF3OBJECTS_DESCRIBE, BOF3OBJECTS_EXECUTE };

typedef struct { const uint8_t *data; size_t length; } bof3objects_bytes;
typedef struct { uint32_t kind; bof3objects_bytes name, bytes; } bof3objects_input;
typedef struct {
    uint8_t *data;
    size_t capacity, required;
    char name[256];
} bof3objects_output;
typedef struct {
    uint32_t abi, phase;
    size_t input_size, output_size;
    const bof3objects_input *inputs;
    size_t count;
    bof3objects_output *outputs;
    size_t capacity;
    bof3objects_bytes query;
} bof3objects_request;
typedef struct { uint32_t status; size_t count; char message[512]; } bof3objects_result;

/* Pass initialized descriptors. Buffers stay live for one call. Each writable
   allocation must be exclusive and disjoint from other spans. Only zero lengths
   permit null. At most 4096 descriptors, 255 UTF-8 name bytes and 1 GiB input.
   Count, describe, then execute with identical inputs and exact or larger
   capacities. A shortage updates required sizes but writes no payload. */
uint32_t bof3objects_abi_version(void);
bof3objects_result bof3objects_index(bof3objects_request);
bof3objects_result bof3objects_query(bof3objects_request);
bof3objects_result bof3objects_export(bof3objects_request);
bof3objects_result bof3objects_import(bof3objects_request);
bof3objects_result bof3objects_verify(bof3objects_request);
#ifdef __cplusplus
}
#endif
#endif
