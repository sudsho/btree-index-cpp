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
