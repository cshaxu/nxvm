cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-lib LANGUAGES C)
    enable_testing()
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
get_filename_component(LIB_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/lib" ABSOLUTE)
if(NOT TARGET lib-types)
    add_subdirectory("${LIB_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()

get_directory_property(types_groups_linux DIRECTORY "${LIB_ROOT}" DEFINITION types_groups_linux)

# Tests consume only shared sources; no importing product resources or targets.
set(SHARED_LIB_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/support/register.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../src/lib/name_policy.cmake")
if(NOT DEFINED LIB_CHECK_OPTIONS)
    lib_test_policies("${lib_test_layers}")
endif()

add_test(NAME lib.test-boundaries COMMAND "${CMAKE_COMMAND}" ${LIB_CHECK_OPTIONS}
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DTEST_LAYER=lib"
    "-DTEST_SOURCE_ROOT=${LIB_ROOT}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/support/verify_test_boundaries.cmake")

lib_test_register(lib console/lib_console lib-console)
lib_test_register(lib types/types_contract lib-types)
if(UNIX)
    target_link_libraries(lib-test-types-types-contract PRIVATE m)
endif()
lib_test_register(lib base/clock lib-base-core)
lib_test_register(lib base/sha256 lib-base-core)
lib_test_register(lib base/process_directory lib-base)
lib_test_register(lib base/base_text lib-base-core)
lib_test_register(lib base/keyboard_decode lib-base-core)
lib_test_register(lib base/sync lib-base-core)
lib_test_register(lib ini/ini lib-ini)
lib_test_register(lib storage/storage_file lib-storage)
lib_test_register(lib storage/storage_medium lib-storage)
lib_test_register(lib storage/storage_position lib-storage)
lib_test_register(lib storage/storage_read lib-storage)
lib_test_register(lib storage/storage_utf8 lib-storage)
if(WIN32)
    set(fixture_lib-test-storage-storage-utf8 storage/win32/utf8.c)
else()
    set(fixture_lib-test-storage-storage-utf8 storage/linux/utf8.c)
endif()
target_sources(lib-test-storage-storage-utf8 PRIVATE ${fixture_lib-test-storage-storage-utf8})
lib_test_register(lib storage/storage_failure_output lib-storage)
if(NOT WIN32)
    lib_test_register(lib audio/pcm/stream lib-types lib-base-core)
endif()
lib_test_register(lib audio/midi/midi_output lib-audio-midi)
lib_test_register(lib audio/midi/linux/output lib-audio-midi)
lib_test_register(lib console-broker/broker_failure_output lib-console-broker)
lib_test_register(lib console/linux/console lib-types)
lib_test_register(lib window/linux/component lib-types)
lib_test_register(lib base/linux/sync lib-base-core)
lib_test_register(lib base/linux/process_directory lib-base-core)
lib_test_register(lib storage/linux/file lib-storage)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    lib_test_register(lib storage/linux/file_lock lib-storage)
endif()
lib_test_register(lib base/linux/keyboard_decode lib-base-core)
lib_test_register(lib base/linux/clock_failure lib-base-core)
lib_test_register(lib audio/pcm/linux/stream lib-audio-pcm)

if(WIN32)
    lib_test_register(lib storage/win32/file lib-storage)
    lib_test_register(lib audio/pcm/win32/stream lib-types lib-base-core)
    lib_test_register(lib audio/midi/win32/output lib-audio-midi)
    lib_test_register(lib console/lib_console_event_gate lib-console)
    lib_test_register(lib console-broker/console_broker lib-console)
    lib_test_register(lib base/win32/clock_failure lib-base-core)
    lib_test_register(lib base/win32/keyboard_layout lib-base-core)
    lib_test_register(lib base/win32/keyboard_decode lib-base-core)
    lib_test_register(lib window/win32/modifier_state lib-window)
    lib_test_register(lib window/win32/host lib-window FAULT_COUNT 4)
    lib_window_test_fixture(lib-test-window-win32-host capture)
    lib_test_register(lib console/win32/console_reader_failure lib-console)
    lib_test_register(lib console/win32/console lib-console)
    lib_test_register(lib console-broker/broker_blocking_gate lib-console-broker)
    add_library(lib-test-console-win32-output-gate OBJECT console/win32/output_gate.c)
    target_link_libraries(lib-test-console-win32-output-gate PRIVATE lib-console)
    lib_test_assertions(lib-test-console-win32-output-gate)
    target_link_libraries(lib-test-console-broker-broker-blocking-gate PRIVATE lib-test-console-win32-output-gate)
    lib_test_register(lib console/console_blocking_gate lib-console)
    lib_test_register(lib base/win32/sync lib-base-core)
    lib_test_register(lib base/win32/process_directory lib-base-core)
    lib_test_register(lib audio/pcm/stream lib-types lib-base-core FAULT_COUNT 1)
    lib_test_register(lib console/win32/console_cancel lib-console FAULT_COUNT 4)

    # POSIX doubles guard the Linux headers. Never fall through to the host
    # bindings exported by lib-types when exercising a Linux leaf on Windows.
    set(linux_headers "${CMAKE_CURRENT_BINARY_DIR}/include/linux")
    file(MAKE_DIRECTORY "${linux_headers}/lib/types")
    foreach(group IN LISTS types_groups_linux)
        set(binding "${LIB_ROOT}/types/linux/${group}_interface.h")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${binding}")
        file(CREATE_LINK "${binding}" "${linux_headers}/lib/types/os_${group}_interface.h")
    endforeach()
    foreach(target IN LISTS SHARED_LIB_TEST_TARGETS)
        if(target MATCHES "-linux-")
            target_include_directories(${target} BEFORE PRIVATE "${linux_headers}")
        endif()
    endforeach()
endif()
# Layout starts with lib_scan_components(), including the full dependency graph.
add_test(NAME lib.types-layout COMMAND "${CMAKE_COMMAND}" ${LIB_CHECK_OPTIONS} "-DLIBRARY_ROOT:PATH=${LIB_ROOT}"
    "-DLIB_PROVIDER_EXCLUSIONS=${LIB_PROVIDER_EXCLUSIONS}" -P "${LIB_ROOT}/verify_types_layout.cmake")
add_test(NAME lib.test-manifest
    COMMAND "${CMAKE_COMMAND}" -DTEST_ROOT:PATH=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_LIST_DIR}/support/verify_manifest.cmake")
add_test(NAME lib.manifest
        COMMAND "${CMAKE_COMMAND}" -DLIBRARY_ROOT:PATH=${LIB_ROOT}
            -P "${LIB_ROOT}/verify_manifest.cmake")
    add_test(NAME lib.linux-build-contract
        COMMAND "${CMAKE_COMMAND}" -DLIBRARY_CMAKE:FILEPATH=${LIB_ROOT}/CMakeLists.txt
            -P "${LIB_ROOT}/verify_linux_build_contract.cmake")
set_tests_properties(
    lib.test-boundaries
    lib.manifest
    lib.linux-build-contract
    lib.types-layout
    lib.test-manifest
    PROPERTIES LABELS "unit;lib" TIMEOUT 30)

include("${CMAKE_CURRENT_LIST_DIR}/support/verify_links.cmake")
lib_test_symbols(lib)
lib_test_verify_registration(lib)

# One suite-owned build entry for importing products.  CTest registration and
# standalone configuration remain unchanged; this only builds every executable
# CTest case before a parent invokes its aggregate test runner.
add_custom_target(shared-lib-tests DEPENDS ${SHARED_LIB_TEST_TARGETS})
