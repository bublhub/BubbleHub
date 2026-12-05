#include "bubblehub/sandbox.h"

#include "test_common.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int test_defaults(void) {
    bubblehub_sandbox_config cfg;
    memset(&cfg, 0xff, sizeof(cfg));
    bubblehub_sandbox_config_init(&cfg);
    TEST_CHECK(cfg.binary == NULL);
    TEST_CHECK(cfg.argv == NULL);
    TEST_CHECK(cfg.workdir != NULL);
    TEST_CHECK_STR(cfg.workdir, ".");
    TEST_CHECK_EQ(cfg.memory_max, 2ULL * 1024ULL * 1024ULL * 1024ULL);
    TEST_CHECK_EQ(cfg.cpu_percent, 0U);
    TEST_CHECK_EQ(cfg.access_broker_fd, -1);
    TEST_CHECK_EQ(cfg.sandbox_http_proxy_port, 0U);
    bubblehub_sandbox_config_init(NULL);
    return 0;
}

static int test_parse_all_options(void) {
    char *argv[] = {
        "bubblehub-sandbox",
        "--memory",
        "512M",
        "--cpu",
        "25",
        "--niceness",
        "7",
        "--workdir",
        "/workspace",
        "--root-dir",
        "/root",
        "--rootfs-dir",
        "/rootfs",
        "--overlay-upper-dir",
        "/upper",
        "--overlay-work-dir",
        "/work",
        "--agent-id",
        "agt-fuzz",
        "--isolate-network",
        "--inference-host",
        "127.0.0.1",
        "--inference-port",
        "18000",
        "--sandbox-inference-port",
        "18001",
        "--sandbox-http-proxy-port",
        "18080",
        "--access-broker-fd",
        "9",
        "--log-level",
        "debug",
        "--",
        "/bin/true",
        "arg",
        NULL,
    };
    int argc = (int)(sizeof(argv) / sizeof(argv[0])) - 1;
    bubblehub_sandbox_config cfg;
    TEST_CHECK_EQ(bubblehub_sandbox_parse_args(argc, argv, &cfg), 0);
    TEST_CHECK_EQ(cfg.memory_max, 512ULL * 1024ULL * 1024ULL);
    TEST_CHECK_EQ(cfg.cpu_percent, 25U);
    TEST_CHECK_EQ(cfg.resource_niceness, 7);
    TEST_CHECK_STR(cfg.workdir, "/workspace");
    TEST_CHECK_STR(cfg.root_dir, "/root");
    TEST_CHECK_STR(cfg.rootfs_dir, "/rootfs");
    TEST_CHECK_STR(cfg.overlay_upper_dir, "/upper");
    TEST_CHECK_STR(cfg.overlay_work_dir, "/work");
    TEST_CHECK_STR(cfg.agent_id, "agt-fuzz");
    TEST_CHECK_EQ(cfg.isolate_network, 1);
    TEST_CHECK_STR(cfg.inference_host, "127.0.0.1");
    TEST_CHECK_EQ(cfg.inference_port, 18000U);
    TEST_CHECK_EQ(cfg.sandbox_inference_port, 18001U);
    TEST_CHECK_EQ(cfg.sandbox_http_proxy_port, 18080U);
    TEST_CHECK_EQ(cfg.access_broker_fd, 9);
    TEST_CHECK_STR(cfg.binary, "/bin/true");
    TEST_CHECK(cfg.argv == &argv[33]);
    TEST_CHECK_STR(cfg.argv[0], "/bin/true");
    TEST_CHECK_STR(cfg.argv[1], "arg");
    return 0;
}

static int test_separator_is_required_before_command(void) {
    char *argv[] = {"bubblehub-sandbox", "/bin/sh", "-c", "true", NULL};
    bubblehub_sandbox_config cfg;
    TEST_CHECK(bubblehub_sandbox_parse_args(5, argv, &cfg) != 0);
    return 0;
}

static int test_no_http_proxy_sentinel(void) {
    char *argv[] = {"bubblehub-sandbox", "--no-http-proxy", "--", "/bin/true", NULL};
    bubblehub_sandbox_config cfg;
    TEST_CHECK_EQ(bubblehub_sandbox_parse_args(5, argv, &cfg), 0);
    TEST_CHECK_EQ(cfg.sandbox_http_proxy_port, UINT32_MAX);
    return 0;
}

static int test_parse_failures(void) {
    bubblehub_sandbox_config cfg;

    char *missing_command[] = {"bubblehub-sandbox", "--memory", "1G", NULL};
    TEST_CHECK(bubblehub_sandbox_parse_args(3, missing_command, &cfg) != 0);

    char *missing_after_separator[] = {"bubblehub-sandbox", "--", NULL};
    TEST_CHECK(bubblehub_sandbox_parse_args(2, missing_after_separator, &cfg) != 0);

    char *unknown[] = {"bubblehub-sandbox", "--not-an-option", "/bin/true", NULL};
    TEST_CHECK(bubblehub_sandbox_parse_args(3, unknown, &cfg) != 0);

    char *missing_value[] = {"bubblehub-sandbox", "--memory", NULL};
    TEST_CHECK(bubblehub_sandbox_parse_args(2, missing_value, &cfg) != 0);

    char *null_arg[] = {"bubblehub-sandbox", NULL, "/bin/true", NULL};
    TEST_CHECK(bubblehub_sandbox_parse_args(3, null_arg, &cfg) != 0);

    char *command[] = {"bubblehub-sandbox", "/bin/true", NULL};
    TEST_CHECK(bubblehub_sandbox_parse_args(-1, command, &cfg) != 0);
    TEST_CHECK(bubblehub_sandbox_parse_args(2, NULL, &cfg) != 0);
    TEST_CHECK(bubblehub_sandbox_parse_args(2, command, NULL) != 0);
    return 0;
}

int main(void) {
    int rc = 0;
    rc |= test_defaults();
    rc |= test_parse_all_options();
    rc |= test_separator_is_required_before_command();
    rc |= test_no_http_proxy_sentinel();
    rc |= test_parse_failures();
    return rc;
}
