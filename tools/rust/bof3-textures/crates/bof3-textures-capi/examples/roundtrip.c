#include "bof3textures.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(bof3textures_result result)
{
    if (result.status != BOF3TEXTURES_OK) {
        fprintf(stderr, "texture error %u %s\n", (unsigned)result.status, result.message);
        exit(EXIT_FAILURE);
    }
}

static bof3textures_bytes text(const char *value)
{
    return (bof3textures_bytes){(const uint8_t *)value, strlen(value)};
}

static bof3textures_bytes bytes(bof3textures_buffer buffer)
{
    return (bof3textures_bytes){buffer.data, buffer.size};
}

static void allocate(bof3textures_buffer *output)
{
    output->capacity = output->size;
    output->data = malloc(output->capacity);
    if (!output->data) {
        exit(EXIT_FAILURE);
    }
}

static bof3textures_buffer read_bytes(FILE *stream)
{
    bof3textures_buffer input = {0};
    while (!feof(stream)) {
        if (input.size == input.capacity) {
            if (input.capacity > SIZE_MAX / 2) {
                exit(EXIT_FAILURE);
            }
            input.capacity = input.capacity ? input.capacity * 2 : 8192;
            uint8_t *data = realloc(input.data, input.capacity);
            if (!data) {
                exit(EXIT_FAILURE);
            }
            input.data = data;
        }
        input.size += fread(input.data + input.size, 1, input.capacity - input.size, stream);
        if (ferror(stream)) {
            exit(EXIT_FAILURE);
        }
    }
    return input;
}

static bof3textures_buffer read_file(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    bof3textures_buffer result = read_bytes(file);
    if (fclose(file) || !result.size) {
        exit(EXIT_FAILURE);
    }
    return result;
}

int main(int argc, char **argv)
{
    if (argc != 4 && argc != 6) {
        fprintf(stderr, "usage: %s NAME REQUEST_JSON target|image|companion|archive|report [IMAGE COMPANION] < SOURCE\n", argv[0]);
        return EXIT_FAILURE;
    }
    bof3textures_buffer input = read_bytes(stdin);
    bof3textures_source source = {text(argv[1]), bytes(input)};
    bof3textures_sources sources = {&source, 1};
    bof3textures_bytes request = text(argv[2]);
    bof3textures_buffer target = {0}, image = {0}, companion = {0}, report = {0};

    check(bof3textures_v1_resolve(sources, request, &target));
    allocate(&target);
    check(bof3textures_v1_resolve(sources, request, &target));
    check(bof3textures_v1_export(sources, request, &image, &companion));
    allocate(&image);
    allocate(&companion);
    check(bof3textures_v1_export(sources, request, &image, &companion));
    if (argc == 6) {
        bof3textures_buffer imported = read_file(argv[5]);
        if (imported.size != companion.size || memcmp(imported.data, companion.data, imported.size)) {
            fprintf(stderr, "companion differs from the requested export\n");
            return EXIT_FAILURE;
        }
        free(image.data);
        free(companion.data);
        image = read_file(argv[4]);
        companion = imported;
    }

    size_t count = 0;
    bof3textures_result invalid = bof3textures_v1_repack(bytes(image), text("bad"), NULL, 0, &count);
    if (invalid.status != BOF3TEXTURES_INVALID_INPUT || !invalid.message_size) {
        return EXIT_FAILURE;
    }
    bof3textures_result query = bof3textures_v1_repack(bytes(image), bytes(companion), NULL, 0, &count);
    if (query.status == BOF3TEXTURES_EDIT_CONFLICT) {
        bof3textures_buffer detail = {0};
        check(bof3textures_v1_conflicts(bytes(image), bytes(companion), &detail));
        allocate(&detail);
        check(bof3textures_v1_conflicts(bytes(image), bytes(companion), &detail));
        fwrite(detail.data, 1, detail.size, stderr);
        fputc('\n', stderr);
        free(detail.data);
        free(companion.data);
        free(image.data);
        free(target.data);
        free(input.data);
        return EXIT_FAILURE;
    }
    check(query);
    if (count != 1) {
        return EXIT_FAILURE;
    }
    bof3textures_archive archive = {0};
    check(bof3textures_v1_repack(bytes(image), bytes(companion), &archive, 1, &count));
    allocate(&archive.bytes);
    check(bof3textures_v1_repack(bytes(image), bytes(companion), &archive, 1, &count));
    if (strcmp(archive.name, argv[1]) || archive.bytes.size != input.size ||
        (argc == 4 && memcmp(archive.bytes.data, input.data, input.size))) {
        return EXIT_FAILURE;
    }

    bof3textures_source rebuilt = {text(archive.name), bytes(archive.bytes)};
    bof3textures_sources results = {&rebuilt, 1};
    check(bof3textures_v1_verify(bytes(image), bytes(companion), results, &report));
    allocate(&report);
    check(bof3textures_v1_verify(bytes(image), bytes(companion), results, &report));

    const bof3textures_buffer *output = NULL;
    if (!strcmp(argv[3], "target")) output = &target;
    if (!strcmp(argv[3], "image")) output = &image;
    if (!strcmp(argv[3], "companion")) output = &companion;
    if (!strcmp(argv[3], "archive")) output = &archive.bytes;
    if (!strcmp(argv[3], "report")) output = &report;
    int ok = output && fwrite(output->data, 1, output->size, stdout) == output->size && !fflush(stdout);

    free(report.data);
    free(archive.bytes.data);
    free(companion.data);
    free(image.data);
    free(target.data);
    free(input.data);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
