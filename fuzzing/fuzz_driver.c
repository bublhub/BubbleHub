/*
 * Standalone/AFL++ driver for harnesses that expose LLVMFuzzerTestOneInput.
 *
 * - libFuzzer supplies its own main, so this file is only used for the ASAN and
 *   AFL++ build modes.
 * - With AFL++ instrumentation it uses persistent mode and a shared testcase
 *   buffer for throughput.
 * - The plain ASAN build reads one file argument, or stdin, and runs once.
 */
#define _GNU_SOURCE

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

#ifdef __AFL_HAVE_MANUAL_CONTROL
__AFL_FUZZ_INIT();
#endif

static uint8_t *read_stream(FILE *stream, size_t *size_out) {
    size_t cap = 64 * 1024;
    size_t len = 0;
    uint8_t *buffer = malloc(cap);
    if (buffer == NULL) {
        return NULL;
    }
    for (;;) {
        if (len == cap) {
            size_t next_cap = cap * 2;
            if (next_cap < cap) {
                free(buffer);
                return NULL;
            }
            uint8_t *next = realloc(buffer, next_cap);
            if (next == NULL) {
                free(buffer);
                return NULL;
            }
            buffer = next;
            cap = next_cap;
        }
        size_t read_count = fread(buffer + len, 1, cap - len, stream);
        len += read_count;
        if (read_count == 0) {
            break;
        }
    }
    *size_out = len;
    return buffer;
}

int main(int argc, char **argv) {
#ifdef __AFL_HAVE_MANUAL_CONTROL
    __AFL_INIT();
    uint8_t *buffer = __AFL_FUZZ_TESTCASE_BUF;
    while (__AFL_LOOP(10000)) {
        size_t len = (size_t)__AFL_FUZZ_TESTCASE_LEN;
        LLVMFuzzerTestOneInput(buffer, len);
    }
    return 0;
#else
    FILE *stream = stdin;
    if (argc > 2) {
        fprintf(stderr, "usage: %s [input-file]\n", argv[0]);
        return 2;
    }
    if (argc == 2) {
        stream = fopen(argv[1], "rb");
        if (stream == NULL) {
            perror("fopen");
            return 2;
        }
    }
    size_t size = 0;
    uint8_t *buffer = read_stream(stream, &size);
    if (argc == 2) {
        fclose(stream);
    }
    if (buffer == NULL) {
        return 2;
    }
    LLVMFuzzerTestOneInput(buffer, size);
    free(buffer);
    return 0;
#endif
}
