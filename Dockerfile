# tiny build image: alpine + g++ + cmake. just enough to run tests / benches.

FROM alpine:3.14 AS build

RUN apk add --no-cache \
    build-base \
    cmake \
    git \
    linux-headers \
    bash

WORKDIR /src
COPY CMakeLists.txt /src/
COPY include/ /src/include/
COPY src/ /src/src/
COPY tests/ /src/tests/
COPY benchmarks/ /src/benchmarks/
COPY examples/ /src/examples/

RUN cmake -S . -B /build -DCMAKE_BUILD_TYPE=Release -DBTIDX_BUILD_BENCH=OFF \
    && cmake --build /build -j$(nproc) --target btidx test_btree test_bplustree test_serialization \
    && ctest --test-dir /build --output-on-failure

FROM alpine:3.14
RUN apk add --no-cache libstdc++ libgcc
COPY --from=build /build/btidx /usr/local/bin/btidx
ENTRYPOINT ["/usr/local/bin/btidx"]
