# BubbleHub fuzzing build targets.
#
# Usage:
#   make -C fuzzing libfuzzer  # clang + libFuzzer + ASAN/UBSAN
#   make -C fuzzing asan       # standalone harnesses for smoke/unit tests
#   make -C fuzzing afl        # AFL++ instrumented standalone harnesses
#   make -C fuzzing test       # build and run the local smoke suite
#   make -C fuzzing clean
#
# Override SANITIZERS=address,undefined or CC=/path/to/clang as needed.

ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))..)
FUZZING_DIR := $(ROOT)/fuzzing
BUILD_DIR ?= $(FUZZING_DIR)/build
INCLUDE_DIR := $(ROOT)/libbubble/include

ifeq ($(origin CC),default)
CC := clang
endif
AFL_CC ?= afl-clang-fast
SANITIZERS ?= address,undefined
COMMON_FLAGS ?= -g -O1 -fno-omit-frame-pointer -Wall -Wextra -I$(INCLUDE_DIR)
LIBFUZZER_FLAGS ?= -fsanitize=fuzzer,$(SANITIZERS)

HARNESSES := fuzz_libbubble fuzz_sandbox
LIBFUZZER_BINS := $(addprefix $(BUILD_DIR)/,$(HARNESSES))
ASAN_BINS := $(addprefix $(BUILD_DIR)/,$(addsuffix _asan,$(HARNESSES)))
AFL_BINS := $(addprefix $(BUILD_DIR)/,$(addsuffix _afl,$(HARNESSES)))

COMMON_SOURCES := $(FUZZING_DIR)/fuzz_driver.c
LIBBUBBLE_SOURCES := $(FUZZING_DIR)/fuzz_libbubble.c \
	$(ROOT)/libbubble/access_policy.c \
	$(ROOT)/libbubble/http_proxy.c
SANDBOX_SOURCES := $(FUZZING_DIR)/fuzz_sandbox.c \
	$(ROOT)/libbubble/sandbox_args.c \
	$(ROOT)/libbubble/overfs.c

.PHONY: all libfuzzer asan afl test clean

all: libfuzzer

libfuzzer: $(LIBFUZZER_BINS)

asan: $(ASAN_BINS)

afl: $(AFL_BINS)

test: asan libfuzzer
	bash $(FUZZING_DIR)/tests/run-smoke.sh "$(BUILD_DIR)"

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/fuzz_libbubble: $(LIBBUBBLE_SOURCES) $(INCLUDE_DIR)/bubblehub/access_policy.h $(INCLUDE_DIR)/bubblehub/http_proxy.h | $(BUILD_DIR)
	$(CC) $(COMMON_FLAGS) $(LIBFUZZER_FLAGS) $< -o $@

$(BUILD_DIR)/fuzz_sandbox: $(SANDBOX_SOURCES) $(INCLUDE_DIR)/bubblehub/sandbox.h $(INCLUDE_DIR)/bubblehub/overfs.h | $(BUILD_DIR)
	$(CC) $(COMMON_FLAGS) $(LIBFUZZER_FLAGS) $< -o $@

$(BUILD_DIR)/fuzz_libbubble_asan: $(LIBBUBBLE_SOURCES) $(COMMON_SOURCES) | $(BUILD_DIR)
	$(CC) $(COMMON_FLAGS) -fsanitize=$(SANITIZERS) $(FUZZING_DIR)/fuzz_libbubble.c $(COMMON_SOURCES) -o $@

$(BUILD_DIR)/fuzz_sandbox_asan: $(SANDBOX_SOURCES) $(COMMON_SOURCES) | $(BUILD_DIR)
	$(CC) $(COMMON_FLAGS) -fsanitize=$(SANITIZERS) $(FUZZING_DIR)/fuzz_sandbox.c $(COMMON_SOURCES) -o $@

$(BUILD_DIR)/fuzz_libbubble_afl: $(LIBBUBBLE_SOURCES) $(COMMON_SOURCES) | $(BUILD_DIR)
	$(AFL_CC) $(COMMON_FLAGS) -fsanitize=$(SANITIZERS) $(FUZZING_DIR)/fuzz_libbubble.c $(COMMON_SOURCES) -o $@

$(BUILD_DIR)/fuzz_sandbox_afl: $(SANDBOX_SOURCES) $(COMMON_SOURCES) | $(BUILD_DIR)
	$(AFL_CC) $(COMMON_FLAGS) -fsanitize=$(SANITIZERS) $(FUZZING_DIR)/fuzz_sandbox.c $(COMMON_SOURCES) -o $@

clean:
	rm -rf $(BUILD_DIR)
