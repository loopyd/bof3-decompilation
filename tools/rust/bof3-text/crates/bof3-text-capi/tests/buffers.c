#include "bof3text.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(BOF3TEXT_ABI_VERSION == 1, "requires version 1");
_Static_assert(sizeof(bof3text_status) == 4, "requires 32-bit status");

static bof3text_bytes text(const char *s)
{
    return (bof3text_bytes){(const uint8_t *)s, strlen(s)};
}

static void invalid(bof3text_input input, bof3text_buffer *output, bof3text_buffer *error)
{
    bof3text_result result = bof3text_v1_export(input, output, error);
    assert(result.status == BOF3TEXT_INVALID_INPUT);
    assert(result.message_size && result.message[0]);
}

static void check_memory(bof3text_input input)
{
    uint8_t storage[32];
    memset(storage, 0xa5, sizeof storage);
    bof3text_buffer output = {storage, sizeof storage, 19};
    bof3text_buffer error = {storage + 31, 1, 23};
    invalid(input, NULL, NULL);
    invalid(input, &output, &output);
    invalid(input, &output, &error);
    invalid(input, &output, (bof3text_buffer *)((uintptr_t)&output + 1));
    invalid(input, (bof3text_buffer *)((uintptr_t)&output + 1), NULL);
    assert(output.size == 19 && error.size == 23);

    output.data = NULL;
    invalid(input, &output, NULL);
    output.data = storage;
    output.capacity = SIZE_MAX;
    invalid(input, &output, NULL);
    output.data = (uint8_t *)UINTPTR_MAX;
    output.capacity = 1;
    invalid(input, &output, NULL);
    output.data = (uint8_t *)&output;
    invalid(input, &output, NULL);
    output.data = (uint8_t *)input.sources.items;
    invalid(input, &output, NULL);
    output.data = (uint8_t *)input.sources.items[0].bytes.data;
    invalid(input, &output, NULL);
    output.data = (uint8_t *)input.request_json.data;
    invalid(input, &output, NULL);
    output.data = storage;

    bof3text_input bad = input;
    bad.request_json.data = NULL;
    invalid(bad, &output, NULL);
    bad = input;
    bad.request_json.size = BOF3TEXT_MAX_REQUEST_BYTES + 1;
    invalid(bad, &output, NULL);
    bad = input;
    bad.sources.count = SIZE_MAX;
    invalid(bad, &output, NULL);
    bad = input;
    bad.sources.items = NULL;
    invalid(bad, &output, NULL);
    bad.sources.items = (const bof3text_source *)((uintptr_t)input.sources.items + 1);
    invalid(bad, &output, NULL);
    bad = input;
    bof3text_source source = input.sources.items[0];
    bad.sources.items = &source;
    source.bytes.size = SIZE_MAX;
    invalid(bad, &output, NULL);
    source.bytes = (bof3text_bytes){(const uint8_t *)UINTPTR_MAX, 2};
    invalid(bad, &output, NULL);
    source.bytes = (bof3text_bytes){NULL, 1};
    invalid(bad, &output, NULL);
    source.bytes = input.sources.items[0].bytes;
    source.name.size = BOF3TEXT_MAX_SOURCE_NAME_BYTES + 1;
    invalid(bad, &output, NULL);
    source.name = text("\xff");
    invalid(bad, &output, NULL);
    for (size_t i = 0; i < sizeof storage; ++i) assert(storage[i] == 0xa5);
}

typedef bof3text_result (*operation)(bof3text_input, bof3text_buffer *, bof3text_buffer *);

static bof3text_buffer collect(operation run, bof3text_input input)
{
    bof3text_buffer out = {0};
    assert(run(input, &out, NULL).status == BOF3TEXT_OK);
    const size_t needed = out.size;
    assert(needed && needed < SIZE_MAX);
    out.data = malloc(needed + 1);
    assert(out.data);
    memset(out.data, 0xa5, needed + 1);
    out.capacity = needed - 1;
    out.size = 0;
    assert(run(input, &out, NULL).status == BOF3TEXT_INSUFFICIENT_CAPACITY);
    assert(out.size == needed);
    for (size_t i = 0; i <= needed; ++i) assert(out.data[i] == 0xa5);
    out.capacity = needed;
    assert(run(input, &out, NULL).status == BOF3TEXT_OK);
    assert(out.size == needed && out.data[needed] == 0xa5);
    out.data[needed] = 0;
    return out;
}

static void check_json(operation run, bof3text_input input, const char *fragment)
{
    bof3text_buffer report = collect(run, input);
    assert(strstr((const char *)report.data, fragment));
    free(report.data);
}

static void check_failure(bof3text_input input, bof3text_status status, const char *fragment)
{
    uint8_t storage[4096];
    memset(storage, 0xa5, sizeof storage);
    bof3text_buffer out = {storage, sizeof storage, 0}, error = {0};
    bof3text_result result = bof3text_v1_repack(input, &out, &error);
    assert(result.status == status && result.message_size && result.message[0]);
    const size_t needed = error.size;
    assert(needed && needed < SIZE_MAX);
    error.data = malloc(needed + 1);
    assert(error.data);
    memset(error.data, 0xa5, needed + 1);
    error.capacity = needed - 1;
    error.size = 0;
    assert(bof3text_v1_repack(input, &out, &error).status == status);
    assert(error.size == needed);
    for (size_t i = 0; i <= needed; ++i) assert(error.data[i] == 0xa5);
    error.capacity = needed;
    assert(bof3text_v1_repack(input, &out, &error).status == status);
    assert(error.size == needed && error.data[needed] == 0xa5);
    error.data[needed] = 0;
    assert(strstr((const char *)error.data, "bof3.text-error/v1"));
    assert(strstr((const char *)error.data, fragment));
    for (size_t i = 0; i < sizeof storage; ++i) assert(storage[i] == 0xa5);
    free(error.data);
}

static void check_workflow(bof3text_input input)
{
    const bof3text_bytes original = input.sources.items[0].bytes;
    check_json(bof3text_v1_select, input, "\"file_offset\":2054");
    check_json(bof3text_v1_analyze, input, "\"shared_rows\":[2,3]");
    bof3text_input search = input;
    search.request_json = text("{\"schema\":\"bof3.text-request/v1\",\"grep\":\"Cat\"}");
    check_json(bof3text_v1_search, search, "\"match_offset\":2054");

    bof3text_buffer doc = collect(bof3text_v1_export, input);
    input.document_json = (bof3text_bytes){doc.data, doc.size};
    check_json(bof3text_v1_validate, input, "bof3.text-validation/v1");
    bof3text_buffer output = collect(bof3text_v1_repack, input);
    assert(output.size == original.size && !memcmp(output.data, original.data, original.size));
    free(output.data);

    bof3text_input bad = input;
    bad.sources = (bof3text_sources){0};
    check_failure(bad, BOF3TEXT_MISSING_SOURCE, "\"kind\":\"missing-source\"");
    bad = input;
    bad.request_json = text("{\"schema\":\"wrong\"}");
    check_failure(bad, BOF3TEXT_INVALID_INPUT, "\"kind\":\"invalid-input\"");
    char long_name[BOF3TEXT_MAX_SOURCE_NAME_BYTES + 1];
    memset(long_name, 'a', sizeof long_name - 1);
    long_name[sizeof long_name - 1] = 0;
    const bof3text_source two[] = {{text(long_name), original}, input.sources.items[0]};
    bad = input;
    bad.sources = (bof3text_sources){two, 2};
    bof3text_buffer query = {0};
    bof3text_result ambiguous = bof3text_v1_repack(bad, &query, NULL);
    assert(ambiguous.status == BOF3TEXT_AMBIGUOUS);
    assert(ambiguous.message_size > BOF3TEXT_MESSAGE_BYTES);
    assert(strlen(ambiguous.message) == BOF3TEXT_MESSAGE_BYTES - 1);
    check_failure(bad, BOF3TEXT_AMBIGUOUS, "memory.EMI");
    bof3text_source renamed = {text("other.EMI"), original};
    bad = input;
    bad.sources.items = &renamed;
    check_failure(bad, BOF3TEXT_STALE, "\"kind\":\"stale\"");

    char *first = strstr((char *)doc.data, "B{end}");
    assert(first);
    char *second = strstr(first + 1, "B{end}");
    assert(second);
    *first = 'D';
    check_failure(input, BOF3TEXT_EDIT_CONFLICT, "\"rows\":[2,3]");
    memcpy(first, "TooBig", 6);
    check_failure(input, BOF3TEXT_EDIT_CAPACITY, "\"needed\":6,\"available\":2");
    memcpy(first, "D{end}", 6);
    *second = 'D';
    output = collect(bof3text_v1_repack, input);
    assert(output.size == original.size && output.data[2058] == 'D');
    assert(!memcmp(output.data, original.data, 2058));
    assert(!memcmp(output.data + 2059, original.data + 2059, original.size - 2059));
    input.rebuilt = original;
    check_json(bof3text_v1_verify, input, "\"first_difference\":2058");
    input.rebuilt = (bof3text_bytes){output.data, output.size};
    check_json(bof3text_v1_verify, input, "\"matches\":true");
    assert(original.data[2058] == 'B');
    free(output.data);
    free(doc.data);
}

int main(void)
{
    assert(bof3text_v1_abi_version() == BOF3TEXT_ABI_VERSION);
    uint8_t original[4096] = {1};
    memcpy(original + 8, "MATH_TBL", 8);
    const uint8_t bank[] = {6, 0, 10, 0, 10, 0, 'C', 'a', 't', 0, 'B', 0};
    original[16] = sizeof bank;
    original[22] = 1;
    original[23] = 0x80;
    memcpy(original + 2048, bank, sizeof bank);
    const bof3text_source source = {text("memory.EMI"), {original, sizeof original}};
    bof3text_input input = {
        .sources = {&source, 1},
        .request_json = text("{\"schema\":\"bof3.text-request/v1\",\"entry\":0}")
    };
    check_memory(input);
    check_workflow(input);
    return fwrite(original, 1, sizeof original, stdout) == sizeof original ? 0 : 1;
}
