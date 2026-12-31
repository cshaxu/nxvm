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

foreach(host IN ITEMS linux win32)
    get_directory_property(types_groups_${host} DIRECTORY "${LIB_ROOT}" DEFINITION types_groups_${host})
    get_directory_property(providers_${host} DIRECTORY "${LIB_ROOT}" DEFINITION platform_sources_${host})
endforeach()

# Tests consume only shared sources; no importing product resources or targets.
set(SHARED_LIB_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/support/register.cmake")

# Flat tracked inputs; only the disposable negative corpus needs owner paths.
foreach(fixture IN ITEMS "dag/console-broker/forbidden_include.c"
        "relative/console-broker/forbidden_relative_include.c")
    get_filename_component(name "${fixture}" NAME)
    configure_file("fixtures/${name}.in" "fixtures/${fixture}" COPYONLY)
endforeach()

add_test(NAME lib.test-boundaries COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DTEST_LAYER=lib"
    "-DTEST_SOURCE_ROOT=${LIB_ROOT}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/support/verify_test_boundaries.cmake")
add_test(NAME lib.test-boundaries-selftest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}"
    "-DTEST_SOURCE_ROOT=${LIB_ROOT}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/support/test_boundaries_selftest.cmake")
add_test(NAME lib.test-registration COMMAND "${CMAKE_COMMAND}"
    "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/support/registration_selftest.cmake")

lib_test_register(lib console/lib_console lib-console)
lib_test_register(lib types/types_contract lib-types)
if(UNIX)
    target_link_libraries(lib-test-types-types-contract PRIVATE m)
endif()
lib_test_register(lib base/clock lib-base)
lib_test_register(lib base/sha256 lib-base)
lib_test_register(lib base/process_directory lib-base)
lib_test_register(lib base/base_text lib-base)
lib_test_register(lib base/keyboard_decode lib-base)
lib_test_register(lib base/sync lib-base)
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
    lib_test_register(lib audio/pcm/stream lib-types lib-base)
endif()
lib_test_register(lib audio/midi/midi_output lib-audio-midi)
lib_test_register(lib audio/midi/linux/output lib-audio-midi)
lib_test_register(lib console-broker/broker_failure_output lib-console-broker)
lib_test_register(lib console/linux/console lib-types)
lib_test_register(lib window/linux/component lib-types)
lib_test_register(lib base/linux/sync lib-base)
lib_test_register(lib base/linux/process_directory lib-base)
lib_test_register(lib storage/linux/file lib-storage)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    lib_test_register(lib storage/linux/file_lock lib-storage)
endif()
lib_test_register(lib base/linux/keyboard_decode lib-base)
lib_test_register(lib base/linux/clock_failure lib-base)
lib_test_register(lib audio/pcm/linux/stream lib-audio-pcm)

if(WIN32)
    lib_test_register(lib storage/win32/file lib-storage)
    lib_test_register(lib audio/pcm/win32/stream lib-types lib-base)
    lib_test_register(lib audio/midi/win32/output lib-audio-midi)
    lib_test_register(lib console/lib_console_event_gate lib-console)
    lib_test_register(lib console-broker/console_broker lib-console)
    lib_test_register(lib base/win32/clock_failure lib-base)
    lib_test_register(lib base/win32/keyboard_layout lib-base)
    lib_test_register(lib base/win32/keyboard_decode lib-base)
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
    lib_test_register(lib base/win32/sync lib-base)
    lib_test_register(lib base/win32/process_directory lib-base)
    lib_test_register(lib audio/pcm/stream lib-types lib-base FAULT_COUNT 1)
    lib_test_register(lib console/win32/console_cancel lib-console FAULT_COUNT 4)

    # POSIX doubles guard the Linux headers. Never fall through to the host
    # bindings exported by lib-types when exercising a Linux leaf on Windows.
    set(linux_headers "${CMAKE_CURRENT_BINARY_DIR}/include/linux")
    foreach(group IN LISTS types_groups_linux)
        configure_file("${LIB_ROOT}/types/linux/${group}_interface.h"
            "${linux_headers}/lib/types/os_${group}_interface.h" COPYONLY)
    endforeach()
    foreach(target IN LISTS SHARED_LIB_TEST_TARGETS)
        if(target MATCHES "-linux-")
            target_include_directories(${target} BEFORE PRIVATE "${linux_headers}")
        endif()
    endforeach()
endif()
lib_test_positive_check(lib.types-layout lib "-DLIBRARY_ROOT:PATH=${LIB_ROOT}"
    -P "${LIB_ROOT}/verify_types_layout.cmake")
add_test(NAME lib.test-manifest
    COMMAND "${CMAKE_COMMAND}" -DTEST_ROOT:PATH=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_LIST_DIR}/support/verify_manifest.cmake")
add_test(NAME lib.manifest
        COMMAND "${CMAKE_COMMAND}" -DLIBRARY_ROOT:PATH=${LIB_ROOT}
            -P "${LIB_ROOT}/verify_manifest.cmake")
    add_test(NAME lib.linux-build-contract
        COMMAND "${CMAKE_COMMAND}" -DLIBRARY_CMAKE:FILEPATH=${LIB_ROOT}/CMakeLists.txt
            -P "${LIB_ROOT}/verify_linux_build_contract.cmake")
lib_test_positive_check(lib.component-dag lib "-DLIBRARY_ROOT:PATH=${LIB_ROOT}"
    -P "${LIB_ROOT}/verify_component_dependencies.cmake")
function(lib_test_reject_dependency name fixture expected)
    add_test(NAME lib.${name}
        COMMAND "${CMAKE_COMMAND}"
            -DLIBRARY_ROOT:PATH=${CMAKE_CURRENT_BINARY_DIR}/fixtures/${fixture}
            -DLIBRARY_VERIFIER:FILEPATH=${LIB_ROOT}/verify_component_dependencies.cmake
            "-DLIBRARY_EXPECTED_ERROR:STRING=${expected}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/component_dag_forbidden_include_smoke.cmake")
endfunction()

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fixtures/unknown/base")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/fixtures/unknown/base/probe.c"
    "#include \"lib/unknown/probe.h\"\n")
lib_test_reject_dependency(component-dag-forbidden-include dag
    "Forbidden component edge: console-broker -> storage")
lib_test_reject_dependency(component-dag-relative-include relative "canonical lib/")
lib_test_reject_dependency(component-dag-unknown-include unknown "Unknown component edge: base -> unknown")
# Reuse the provider lists only in the invocation that configured them.
add_test(NAME lib.types-layout-selftest COMMAND "${CMAKE_COMMAND}"
    "-Dtypes_groups_linux=${types_groups_linux}" "-Dtypes_groups_win32=${types_groups_win32}"
    "-Dproviders_linux=${providers_linux}" "-Dproviders_win32=${providers_win32}"
    "-DLIBRARY_ROOT=${LIB_ROOT}" "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/types_layout_selftest.cmake")
add_test(NAME lib.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/support/verify_types_boundary.cmake")
add_test(NAME lib.test-types-boundary-selftest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/support/types_boundary_selftest.cmake")
set_tests_properties(
    lib.test-boundaries
    lib.test-boundaries-selftest
    lib.test-registration
    lib.manifest
    lib.linux-build-contract
    lib.component-dag-forbidden-include
    lib.component-dag-relative-include
    lib.component-dag-unknown-include
    lib.types-layout-selftest
    lib.test-types-boundary
    lib.test-types-boundary-selftest
    lib.test-manifest
    PROPERTIES LABELS "unit;lib" TIMEOUT 30)

# These self-tests configure isolated fixtures.  The verified contract is
# bounded configuration completion, not a 30-second wall-clock race while the
# complete suite is concurrently compiling/verifying other fixtures.
set_tests_properties(lib.test-boundaries-selftest lib.test-types-boundary-selftest
    PROPERTIES TIMEOUT 60)

set_tests_properties(lib.types-layout-selftest PROPERTIES TIMEOUT 180 PROCESSORS 2 COST 30)
include("${CMAKE_CURRENT_LIST_DIR}/support/verify_links.cmake")
lib_test_verify_registration(lib)

# One suite-owned build entry for importing products.  CTest registration and
# standalone configuration remain unchanged; this only builds every executable
# CTest case before a parent invokes its aggregate test runner.
add_custom_target(shared-lib-tests DEPENDS ${SHARED_LIB_TEST_TARGETS})
