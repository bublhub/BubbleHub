# BubbleHub fuzzing

This directory contains the libFuzzer/AFL++ harnesses, seed corpora, build
modes, and OSS-Fuzz project files for `libbubble`.

## Harnesses

| Harness | Target |
| --- | --- |
| `fuzz_libbubble` | HTTP proxy request parsing and access-policy manifest JSON parsing, including the private helpers used by the proxy and policy engine. |
| `fuzz_sandbox` | `bubblehub-sandbox` command-line/config parsing plus the mount-path helpers used to build sandbox targets. |

Both harnesses expose `LLVMFuzzerTestOneInput`, so they work with libFuzzer,
AFL++'s libFuzzer-compatible driver, and the standalone smoke driver in
`fuzz_driver.c`.

## Requirements

- `clang` with libFuzzer support (for `make libfuzzer`)
- `make`
- Optional: `afl-clang-fast` from AFL++ (for `make afl`)

## Build modes

```bash
# libFuzzer + ASAN + UBSAN
make -C fuzzing libfuzzer

# Standalone ASAN/UBSAN binaries for smoke tests and reproducers
make -C fuzzing asan

# AFL++ instrumented binaries
make -C fuzzing afl

# Build both ASAN and libFuzzer binaries, then run the smoke suite
make -C fuzzing test

make -C fuzzing clean
```

Artifacts are written to `fuzzing/build/`. Override `SANITIZERS`,
`BUILD_DIR`, `CC`, or `AFL_CC` as needed:

```bash
make -C fuzzing asan SANITIZERS=address
make -C fuzzing afl AFL_CC=/path/to/afl-clang-fast
```

## Running the fuzzers

libFuzzer:

```bash
./fuzzing/build/fuzz_libbubble \
  -dict=fuzzing/dictionaries/libbubble.dict \
  fuzzing/corpus/libbubble

./fuzzing/build/fuzz_sandbox \
  -dict=fuzzing/dictionaries/sandbox.dict \
  fuzzing/corpus/sandbox
```

AFL++:

```bash
./fuzzing/build/fuzz_libbubble_afl fuzzing/corpus/libbubble/http_origin_get
# or use the seed corpus directory:
afl-fuzz -i fuzzing/corpus/libbubble -o /tmp/afl-libbubble -- \
  ./fuzzing/build/fuzz_libbubble_afl @@

afl-fuzz -i fuzzing/corpus/sandbox -o /tmp/afl-sandbox -- \
  ./fuzzing/build/fuzz_sandbox_afl @@
```

When fuzzing an ASAN build with AFL++, set:

```bash
AFL_USE_ASAN=1 afl-fuzz -i fuzzing/corpus/libbubble -o /tmp/afl-libbubble -- \
  ./fuzzing/build/fuzz_libbubble_afl @@
```

Reproduce a single input with the standalone ASAN build:

```bash
./fuzzing/build/fuzz_libbubble_asan /path/to/crash
./fuzzing/build/fuzz_sandbox_asan /path/to/crash
```

## Input formats

`fuzz_libbubble` treats inputs beginning with `{` as access-policy manifest
JSON; everything else is parsed as a raw HTTP proxy request. This mirrors the
two highest-risk parser surfaces in `libbubble`.

`fuzz_sandbox` splits input into command-line arguments on newline boundaries.
This keeps seed files readable while still allowing empty arguments and values
that contain spaces.

## Smoke tests and CI

`fuzzing/tests/run-smoke.sh` runs every seed corpus entry, malformed inputs, and
random data through the ASAN/UBSAN standalone harnesses. It also performs short
libFuzzer runs when those binaries are present. CI runs `make -C fuzzing test`
as the `fuzz-smoke` job.

## OSS-Fuzz onboarding

The files in `fuzzing/oss-fuzz/` are ready to copy into the
[OSS-Fuzz](https://github.com/google/oss-fuzz) repository:

```text
projects/bubblehub/Dockerfile
projects/bubblehub/build.sh
projects/bubblehub/project.yaml
```

Replace the contact addresses in `project.yaml` if needed, then open the
upstream OSS-Fuzz PR. The build script produces:

- `fuzz_libbubble`
- `fuzz_sandbox`
- `<harness>_seed_corpus.zip`
- `<harness>.dict`
