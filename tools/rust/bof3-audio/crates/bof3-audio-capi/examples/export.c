#include "bof3audio.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef bof3audio_result (*operation)(bof3audio_input, bof3audio_output *, bof3audio_buffer *);

static bof3audio_bytes text(const char *value)
{
    return (bof3audio_bytes){(const uint8_t *)value, strlen(value)};
}

static void fail(const char *reason)
{
    fprintf(stderr, "%s\n", reason);
    exit(EXIT_FAILURE);
}

static bof3audio_source read_source(const char *name)
{
    FILE *file = fopen(name, "rb");
    if (!file || fseek(file, 0, SEEK_END)) fail("cannot open source");
    long size = ftell(file);
    if (size <= 0 || fseek(file, 0, SEEK_SET)) fail("invalid source size");
    uint8_t *data = malloc((size_t)size);
    if (!data || fread(data, 1, (size_t)size, file) != (size_t)size || fclose(file)) {
        fail("cannot read source");
    }
    return (bof3audio_source){text(name), {data, (size_t)size}};
}

static void allocate(bof3audio_buffer *buffer)
{
    buffer->capacity = buffer->size;
    buffer->data = malloc(buffer->capacity ? buffer->capacity : 1);
    if (!buffer->data) fail("out of memory");
}

static void save(const char *root, bof3audio_file file)
{
    size_t offset = strlen(root) + 1;
    if (file.name.size >= SIZE_MAX - offset) fail("name too long");
    char *path = malloc(offset + file.name.size + 1);
    if (!path) fail("out of memory");
    memcpy(path, root, offset - 1);
    path[offset - 1] = '/';
    memcpy(path + offset, file.name.data, file.name.size);
    path[offset + file.name.size] = '\0';
    for (char *p = path + offset; *p; ++p) {
        if (*p != '/') continue;
        *p = '\0';
        if (mkdir(path, 0777) && errno != EEXIST) fail("cannot create member directory");
        *p = '/';
    }
    FILE *out = fopen(path, "wbx");
    if (!out || fwrite(file.bytes.data, 1, file.bytes.size, out) != file.bytes.size || fclose(out)) {
        fail("cannot write member");
    }
    free(path);
}

static void check(bof3audio_result result)
{
    if (result.status != BOF3AUDIO_OK) fail(result.message);
}

int main(int argc, char **argv)
{
    if (argc < 5) fail("usage: export OPERATION REQUEST_JSON NEW_DIRECTORY SOURCE [SOURCE ...]");
    if (bof3audio_v1_abi_version() != BOF3AUDIO_ABI_VERSION) fail("incompatible audio library");
    operation run = NULL;
    if (!strcmp(argv[1], "export")) run = bof3audio_v1_export;
    if (!strcmp(argv[1], "render")) run = bof3audio_v1_render;
    if (!strcmp(argv[1], "catalog")) run = bof3audio_v1_catalog;
    if (!strcmp(argv[1], "select")) run = bof3audio_v1_select;
    if (!strcmp(argv[1], "verify")) run = bof3audio_v1_verify;
    if (!run) fail("unknown operation");
    size_t count = (size_t)(argc - 4);
    bof3audio_source *sources = calloc(count, sizeof(*sources));
    if (!sources) fail("out of memory");
    for (size_t i = 0; i < count; ++i) sources[i] = read_source(argv[4 + i]);

    bof3audio_input input = {{sources, count}, text(argv[2]), {0}};
    bof3audio_output output = {0};
    check(run(input, &output, NULL));
    if (output.count) {
        output.files = calloc(output.count, sizeof(*output.files));
        if (!output.files) fail("out of memory");
        output.capacity = output.count;
        check(run(input, &output, NULL));
        for (size_t i = 0; i < output.count; ++i) {
            allocate(&output.files[i].name);
            allocate(&output.files[i].bytes);
        }
    }
    allocate(&output.report_json);
    check(run(input, &output, NULL));
    for (size_t i = 0; i < count; ++i) free((void *)sources[i].bytes.data);
    free(sources);

    if (output.count && mkdir(argv[3], 0777)) fail("use a new output directory");
    for (size_t i = 0; i < output.count; ++i) {
        save(argv[3], output.files[i]);
        free(output.files[i].name.data);
        free(output.files[i].bytes.data);
    }
    free(output.files);
    size_t size = output.report_json.size;
    int ok = fwrite(output.report_json.data, 1, size, stdout) == size && !fflush(stdout);
    free(output.report_json.data);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
