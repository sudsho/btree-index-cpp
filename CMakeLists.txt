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

# nothing else wired up yet
