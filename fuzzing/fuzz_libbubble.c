/*
 * libFuzzer/AFL++ harness for the libbubble parsing surfaces.
 *
 * The harness intentionally includes the parser translation units so it can
 * exercise both public entry points and the private JSON/HTTP helpers without
 * opening sockets, spawning processes, or touching persistent state.
 */
#define _GNU_SOURCE

#include "bubblehub/access_policy.h"
#include "bubblehub/http_proxy.h"
#include "bubblehub/log.h"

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

#include "../libbubble/access_policy.c"
#include "../libbubble/http_proxy.c"

static void fuzz_http_request(const uint8_t *data, size_t size) {
    bubblehub_http_proxy_request parsed;
    memset(&parsed, 0, sizeof(parsed));
    bubblehub_http_proxy_parse_request((const char *)data, size, &parsed);

    bubblehub_access_request request;
    policy_request_from_http(&parsed, &request);
}

static void fuzz_manifest_json(const uint8_t *data, size_t size) {
    char *json = malloc(size + 1);
    if (json == NULL) {
        return;
    }
    memcpy(json, data, size);
    json[size] = '\0';

    bubblehub_access_manifest manifest;
    manifest_init(&manifest, "agt-fuzz");
    char agent_id[BUBBLEHUB_ACCESS_AGENT_ID_SIZE];
    if (json_get_string(json, "agent_id", agent_id, sizeof(agent_id))) {
        copy_field(manifest.agent_id, sizeof(manifest.agent_id), agent_id);
    }
    parse_policies(json, &manifest);
    parse_pending(json, &manifest);

    char *serialized = manifest_to_json(&manifest);
    if (serialized != NULL) {
        bubblehub_access_manifest reparsed;
        manifest_init(&reparsed, "agt-fuzz");
        parse_policies(serialized, &reparsed);
        parse_pending(serialized, &reparsed);
        free(serialized);
    }
    free(json);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (data == NULL || size == 0) {
        return 0;
    }
    if (data[0] == '{') {
        fuzz_manifest_json(data, size);
    } else {
        fuzz_http_request(data, size);
    }
    return 0;
}
