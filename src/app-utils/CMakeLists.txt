cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(app-utils LANGUAGES C)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# Verify the package even in a source-only import.
include("${CMAKE_CURRENT_LIST_DIR}/verify_corpus.cmake")

if(NOT TARGET types)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../lib" lib)
endif()
add_library(app-utils-ini STATIC ini.c)
target_link_libraries(app-utils-ini PUBLIC types)

if(TARGET emulator-machine)
    add_library(app-utils-snapshot STATIC snapshot.c)
    target_link_libraries(app-utils-snapshot PUBLIC emulator-machine PRIVATE storage)
endif()
