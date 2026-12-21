#include "bof3textures.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(BOF3TEXTURES_ABI_VERSION == 1, "ABI version");
_Static_assert(sizeof(bof3textures_status) == 4, "32-bit status");

static const char sprite_request[] =
    "{\"target\":\"SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007\","
    "\"image\":\"png\",\"context\":{\"root\":0,\"image\":0,\"palette\":0}}";
static const char party_request[] =
    "{\"target\":\"SLUS_004.22:BIN/PLCHAR/PL034.EMI#entry-003\","
    "\"image\":\"png\",\"context\":{\"root\":1,\"image\":16,\"party\":[0,1,2]}}";
static const char form_request[] =
    "{\"target\":\"SLUS_004.22:BIN/BPLCHAR/DRG06_00.EMI#entry-003\","
    "\"image\":\"png\",\"context\":{\"root\":0,\"image\":5,\"palette\":7,\"sampled\":true}}";
static const char battle_request[] =
    "{\"target\":\"SLUS_004.22:BIN/BATTLE/BATL_RET.EMI#entry-003\","
    "\"image\":\"png\",\"context\":{\"bits\":4,\"first_word\":0,"
    "\"palette_resource\":\"SLUS_004.22:BIN/BATTLE/BATL_RE2.EMI#entry-001\"}}";

static bof3textures_bytes text(const char *value)
{
    return (bof3textures_bytes){(const uint8_t *)value, strlen(value)};
}

static bof3textures_bytes view(bof3textures_buffer buffer)
{
    return (bof3textures_bytes){buffer.data, buffer.size};
}

static void expect(bof3textures_result result, bof3textures_status status)
{
    if (result.status != status) {
        fprintf(stderr, "expected status %u, received %u (%s)\n",
                (unsigned)status, (unsigned)result.status, result.message);
        abort();
    }
    assert((result.message_size == 0) == (status == BOF3TEXTURES_OK));
    assert(memchr(result.message, 0, sizeof result.message));
}

static void untouched(const uint8_t *data, size_t size)
{
    for (size_t i = 0; i < size; ++i) {
        assert(data[i] == 0xa5);
    }
}

static void malformed_buffers(void)
{
    uint8_t canary[128];
    memset(canary, 0xa5, sizeof canary);
    bof3textures_buffer left = {canary, 64, 0}, right = {canary + 64, 64, 0};
    bof3textures_sources empty = {NULL, 0};
    bof3textures_bytes request = text(sprite_request), absent = {NULL, 1};
    bof3textures_source source = {text("BIN/BPLCHAR/BPLD012.EMI"), absent};
    bof3textures_sources sources = {&source, 1};
    bof3textures_archive archives[2] = {{.bytes = left}, {.bytes = right}};
    size_t count = 0;
#define INVALID(call, reason) do { \
    bof3textures_result rejected = (call); \
    expect(rejected, BOF3TEXTURES_INVALID_INPUT); \
    assert(strstr(rejected.message, (reason))); \
    untouched(canary, sizeof canary); \
} while (0)
    INVALID(bof3textures_v1_resolve(empty, request, NULL), "null");
    INVALID(bof3textures_v1_resolve(empty, absent, &left), "null");
    INVALID(bof3textures_v1_resolve(sources, request, &left), "null");
    sources.count = SIZE_MAX;
    INVALID(bof3textures_v1_resolve(sources, request, &left), "source descriptors");
    sources = (bof3textures_sources){NULL, 1};
    bof3textures_bytes bad = text("bad");
    INVALID(bof3textures_v1_verify(bad, bad, sources, &right), "null");
    INVALID(bof3textures_v1_export(empty, request, &left, NULL), "null");
    INVALID(bof3textures_v1_export(empty, request, &left, &left), "overlap");
    expect(bof3textures_v1_export(empty, request, &left, &right), BOF3TEXTURES_MISSING_SOURCE);
    untouched(canary, sizeof canary);
    bof3textures_buffer alias = {canary + 63, 2, 0};
    INVALID(bof3textures_v1_export(empty, request, &left, &alias), "overlap");
    alias = (bof3textures_buffer){(uint8_t *)&left, sizeof left, 0};
    INVALID(bof3textures_v1_export(empty, request, &left, &alias), "overlap");
    alias = (bof3textures_buffer){NULL, 1, 0};
    INVALID(bof3textures_v1_export(empty, request, &left, &alias), "null");
    alias = (bof3textures_buffer){canary, SIZE_MAX, 0};
    INVALID(bof3textures_v1_resolve(empty, request, &alias), "overflow");
    bof3textures_bytes huge = {canary, SIZE_MAX};
    INVALID(bof3textures_v1_resolve(empty, huge, &right), "overflow");
    bof3textures_bytes wrap = {(const uint8_t *)(UINTPTR_MAX - 1), 3};
    INVALID(bof3textures_v1_resolve(empty, wrap, &right), "overflow");
    bof3textures_bytes overlapping = {canary, 1};
    INVALID(bof3textures_v1_verify(overlapping, bad, empty, &left), "overlap");
    INVALID(bof3textures_v1_conflicts(bad, overlapping, &left), "overlap");
    INVALID(bof3textures_v1_conflicts(bad, bad, &right), "companion");
    INVALID(bof3textures_v1_repack(bad, bad, archives, 2, NULL), "null");
    INVALID(bof3textures_v1_repack(bad, bad, NULL, 1, &count), "null");
    INVALID(bof3textures_v1_repack(bad, bad, archives, SIZE_MAX, &count), "archive descriptors");
    INVALID(bof3textures_v1_repack(bad, bad, archives, 2, &archives[0].bytes.size), "overlap");
    INVALID(bof3textures_v1_repack(bad, bad, archives, 2, &count), "companion");
    archives[1].bytes = left;
    INVALID(bof3textures_v1_repack(bad, bad, archives, 2, &count), "overlap");
#undef INVALID
}

static void request_limits(void)
{
    uint8_t canary[128];
    memset(canary, 0xa5, sizeof canary);
    bof3textures_buffer left = {canary, 64, 0}, right = {canary + 64, 64, 0};
    bof3textures_sources empty = {NULL, 0};
    bof3textures_bytes other = text("{\"target\":\"SLES_013.04:BIN/BPLCHAR/BPLD012.EMI#entry-007\",\"image\":\"png\"}");
    expect(bof3textures_v1_resolve(empty, other, &left), BOF3TEXTURES_UNSUPPORTED_RELEASE);
    untouched(canary, sizeof canary);
    expect(bof3textures_v1_export(empty, other, &left, &right), BOF3TEXTURES_UNSUPPORTED_RELEASE);
    untouched(canary, sizeof canary);

    uint8_t *padded = malloc(BOF3TEXTURES_MAX_REQUEST_BYTES + 1);
    assert(padded);
    memset(padded, ' ', BOF3TEXTURES_MAX_REQUEST_BYTES + 1);
    memcpy(padded, sprite_request, sizeof sprite_request - 1);
    bof3textures_bytes request = {padded, BOF3TEXTURES_MAX_REQUEST_BYTES + 1};
    expect(bof3textures_v1_resolve(empty, request, &left), BOF3TEXTURES_INVALID_INPUT);
    untouched(canary, sizeof canary);
    expect(bof3textures_v1_export(empty, request, &left, &right), BOF3TEXTURES_INVALID_INPUT);
    untouched(canary, sizeof canary);
    --request.size;
    expect(bof3textures_v1_resolve(empty, request, &left), BOF3TEXTURES_MISSING_SOURCE);
    untouched(canary, sizeof canary);
    free(padded);

    uint8_t name[BOF3TEXTURES_MAX_SOURCE_NAME_BYTES + 1];
    memset(name, 'a', sizeof name);
    bof3textures_source source = {{name, sizeof name}, {NULL, 0}};
    bof3textures_sources sources = {&source, 1};
    request = text(sprite_request);
    expect(bof3textures_v1_export(sources, request, &left, &right), BOF3TEXTURES_INVALID_INPUT);
    untouched(canary, sizeof canary);
    --source.name.size;
    expect(bof3textures_v1_resolve(sources, request, &left), BOF3TEXTURES_UNSUPPORTED_RELEASE);
    untouched(canary, sizeof canary);
}

static bof3textures_bytes load(const char *root, const char *name)
{
    char path[4096];
    if (root) {
        int len = snprintf(path, sizeof path, "%s/%s", root, name);
        assert(len > 0 && (size_t)len < sizeof path);
        name = path;
    }
    FILE *file = fopen(name, "rb");
    assert(file && !fseek(file, 0, SEEK_END));
    long size = ftell(file);
    assert(size > 0 && !fseek(file, 0, SEEK_SET));
    uint8_t *data = malloc((size_t)size);
    assert(data && fread(data, 1, (size_t)size, file) == (size_t)size);
    assert(!fclose(file));
    return (bof3textures_bytes){data, (size_t)size};
}

static void reserve(bof3textures_buffer *buffer)
{
    assert(buffer->size && buffer->size < SIZE_MAX);
    buffer->capacity = buffer->size;
    buffer->data = malloc(buffer->capacity + 1);
    assert(buffer->data);
    memset(buffer->data, 0xa5, buffer->capacity + 1);
}

static void conflict_report(const char *image_path, const char *companion_path)
{
    bof3textures_bytes image = load(NULL, image_path), companion = load(NULL, companion_path);
    size_t count = 0;
    bof3textures_result rejected = bof3textures_v1_repack(image, companion, NULL, 0, &count);
    expect(rejected, BOF3TEXTURES_EDIT_CONFLICT);
    bof3textures_buffer detail = {0};
    expect(bof3textures_v1_conflicts(image, companion, &detail), BOF3TEXTURES_OK);
    assert(detail.size == rejected.message_size);
    reserve(&detail);
    --detail.capacity;
    detail.size = 0;
    expect(bof3textures_v1_conflicts(image, companion, &detail), BOF3TEXTURES_INSUFFICIENT_CAPACITY);
    assert(detail.size == rejected.message_size);
    untouched(detail.data, detail.size + 1);
    ++detail.capacity;
    expect(bof3textures_v1_conflicts(image, companion, &detail), BOF3TEXTURES_OK);
    assert(detail.size == rejected.message_size && detail.data[detail.size] == 0xa5);
    assert(!memcmp(detail.data, rejected.message, strlen(rejected.message)));
    assert(fwrite(detail.data, 1, detail.size, stdout) == detail.size);
    free(detail.data);
    free((void *)image.data);
    free((void *)companion.data);
}

static void round_trip(const char *root, const char *const *names, size_t n, const char *json)
{
    bof3textures_source input[2], rebuilt[2];
    for (size_t i = 0; i < n; ++i) {
        input[i] = (bof3textures_source){text(names[i]), load(root, names[i])};
    }
    bof3textures_sources sources = {input, n};
    bof3textures_bytes request = text(json);
    bof3textures_buffer image = {0}, companion = {0}, report = {0};
    expect(bof3textures_v1_export(sources, request, &image, &companion), BOF3TEXTURES_OK);
    reserve(&image);
    reserve(&companion);
    bof3textures_buffer alias = {image.data + image.size - 1, 1, 0};
    expect(bof3textures_v1_export(sources, request, &image, &alias), BOF3TEXTURES_INVALID_INPUT);
    untouched(image.data, image.size + 1);
    untouched(companion.data, companion.size + 1);
    --companion.capacity;
    image.size = companion.size = 0;
    expect(bof3textures_v1_export(sources, request, &image, &companion),
           BOF3TEXTURES_INSUFFICIENT_CAPACITY);
    assert(image.size == image.capacity && companion.size == companion.capacity + 1);
    untouched(image.data, image.size + 1);
    untouched(companion.data, companion.size + 1);
    ++companion.capacity;
    expect(bof3textures_v1_export(sources, request, &image, &companion), BOF3TEXTURES_OK);
    assert(image.data[image.size] == 0xa5 && companion.data[companion.size] == 0xa5);

    size_t count = 0;
    bof3textures_archive files[2] = {0};
    bof3textures_bytes png = view(image), metadata = view(companion);
    uint8_t marker = 0xa5;
    bof3textures_buffer detail = {&marker, 1, 1};
    expect(bof3textures_v1_conflicts(png, metadata, &detail), BOF3TEXTURES_OK);
    assert(!detail.size && marker == 0xa5);
    expect(bof3textures_v1_repack(png, metadata, NULL, 0, &count), BOF3TEXTURES_OK);
    assert(count == n);
    expect(bof3textures_v1_repack(png, metadata, files, n, &count), BOF3TEXTURES_OK);
    for (size_t i = 0; i < n; ++i) {
        assert(memchr(files[i].name, 0, sizeof files[i].name));
        assert(strlen(files[i].name) > 0);
        reserve(&files[i].bytes);
        memset(files[i].name, 0xa5, sizeof files[i].name);
    }

    companion.data[0] ^= 1;
    expect(bof3textures_v1_repack(png, metadata, files, n, &count), BOF3TEXTURES_INVALID_INPUT);
    companion.data[0] ^= 1;
    for (size_t i = 0; i < n; ++i) {
        untouched(files[i].bytes.data, files[i].bytes.size + 1);
        untouched((uint8_t *)files[i].name, sizeof files[i].name);
    }
    if (n > 1) {
        uint8_t *saved = files[1].bytes.data;
        files[1].bytes.data = files[0].bytes.data;
        size_t capacity = files[1].bytes.capacity;
        files[1].bytes.capacity = 1;
        expect(bof3textures_v1_repack(png, metadata, files, n, &count), BOF3TEXTURES_INVALID_INPUT);
        files[1].bytes.data = saved;
        files[1].bytes.capacity = capacity;
        for (size_t i = 0; i < n; ++i) {
            untouched(files[i].bytes.data, files[i].bytes.size + 1);
            untouched((uint8_t *)files[i].name, sizeof files[i].name);
        }
        expect(bof3textures_v1_repack(png, metadata, files, n - 1, &count),
               BOF3TEXTURES_INSUFFICIENT_CAPACITY);
        assert(count == n);
        for (size_t i = 0; i < n; ++i) {
            untouched(files[i].bytes.data, files[i].bytes.size + 1);
            untouched((uint8_t *)files[i].name, sizeof files[i].name);
        }
    }
    --files[n - 1].bytes.capacity;
    expect(bof3textures_v1_repack(png, metadata, files, n, &count),
           BOF3TEXTURES_INSUFFICIENT_CAPACITY);
    ++files[n - 1].bytes.capacity;
    for (size_t i = 0; i < n; ++i) {
        assert(files[i].bytes.size == files[i].bytes.capacity);
        untouched(files[i].bytes.data, files[i].bytes.size + 1);
        untouched((uint8_t *)files[i].name, sizeof files[i].name);
    }
    expect(bof3textures_v1_repack(png, metadata, files, n, &count), BOF3TEXTURES_OK);
    for (size_t i = 0; i < n; ++i) {
        size_t j = 0;
        while (j < n && strcmp(names[j], files[i].name)) ++j;
        assert(j < n && files[i].bytes.size == input[j].bytes.size);
        assert(!memcmp(files[i].bytes.data, input[j].bytes.data, files[i].bytes.size));
        assert(files[i].bytes.data[files[i].bytes.size] == 0xa5);
        rebuilt[i] = (bof3textures_source){text(files[i].name), view(files[i].bytes)};
    }
    bof3textures_sources result = {rebuilt, count};
    expect(bof3textures_v1_verify(png, metadata, result, &report), BOF3TEXTURES_OK);
    reserve(&report);
    files[n - 1].bytes.data[0] ^= 1;
    expect(bof3textures_v1_verify(png, metadata, result, &report), BOF3TEXTURES_VERIFICATION_FAILED);
    untouched(report.data, report.capacity + 1);
    files[n - 1].bytes.data[0] ^= 1;
    expect(bof3textures_v1_verify(png, metadata, result, &report), BOF3TEXTURES_OK);
    assert(report.data[0] == '{' && report.data[report.size] == 0xa5);
    free(report.data);
    for (size_t i = 0; i < n; ++i) {
        free((void *)input[i].bytes.data);
        free(files[i].bytes.data);
    }
    free(companion.data);
    free(image.data);
}

int main(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[1], "--conflicts")) {
        conflict_report(argv[2], argv[3]);
        return EXIT_SUCCESS;
    }
    if (argc > 2) return EXIT_FAILURE;
    malformed_buffers();
    request_limits();
    if (argc == 2) {
        const char *sprite[] = {"BIN/BPLCHAR/BPLD012.EMI"};
        const char *battle[] = {"BIN/BATTLE/BATL_RET.EMI", "BIN/BATTLE/BATL_RE2.EMI"};
        const char *party[] = {"BIN/PLCHAR/PL034.EMI"};
        const char *form[] = {"BIN/BPLCHAR/DRG06_00.EMI"};
        round_trip(argv[1], sprite, 1, sprite_request);
        round_trip(argv[1], form, 1, form_request);
        round_trip(argv[1], party, 1, party_request);
        round_trip(argv[1], battle, 2, battle_request);
    }
    return EXIT_SUCCESS;
}
