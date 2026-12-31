cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-emulator LANGUAGES C)
    enable_testing()
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
get_filename_component(EMULATOR_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/emulator" ABSOLUTE)
get_filename_component(LIB_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/lib" ABSOLUTE)
if(NOT TARGET lib-types)
    add_subdirectory("${LIB_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()
if(NOT TARGET kvm-session)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/kvm" "${CMAKE_CURRENT_BINARY_DIR}/kvm")
endif()
if(NOT TARGET emulator-session)
    add_subdirectory("${EMULATOR_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/emulator")
endif()

set(SHARED_EMULATOR_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/register.cmake")

add_test(NAME emulator.test-boundaries COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DTEST_LAYER=emulator"
    "-DTEST_SOURCE_ROOT=${EMULATOR_ROOT}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_test_boundaries.cmake")

lib_test_register(emulator session/sync emulator-session)
lib_test_register(emulator session/session_queue_failure emulator-session)
lib_test_register(emulator session/presentation_plan emulator-session)
lib_test_register(emulator session/reconciler emulator-session)
lib_test_register(emulator session/control_state_matrix emulator-session)
lib_test_register(emulator session/control_reconciler emulator-session)
lib_test_register(emulator machine/input_queue_mouse_fifo emulator-machine)
lib_test_register(emulator machine/input_queue_ownership emulator-machine)
lib_test_register(emulator machine/input_queue_capacity emulator-machine)
lib_test_register(emulator machine/machine_wait emulator-machine)
lib_test_register(emulator snapshot/snapshot lib-storage)
lib_test_register(emulator session/physical_key_identity emulator-session)
lib_test_register(emulator session/session_frame emulator-session)
lib_test_register(emulator session/session_monitor emulator-session)
lib_test_register(emulator session/presentation kvm-session lib-base lib-console-broker)
lib_test_register(emulator control/control emulator-control)
lib_test_register(emulator product/composition lib-types)
target_compile_definitions(emulator-test-product-composition PRIVATE
    printf=emulator_product_test_composition_smoke_printf)
lib_test_register(emulator product/monitor emulator-product-monitor)
lib_test_register(emulator product/machine emulator-machine kvm-base)
target_sources(emulator-test-product-machine PRIVATE product/machine_fixture.c)

foreach(check IN ITEMS manifest corpus)
    add_test(NAME emulator.${check} COMMAND "${CMAKE_COMMAND}"
        "-DEMULATOR_ROOT=${EMULATOR_ROOT}" "-DEMULATOR_TEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
        -P "${EMULATOR_ROOT}/verify_${check}.cmake")
endforeach()
add_test(NAME emulator.verifier-negative COMMAND "${CMAKE_COMMAND}"
    "-DEMULATOR_ROOT=${EMULATOR_ROOT}"
    "-DPROBE_ROOT=${CMAKE_CURRENT_BINARY_DIR}/verifier-probe"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_negative.cmake")
add_test(NAME emulator.consumer-link COMMAND "${CMAKE_COMMAND}"
    "-DEMULATOR_ROOT=${EMULATOR_ROOT}"
    "-DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}"
    "-Dcompiler=${CMAKE_C_COMPILER}" "-DPROBE_ROOT=${CMAKE_CURRENT_BINARY_DIR}/consumer-link"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_consumer.cmake")
add_test(NAME emulator.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/../lib/support/verify_types_boundary.cmake")
add_test(NAME emulator.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
set_tests_properties(
    emulator.test-boundaries
    emulator.manifest
    emulator.corpus
    emulator.verifier-negative
    emulator.consumer-link
    emulator.test-types-boundary
    emulator.test-manifest
    PROPERTIES LABELS "unit;emulator" TIMEOUT 30)

set_tests_properties(emulator.verifier-negative emulator.consumer-link PROPERTIES TIMEOUT 60 COST 15)
include("${CMAKE_CURRENT_LIST_DIR}/verify_links.cmake")
lib_test_verify_registration(emulator)

# One suite-owned build entry for importing products.  CTest registration and
# standalone configuration remain unchanged.
add_custom_target(shared-emulator-tests DEPENDS ${SHARED_EMULATOR_TEST_TARGETS})
