# thin convenience wrapper around cmake.
# real build is `cmake -S . -B build && cmake --build build`.

BUILD_DIR ?= build
BUILD_TYPE ?= Debug

.PHONY: all configure build test bench clean format

all: build

configure:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

build: configure
	cmake --build $(BUILD_DIR) -j

test: build
	ctest --test-dir $(BUILD_DIR) --output-on-failure

bench: build
	$(BUILD_DIR)/benchmarks/bench_btree
	$(BUILD_DIR)/benchmarks/bench_bplustree

clean:
	rm -rf $(BUILD_DIR)

format:
	clang-format -i include/btree/*.hpp src/*.cpp tests/*.cpp benchmarks/*.cpp examples/*.cpp 2>/dev/null || true
