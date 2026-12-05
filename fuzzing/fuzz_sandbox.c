/*
 * libFuzzer/AFL++ harness for bubblehub-sandbox command-line parsing and the
 * path handling used to build sandbox mount targets.
 *
 * Input is split into command-line arguments on newline boundaries. This keeps
 * the corpus readable while allowing empty and whitespace-containing arguments.
 */
#define _GNU_SOURCE

#include "bubblehub/log.h"
#include "bubblehub/overfs.h"
#include "bubblehub/sandbox.h"

#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void bubblehub_log_init(void) {}
void bubblehub_log_set_level(const char *level) {
    (void)level;
}
void bubblehub_log_set_file(const char *path) {
    (void)path;
}
void bubblehub_log_write(int level, const char *file, int line, const char *text, const char *fmt, ...) {
    (void)level;
    (void)file;
    (void)line;
    (void)text;
    (void)fmt;
}

#include "../libbubble/overfs.c"
#include "../libbubble/sandbox_args.c"

#define FUZZ_MAX_ARGS 64

static size_t build_argv(const uint8_t *data, size_t size, char *buffer, char **argv, size_t max_args) {
    size_t argc = 0;
    argv[argc++] = "bubblehub-sandbox";
    memcpy(buffer, data, size);
    buffer[size] = '\0';

    char *start = buffer;
    for (size_t i = 0; i < size && argc < max_args; i++) {
        if (buffer[i] != '\n' && buffer[i] != '\0') {
            continue;
        }
        if (i > 0 && buffer[i - 1] == '\r') {
            buffer[i - 1] = '\0';
        }
        buffer[i] = '\0';
        argv[argc++] = start;
        start = &buffer[i + 1];
    }
    if (start < buffer + size && argc < max_args) {
        argv[argc++] = start;
    }
    argv[argc] = NULL;
    return argc;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    char *buffer = malloc(size + 1);
    if (buffer == NULL) {
        return 0;
    }
    char *argv[FUZZ_MAX_ARGS + 1];
    size_t argc = build_argv(data, size, buffer, argv, FUZZ_MAX_ARGS);

    bubblehub_sandbox_config cfg;
    if (bubblehub_sandbox_parse_args((int)argc, argv, &cfg) == 0) {
        char path[PATH_MAX];
        const char *root_dir = cfg.root_dir != NULL ? cfg.root_dir : "";
        const char *workdir = cfg.workdir != NULL ? cfg.workdir : "";
        bubblehub_overfs_join_mount_path(root_dir, "/workspace", path, sizeof(path));
        bubblehub_overfs_join_mount_path(workdir, "/tmp", path, sizeof(path));
        (void)bubblehub_overfs_rootfs_enabled(&cfg);
    }

    free(buffer);
    return 0;
}
