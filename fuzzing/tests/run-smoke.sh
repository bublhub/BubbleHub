#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR="${1:-${ROOT}/fuzzing/build}"
CORPUS_DIR="${ROOT}/fuzzing/corpus"

for name in fuzz_libbubble fuzz_sandbox; do
    if [[ ! -x "${BUILD_DIR}/${name}_asan" ]]; then
        echo "missing ${BUILD_DIR}/${name}_asan; run 'make -C fuzzing asan'" >&2
        exit 2
    fi
done

export ASAN_OPTIONS="${ASAN_OPTIONS:-abort_on_error=1:detect_leaks=1}"
export UBSAN_OPTIONS="${UBSAN_OPTIONS:-halt_on_error=1:print_stacktrace=1}"

TMP_DIR="$(mktemp -d)"
trap 'rm -rf "${TMP_DIR}"' EXIT

run_seed_corpus() {
    local exe="$1"
    local corpus="$2"
    for seed in "${corpus}"/*; do
        [[ -f "${seed}" ]] || continue
        "${exe}" "${seed}" >/dev/null
    done
}

run_stdin_cases() {
    local exe="$1"
    local payload
    shift
    for payload in "$@"; do
        printf '%b' "${payload}" | "${exe}" >/dev/null
    done
    head -c 4096 /dev/urandom | "${exe}" >/dev/null
}

echo "==> ASAN/UBSAN standalone harnesses"
run_seed_corpus "${BUILD_DIR}/fuzz_libbubble_asan" "${CORPUS_DIR}/libbubble"
run_seed_corpus "${BUILD_DIR}/fuzz_sandbox_asan" "${CORPUS_DIR}/sandbox"
run_stdin_cases "${BUILD_DIR}/fuzz_libbubble_asan" \
    "" \
    "not-http\r\n" \
    "CONNECT : HTTP/1.1\r\n\r\n" \
    "{\"policies\":[" \
    "{\"agent_id\":\"agt-fuzz\",\"pending\":[{\"created_at\":1e309}]}"
run_stdin_cases "${BUILD_DIR}/fuzz_sandbox_asan" \
    "" \
    "--memory" \
    "--not-an-option\n/bin/true" \
    "--\n/bin/true" \
    "--memory\n18446744073709551615G\n--\n/bin/true"

if [[ -x "${BUILD_DIR}/fuzz_libbubble" && -x "${BUILD_DIR}/fuzz_sandbox" ]]; then
    echo "==> libFuzzer smoke runs"
    cp -a "${CORPUS_DIR}/libbubble" "${TMP_DIR}/libbubble"
    cp -a "${CORPUS_DIR}/sandbox" "${TMP_DIR}/sandbox"
    "${BUILD_DIR}/fuzz_libbubble" \
        -runs=200 \
        -max_len=8192 \
        -dict="${ROOT}/fuzzing/dictionaries/libbubble.dict" \
        -artifact_prefix="${TMP_DIR}/" \
        -verbosity=0 \
        "${TMP_DIR}/libbubble" >/dev/null
    "${BUILD_DIR}/fuzz_sandbox" \
        -runs=200 \
        -max_len=8192 \
        -dict="${ROOT}/fuzzing/dictionaries/sandbox.dict" \
        -artifact_prefix="${TMP_DIR}/" \
        -verbosity=0 \
        "${TMP_DIR}/sandbox" >/dev/null
fi

echo "fuzz harness smoke tests passed"
