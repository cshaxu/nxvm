cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-x86-debug LANGUAGES C)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
option(X86_DEBUG_BUILD_PRODUCT "Build the debugger command processor" ON)
if(X86_DEBUG_BUILD_PRODUCT AND NOT TARGET lib-types)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../lib" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()

add_library(x86-debug-xasm32 STATIC xasm32/xasm32.c xasm32/aasm32.c xasm32/dasm32.c)
target_include_directories(x86-debug-xasm32 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
# The standalone assembler needs only the portable Lib Types headers.
if(TARGET lib-types)
    target_link_libraries(x86-debug-xasm32 PUBLIC lib-types)
endif()

if(NOT X86_DEBUG_BUILD_PRODUCT)
    return()
endif()
if(NOT TARGET emulator-machine)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../emulator" "${CMAKE_CURRENT_BINARY_DIR}/emulator")
endif()
add_library(x86-debug-product-linear STATIC product/linear.c)
target_include_directories(x86-debug-product-linear PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(x86-debug-product-linear PUBLIC lib-types)
add_library(x86-debug-product STATIC product/command.c)
target_include_directories(x86-debug-product PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(x86-debug-product PUBLIC emulator-machine x86-debug-xasm32 lib-storage)

add_custom_target(x86-debug-verify
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)
