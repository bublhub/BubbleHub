FROM gcr.io/oss-fuzz-base/base-builder

RUN git clone --depth 1 https://github.com/bublhub/BubbleHub.git "${SRC}/bubblehub"
WORKDIR "${SRC}/bubblehub"
COPY build.sh "${SRC}/"
