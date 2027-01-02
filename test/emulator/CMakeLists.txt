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
    add_subdirectory("${LIB_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/lib" EXCLUDE_FROM_ALL)
endif()
if(NOT TARGET emulator-product-monitor)
    add_subdirectory("${EMULATOR_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/emulator")
endif()

if(EMULATOR_BUILD_RUNTIME AND (NOT TARGET emulator-session))
    message(FATAL_ERROR "Incomplete emulator production targets")
endif()
set(SHARED_EMULATOR_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/register.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../src/emulator/name_policy.cmake")
if(NOT DEFINED LIB_CHECK_OPTIONS)
    lib_test_policies("${emulator_test_layers}")
endif()

lib_test_register(emulator product/monitor emulator-product-monitor)
set(boundary_units)
set(checks manifest)
if(TARGET emulator-session)
    list(APPEND checks corpus)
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
    include(machine/input_probe.cmake)
    lib_test_register(emulator snapshot/snapshot lib-storage emulator-test-machine-input-probe)
    lib_test_register(emulator session/physical_key_identity emulator-session)
    add_test(NAME emulator.contracts COMMAND "${CMAKE_COMMAND}" "-DEMULATOR_ROOT=${EMULATOR_ROOT}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/contracts.cmake")
    set_tests_properties(emulator.contracts PROPERTIES LABELS "unit;emulator" TIMEOUT 30)
    lib_test_register(emulator session/session_frame emulator-session emulator-test-machine-input-probe)
    target_sources(emulator-test-session-session-frame PRIVATE
        "${EMULATOR_ROOT}/../../test/kvm/session/probe.c"
        "${EMULATOR_ROOT}/../../test/kvm/window/probe.c")
    lib_test_register(emulator session/session_monitor emulator-session emulator-test-machine-input-probe)
    lib_test_register(emulator session/presentation kvm-session emulator-control lib-base-core lib-console-broker)
    lib_test_sources(emulator-test-session-presentation console/probe.c)
    target_sources(emulator-test-session-presentation PRIVATE
        "${EMULATOR_ROOT}/../../test/kvm/console/probe.c"
        "${EMULATOR_ROOT}/../../test/kvm/window/probe.c")
    lib_test_register(emulator control/control emulator-control)
    lib_test_sources(emulator-test-control-control console/probe.c)
    add_library(emulator-test-session-composition-probe OBJECT session/composition_probe.c)
    target_link_libraries(emulator-test-session-composition-probe PRIVATE emulator-session)
    lib_test_assertions(emulator-test-session-composition-probe)
    lib_test_register(emulator product/composition lib-types kvm-base emulator-session
        emulator-test-machine-input-probe emulator-test-session-composition-probe)
    lib_test_sources(emulator-test-product-composition console/probe.c)
    target_sources(emulator-test-product-composition PRIVATE
        "${EMULATOR_ROOT}/../../test/kvm/base/publisher_probe.c")
    target_compile_definitions(emulator-test-product-composition PRIVATE
        printf=emulator_product_test_composition_smoke_printf)
    lib_test_register(emulator product/machine emulator-machine kvm-base)
    target_sources(emulator-test-product-machine PRIVATE product/machine_fixture.c)
else()
    lib_test_selected_units(SHARED_EMULATOR_TEST_TARGETS boundary_units)
endif()

add_test(NAME emulator.test-boundaries COMMAND "${CMAKE_COMMAND}" ${LIB_CHECK_OPTIONS} ${boundary_units}
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DTEST_LAYER=emulator"
    "-DTEST_SOURCE_ROOT=${EMULATOR_ROOT}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_test_boundaries.cmake")

foreach(check IN LISTS checks)
    add_test(NAME emulator.${check} COMMAND "${CMAKE_COMMAND}" ${LIB_CHECK_OPTIONS}
        "-DEMULATOR_ROOT=${EMULATOR_ROOT}"
        -P "${EMULATOR_ROOT}/verify_${check}.cmake")
endforeach()
add_test(NAME emulator.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
list(TRANSFORM checks PREPEND "emulator.")
set_tests_properties(
    emulator.test-boundaries
    ${checks}
    emulator.test-manifest
    PROPERTIES LABELS "unit;emulator" TIMEOUT 30)

include("${CMAKE_CURRENT_LIST_DIR}/verify_links.cmake")
lib_test_symbols(emulator)
lib_test_verify_registration(emulator)

# One suite-owned build entry for importing products.  CTest registration and
# standalone configuration remain unchanged.
add_custom_target(shared-emulator-tests DEPENDS ${SHARED_EMULATOR_TEST_TARGETS})
