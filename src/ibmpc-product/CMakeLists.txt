cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-ibmpc-product LANGUAGES C)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
if(NOT TARGET lib-types)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../lib" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()
if(NOT TARGET emulator-machine)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../emulator" "${CMAKE_CURRENT_BINARY_DIR}/emulator")
endif()

add_library(ibmpc-product-hotkey STATIC hotkey.c hotkey_policy.c)
target_include_directories(ibmpc-product-hotkey PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(ibmpc-product-hotkey PUBLIC emulator-machine emulator-product-monitor kvm-base lib-types)

option(IBMPC_PRODUCT_BUILD_COMMAND "Build PC Command and its composed Entry" ON)
option(IBMPC_PRODUCT_BUILD_FLOPPY "Expose standalone Floppy without Command" OFF)
if(IBMPC_PRODUCT_BUILD_COMMAND OR IBMPC_PRODUCT_BUILD_FLOPPY)
    add_library(ibmpc-product-floppy STATIC EXCLUDE_FROM_ALL floppy.c)
    target_include_directories(ibmpc-product-floppy PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
    target_link_libraries(ibmpc-product-floppy PUBLIC emulator-machine PRIVATE lib-storage lib-base lib-types)
endif()
if(NOT IBMPC_PRODUCT_BUILD_COMMAND)
    return()
endif()

if(NOT TARGET x86-debug-product)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../x86-debug" "${CMAKE_CURRENT_BINARY_DIR}/x86-debug")
endif()
add_library(ibmpc-product-command STATIC command.c)
target_include_directories(ibmpc-product-command PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(ibmpc-product-command PUBLIC emulator-product-monitor x86-debug-product lib-types)
add_library(ibmpc-product-entry STATIC entry.c)
target_include_directories(ibmpc-product-entry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(ibmpc-product-entry PUBLIC emulator-product lib-types
    ibmpc-product-command ibmpc-product-hotkey)
add_library(ibmpc-product INTERFACE)
target_link_libraries(ibmpc-product INTERFACE ibmpc-product-entry)

add_custom_target(ibmpc-product-verify
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)
