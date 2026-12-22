#include "bof3text.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bof3text_bytes text(const char *s)
{
    return (bof3text_bytes){(const uint8_t *)s, strlen(s)};
}

static void check(bof3text_result result)
{
    if (result.status != BOF3TEXT_OK) {
        fprintf(stderr, "export failed (%u) %s\n", (unsigned)result.status, result.message);
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s NAME REQUEST_JSON < ORIGINAL\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (bof3text_v1_abi_version() != BOF3TEXT_ABI_VERSION) return EXIT_FAILURE;

    size_t size = 0, capacity = 8192;
    uint8_t *original = malloc(capacity);
    if (!original) return EXIT_FAILURE;
    while (!feof(stdin)) {
        size += fread(original + size, 1, capacity - size, stdin);
        if (ferror(stdin)) return EXIT_FAILURE;
        if (size == capacity) {
            if (capacity > SIZE_MAX / 2) return EXIT_FAILURE;
            capacity *= 2;
            uint8_t *more = realloc(original, capacity);
            if (!more) return EXIT_FAILURE;
            original = more;
        }
    }

    const bof3text_source source = {text(argv[1]), {original, size}};
    const bof3text_input input = {.sources = {&source, 1}, .request_json = text(argv[2])};
    bof3text_buffer document = {0};
    check(bof3text_v1_export(input, &document, NULL));
    document.capacity = document.size;
    document.data = malloc(document.capacity);
    if (!document.data) return EXIT_FAILURE;
    check(bof3text_v1_export(input, &document, NULL));
    free(original);
    int ok = fwrite(document.data, 1, document.size, stdout) == document.size && !fflush(stdout);
    free(document.data);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
