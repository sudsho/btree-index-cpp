cmake_minimum_required(VERSION 3.14)
project(btree_index_cpp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# asan/ubsan in Debug for the Linux/macOS toolchains.
# (clang-cl has its own story; skip for now.)
option(BTIDX_SANITIZERS "build with asan+ubsan in Debug" ON)
if(BTIDX_SANITIZERS AND CMAKE_BUILD_TYPE STREQUAL "Debug"
   AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# header-only-ish core
add_library(btree_core INTERFACE)
target_include_directories(btree_core INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# compiled-side wrappers (template instantiations + PageStore)
add_library(btree_impl STATIC src/btree.cpp src/bplustree.cpp src/serialization.cpp)
target_link_libraries(btree_impl PUBLIC btree_core)

# CLI
add_executable(btidx src/main.cpp)
target_link_libraries(btidx PRIVATE btree_impl)

option(BTIDX_BUILD_TESTS "build gtest tests" ON)

if(BTIDX_BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG release-1.11.0
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(test_btree tests/test_btree.cpp)
    target_link_libraries(test_btree PRIVATE btree_impl gtest_main)
    add_test(NAME test_btree COMMAND test_btree)

    add_executable(test_bplustree tests/test_bplustree.cpp)
    target_link_libraries(test_bplustree PRIVATE btree_impl gtest_main)
    add_test(NAME test_bplustree COMMAND test_bplustree)

    add_executable(test_serialization tests/test_serialization.cpp)
    target_link_libraries(test_serialization PRIVATE btree_impl gtest_main)
    add_test(NAME test_serialization COMMAND test_serialization)
endif()

option(BTIDX_BUILD_BENCH "build google-benchmark microbenchmarks" ON)

if(BTIDX_BUILD_BENCH)
    include(FetchContent)
    FetchContent_Declare(
        benchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG v1.6.0
    )
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(benchmark)

    add_executable(bench_btree benchmarks/bench_btree.cpp)
    target_link_libraries(bench_btree PRIVATE btree_impl benchmark::benchmark)

    add_executable(bench_bplustree benchmarks/bench_bplustree.cpp)
    target_link_libraries(bench_bplustree PRIVATE btree_impl benchmark::benchmark)
endif()

# examples
add_executable(ex_btree_basic examples/ex_btree_basic.cpp)
target_link_libraries(ex_btree_basic PRIVATE btree_impl)

add_executable(ex_bplus_range examples/ex_bplus_range.cpp)
target_link_libraries(ex_bplus_range PRIVATE btree_impl)
