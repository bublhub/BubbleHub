#include "bubblehub/log.h"
#include "bubblehub/sandbox.h"

int main(int argc, char **argv) {
    bubblehub_log_init();
    bubblehub_sandbox_config cfg;
    if (bubblehub_sandbox_parse_args(argc, argv, &cfg) != 0) {
        return 2;
    }
    return bubblehub_sandbox_run(&cfg);
}
