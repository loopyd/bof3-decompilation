#include "bof3audio.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LITERAL(s) { (const uint8_t *)(s), sizeof(s) - 1 }
#define REQUEST(opts) LITERAL("{\"schema\":\"bof3.audio-request/v1\",\"options\":" opts "}")

static void expect(bof3audio_result result, bof3audio_status status) {
    if (result.status != status) {
        fprintf(stderr, "expected status %u, got %u (%s)\n", status, result.status, result.message);
        exit(1);
    }
    assert(result.message[BOF3AUDIO_MESSAGE_BYTES - 1] == 0);
    assert((status != BOF3AUDIO_OK) == (result.message_size > 0));
}

static void invalid_storage(bof3audio_input input) {
    bof3audio_output output = {0};
    bof3audio_file file = {0};
    bof3audio_buffer diagnostic = {0};
    uint8_t sentinel[4] = {1, 2, 3, 4};
    _Alignas(bof3audio_output) unsigned char unaligned[sizeof(output) + 1];
    expect(bof3audio_v1_export(input, NULL, NULL), BOF3AUDIO_INVALID_INPUT);
    expect(bof3audio_v1_export(input, (void *)(unaligned + 1), NULL), BOF3AUDIO_INVALID_INPUT);
    output.capacity = 1;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    output.files = &file;
    output.capacity = SIZE_MAX;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    output.capacity = 1;
    file.name.capacity = 1;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    file.name.data = sentinel;
    file.name.capacity = SIZE_MAX;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    file.name.data = (void *)(UINTPTR_MAX - 1);
    file.name.capacity = 4;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    file.name.data = sentinel;
    file.bytes.data = sentinel + 3;
    file.bytes.capacity = 1;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    file.bytes.data = (void *)&output.count;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    file.bytes.data = (void *)input.sources.items[0].bytes.data;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    file.bytes.data = (void *)input.sources.items;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    file.bytes = (bof3audio_buffer){0};
    diagnostic.data = sentinel + 1;
    diagnostic.capacity = 1;
    expect(bof3audio_v1_export(input, &output, &diagnostic), BOF3AUDIO_INVALID_INPUT);
    expect(bof3audio_v1_export(input, &output, &file.name), BOF3AUDIO_INVALID_INPUT);
    assert(!memcmp(sentinel, "\1\2\3\4", 4));
    input.sources.items = NULL;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    input.sources.count = 0;
    input.request_json.data = NULL;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
}

static void allocate(bof3audio_buffer *buffer) {
    assert(buffer->size > 0);
    buffer->data = malloc(buffer->size);
    assert(buffer->data);
    buffer->capacity = buffer->size;
    memset(buffer->data, 0xa5, buffer->size);
}

static void unchanged(bof3audio_buffer buffer) {
    assert(buffer.size == buffer.capacity);
    for (size_t i = 0; i < buffer.size; ++i) assert(buffer.data[i] == 0xa5);
}

static void edited_exports(const bof3audio_output *exported) {
    bof3audio_source *members = calloc(exported->count + 1, sizeof(*members));
    assert(members);
    bof3audio_file *wav = NULL;
    for (size_t i = 0; i < exported->count; ++i) {
        bof3audio_file *file = &exported->files[i];
        members[i].name = (bof3audio_bytes){file->name.data, file->name.size};
        members[i].bytes = (bof3audio_bytes){file->bytes.data, file->bytes.size};
        if (file->bytes.size >= 44 && !memcmp(file->bytes.data, "RIFF", 4)) wav = file;
    }
    assert(wav && wav->bytes.size == 44 + 4032 * sizeof(int16_t));
    members[exported->count] = (bof3audio_source){LITERAL("extra"), LITERAL("unreferenced")};
    bof3audio_input input = {
        {members, exported->count + 1}, REQUEST("{\"mode\":\"audio\"}"), {0}
    };
    bof3audio_output output = {0};
    bof3audio_buffer error = {0};
    expect(bof3audio_v1_repack(input, &output, &error), BOF3AUDIO_EDIT_CONFLICT);
    assert(error.size && !output.count && !output.report_json.size);
    input.sources.count--;
    members[wav - exported->files].bytes.size -= sizeof(int16_t);
    wav->bytes.data[4] -= sizeof(int16_t);
    wav->bytes.data[40] -= sizeof(int16_t);
    expect(bof3audio_v1_repack(input, &output, &error), BOF3AUDIO_EDIT_CAPACITY);
    assert(error.size && !output.count && !output.report_json.size);
    input.request_json = (bof3audio_bytes)REQUEST("{\"mode\":\"audio\",\"padding\":\"zero\"}");
    expect(bof3audio_v1_repack(input, &output, &error), BOF3AUDIO_OK);
    assert(!error.size && output.count == 2 && output.report_json.size);
    free(members);
}

static void exact_retry(bof3audio_input input) {
    bof3audio_output output = {0};
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_OK);
    assert(output.count >= 4);
    output.files = calloc(output.count, sizeof(*output.files));
    assert(output.files);
    output.capacity = output.count - 1;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INSUFFICIENT_CAPACITY);
    assert(output.count == output.capacity + 1);
    output.capacity = output.count;
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_OK);
    allocate(&output.report_json);
    for (size_t i = 0; i < output.count; ++i) {
        allocate(&output.files[i].name);
        allocate(&output.files[i].bytes);
    }
    bof3audio_file *last = &output.files[output.count - 1];
    bof3audio_buffer *short_buffers[] = {&last->name, &last->bytes, &output.report_json};
    for (size_t j = 0; j < 3; ++j) {
        short_buffers[j]->capacity--;
        output.report_json.size = 0;
        for (size_t i = 0; i < output.count; ++i) {
            output.files[i].name.size = 0;
            output.files[i].bytes.size = 0;
        }
        expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_INSUFFICIENT_CAPACITY);
        short_buffers[j]->capacity++;
        unchanged(output.report_json);
        for (size_t i = 0; i < output.count; ++i) {
            unchanged(output.files[i].name);
            unchanged(output.files[i].bytes);
        }
    }
    expect(bof3audio_v1_export(input, &output, NULL), BOF3AUDIO_OK);
    assert(output.files[0].name.size == strlen("audio.xml"));
    assert(!memcmp(output.files[0].name.data, "audio.xml", strlen("audio.xml")));
    assert(output.report_json.data[0] == '{');
    edited_exports(&output);
    for (size_t i = 0; i < output.count; ++i) {
        free(output.files[i].name.data);
        free(output.files[i].bytes.data);
    }
    free(output.files);
    free(output.report_json.data);
}

static void diagnostics(bof3audio_input input) {
    bof3audio_output output = {0};
    bof3audio_buffer error = {0};
    input.request_json = (bof3audio_bytes)REQUEST("{\"asset\":{\"mode\":\"audio\",\"id\":\"missing\"}}");
    expect(bof3audio_v1_select(input, &output, &error), BOF3AUDIO_MISSING_SOURCE);
    allocate(&error);
    error.capacity--;
    expect(bof3audio_v1_select(input, &output, &error), BOF3AUDIO_MISSING_SOURCE);
    error.capacity++;
    unchanged(error);
    expect(bof3audio_v1_select(input, &output, &error), BOF3AUDIO_MISSING_SOURCE);
    assert(error.data[0] == '{' && error.data[error.size - 1] == '}');
    input.request_json = (bof3audio_bytes)REQUEST("{\"asset\":{\"mode\":\"audio\",\"kind\":\"xa_stream\",\"id\":\"1\"}}");
    expect(bof3audio_v1_select(input, &output, &error), BOF3AUDIO_OK);
    assert(error.size == 0 && output.report_json.size > 0 && output.count == 0);
    free(error.data);
    input.request_json = (bof3audio_bytes)REQUEST("{\"unknown\":true}");
    expect(bof3audio_v1_catalog(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    input.request_json = (bof3audio_bytes)LITERAL("{\"schema\":\"other\",\"options\":{}}");
    expect(bof3audio_v1_catalog(input, &output, NULL), BOF3AUDIO_INVALID_INPUT);
    input.request_json = (bof3audio_bytes)REQUEST("{}");
    expect(bof3audio_v1_catalog(input, &output, NULL), BOF3AUDIO_OK);
    assert(output.report_json.size > 0 && output.count == 0);
}

static void bank_fixture(const char *path) {
    uint8_t emi[8192] = {2};
    memcpy(emi + 8, "MATH_TBL", 8);
    emi[16] = 0x20;
    emi[17] = 0x0c;
    emi[28] = 6;
    emi[32] = 64;
    emi[44] = 7;
    uint8_t *header = emi + 2048;
    memcpy(header, "pBAV", 4);
    header[4] = 7;
    header[0x12] = header[0x14] = header[0x16] = 1;
    header[0x18] = 127;
    header[0x19] = 64;
    header[0x20] = 1;
    header[0x21] = 127;
    header[0x24] = 64;
    uint8_t *tone = header + 0x820;
    tone[2] = 127;
    tone[3] = 64;
    tone[4] = 60;
    tone[7] = 127;
    tone[16] = 15;
    tone[18] = 0xc0;
    tone[19] = 0x1f;
    tone[22] = 1;
    header[0xa22] = 8;
    uint8_t *sample = emi + 6144;
    for (size_t i = 0; i < 4; ++i) memset(sample + i * 16 + 2, i % 2 ? 0x88 : 0x77, 14);
    sample[1] = 4;
    sample[49] = 3;
    FILE *file = fopen(path, "wbx");
    assert(file && fwrite(emi, 1, sizeof(emi), file) == sizeof(emi));
    assert(fclose(file) == 0);
}

int main(int argc, char **argv) {
    assert(argc == 2);
    bank_fixture(argv[1]);
    assert(bof3audio_v1_abi_version() == BOF3AUDIO_ABI_VERSION);
    uint8_t data[2][2336] = {{0}};
    for (uint8_t channel = 1; channel <= 2; ++channel) {
        uint8_t *sector = data[channel - 1];
        uint8_t header[] = {1, channel, 0x64, 0};
        memcpy(sector, header, 4);
        memcpy(sector + 4, header, 4);
        for (size_t group = 8; group < 2312; group += 128) {
            memset(sector + group, 12, 16);
            memset(sector + group + 16, 0x13, 112);
        }
    }
    bof3audio_source source = {LITERAL("memory.STR"), {(const uint8_t *)data, sizeof(data)}};
    bof3audio_input input = {
        {&source, 1}, REQUEST("{\"xa\":{\"kind\":\"stream\",\"id\":\"1\","
        "\"arithmetic\":\"split_floor\",\"history\":\"continuous_selected_stream\"}}"), {0}
    };
    invalid_storage(input);
    diagnostics(input);
    exact_retry(input);
    return fwrite(data, 1, sizeof(data), stdout) != sizeof(data);
}
