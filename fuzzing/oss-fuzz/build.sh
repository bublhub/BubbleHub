#!/bin/bash -eu
# OSS-Fuzz build entry point. Copied into $SRC by Dockerfile.

cd "${SRC}/bubblehub"
INCLUDE_DIR="${SRC}/bubblehub/libbubble/include"

for target in fuzz_libbubble fuzz_sandbox; do
    "${CC}" ${CFLAGS} -I"${INCLUDE_DIR}" -c "${SRC}/bubblehub/fuzzing/${target}.c" -o "${WORK}/${target}.o"
    "${CXX}" ${CXXFLAGS} "${WORK}/${target}.o" ${LIB_FUZZING_ENGINE} -o "${OUT}/${target}"

    if [[ -d "${SRC}/bubblehub/fuzzing/corpus/${target#fuzz_}" ]]; then
        zip -q -j "${OUT}/${target}_seed_corpus.zip" "${SRC}/bubblehub/fuzzing/corpus/${target#fuzz_}"/*
    fi
    if [[ -f "${SRC}/bubblehub/fuzzing/dictionaries/${target#fuzz_}.dict" ]]; then
        cp "${SRC}/bubblehub/fuzzing/dictionaries/${target#fuzz_}.dict" "${OUT}/${target}.dict"
    fi
done
