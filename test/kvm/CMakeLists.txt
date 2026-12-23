cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-kvm LANGUAGES C)
    enable_testing()
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
get_filename_component(LIB_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/lib" ABSOLUTE)
get_filename_component(KVM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/kvm" ABSOLUTE)
if(NOT TARGET types)
    add_subdirectory("${LIB_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()
if(NOT TARGET kvm-session)
    add_subdirectory("${KVM_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/kvm")
endif()

set(SHARED_KVM_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/register.cmake")

shared_register_test(kvm base/kvm_component_contract kvm-base)
shared_register_test(kvm base/kvm_mailbox_selection kvm-base)
shared_register_test(kvm base/frame_exchange kvm-base)
shared_register_test(kvm base/publisher kvm-base)
shared_register_test(kvm base/text_cursor kvm-base)
shared_register_test(kvm window/kvm_frame_copy kvm-window)
shared_register_test(kvm window/window_failure_output kvm-window)
shared_register_test(kvm console/text_frame_contract kvm-console)
shared_register_test(kvm console/console_failure_output kvm-console)
shared_register_test(kvm base/hotkey_policy kvm-base)
shared_register_test(kvm base/input_delivery kvm-base)
shared_register_test(kvm window/geometry kvm-window)
shared_register_test(kvm session/session kvm-session)
shared_register_test(kvm console/linux/component kvm-console)
shared_register_test(kvm window/linux/component kvm-window)

if(WIN32)
    shared_register_test(kvm base/kvm_frame_lock kvm-base)
    shared_register_test(kvm window/win32/modifier_state types user32)
    shared_register_test(kvm window/kvm_leaf_control_capacity kvm-window)
    shared_register_test(kvm console/win32/kvm_console_retirement_barrier kvm-console)
    shared_register_test(kvm base/kvm_keyboard_lifetime kvm-base)
    shared_register_test(kvm console/win32/console_keyboard_lifetime kvm-console)
    shared_register_test(kvm console/win32/kvm_shutdown_failure kvm-console FAULT_COUNT 4)
    shared_register_test(kvm window/win32/kvm_window_capture_contract kvm-window FAULT_COUNT 4)
    foreach(probe IN ITEMS window/kvm_frame_damage_mouse integration/kvm_window_retirement
            integration/kvm_window_modal window/win32/kvm_input_admission
            window/win32/window_keyboard_lifetime)
        shared_register_test(kvm ${probe} kvm-window)
    endforeach()
    lib_test_broker_display()
    shared_register_test(kvm integration/console_broker_display
        lib-test-broker-display console-broker kvm-console)
    target_sources(kvm-test-integration-kvm_window_retirement PRIVATE window/win32/retirement.c)
    add_library(kvm-test-keyboard OBJECT base/keyboard_layout.c "${KVM_ROOT}/base/input.c")
    target_link_libraries(kvm-test-keyboard PRIVATE kvm-base)
    target_compile_definitions(kvm-test-keyboard PRIVATE base_keyboard_map_scalar=test_keyboard_map_scalar)
    foreach(target IN ITEMS kvm-test-base-kvm_keyboard_lifetime
            kvm-test-console-win32-console_keyboard_lifetime
            kvm-test-window-win32-window_keyboard_lifetime)
        target_sources(${target} PRIVATE $<TARGET_OBJECTS:kvm-test-keyboard>)
    endforeach()
    # Real native windows/consoles can affect the user's desktop even when hidden.
    set_property(TEST kvm.integration/kvm_window_modal kvm.integration/kvm_window_retirement
        kvm.integration/console_broker_display APPEND PROPERTY LABELS desktop)
    # These tests create real native Console/Window state. Serialize only that
    # shared desktop resource; independent tests still run concurrently.
    set_property(TEST kvm.integration/kvm_window_modal kvm.integration/kvm_window_retirement
        kvm.integration/console_broker_display PROPERTY RESOURCE_LOCK native_desktop)
endif()

if(WIN32 AND CMAKE_C_COMPILER_ID STREQUAL "GNU" AND CMAKE_GENERATOR STREQUAL "Ninja")
    add_test(NAME kvm.integration/kvm_frontend COMMAND "${CMAKE_COMMAND}"
        "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
        "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
        "-DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/integration/standalone.cmake")
    set_tests_properties(kvm.integration/kvm_frontend PROPERTIES
        LABELS "integration;kvm;desktop" TIMEOUT 90 PROCESSORS 2 RESOURCE_LOCK native_desktop)
endif()

add_test(NAME kvm.test-boundaries COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DTEST_LAYER=kvm"
    "-DTEST_SOURCE_ROOT=${KVM_ROOT}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/../lib/support/verify_test_boundaries.cmake")
add_test(NAME kvm.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/../lib/support/verify_types_boundary.cmake")
add_test(NAME kvm.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/../lib/support/verify_manifest.cmake")
foreach(check IN ITEMS corpus manifest)
    add_test(NAME kvm.${check} COMMAND "${CMAKE_COMMAND}"
        "-DKVM_ROOT=${KVM_ROOT}" -P "${KVM_ROOT}/verify_${check}.cmake")
endforeach()
add_test(NAME kvm.corpus-selftest COMMAND "${CMAKE_COMMAND}"
    "-DKVM_ROOT=${KVM_ROOT}" "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus_selftest.cmake")
add_test(NAME kvm.naming COMMAND "${CMAKE_COMMAND}"
    "-DKVM_NAMING_ROOT=${CMAKE_CURRENT_SOURCE_DIR}/../.." -P "${KVM_ROOT}/verify_kvm_naming.cmake")
add_test(NAME kvm.naming-forbidden COMMAND "${CMAKE_COMMAND}"
    "-DKVM_NAMING_ROOT=${CMAKE_CURRENT_BINARY_DIR}/fixtures/naming"
    "-DKVM_NAMING_VERIFIER=${KVM_ROOT}/verify_kvm_naming.cmake"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/kvm_naming_forbidden_smoke.cmake")
add_test(NAME kvm.test-boundaries-selftest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}" "-DTEST_SOURCE_ROOT=${KVM_ROOT}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/test_boundaries_selftest.cmake")
set_tests_properties(kvm.test-boundaries kvm.test-types-boundary kvm.test-manifest
    kvm.corpus kvm.manifest kvm.corpus-selftest
    kvm.test-boundaries-selftest PROPERTIES LABELS "unit;kvm" TIMEOUT 60)
set_tests_properties(kvm.naming kvm.naming-forbidden PROPERTIES LABELS "unit;kvm" TIMEOUT 30)
include("${CMAKE_CURRENT_LIST_DIR}/verify_links.cmake")
shared_verify_test_registration(kvm)
add_custom_target(shared-kvm-tests DEPENDS ${SHARED_KVM_TEST_TARGETS})
