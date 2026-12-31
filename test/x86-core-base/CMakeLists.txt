cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-x86-core-base LANGUAGES C)
    enable_testing()
endif()
if(NOT TARGET x86-core-base)
    add_subdirectory(../../src/x86-core-base x86-core-base)
endif()
include(../register.cmake)
shared_test_suite(x86-core-base cpu LINK x86-core-base-headers CASES
    cpu/alu cpu/string cpu/control cpu/address cpu/decode cpu/data)
lib_test_register(x86-core-base plan x86-core-base)
shared_test_suite(x86-core-base machine LINK x86-core-base CASES
    machine/clock machine/configuration machine/port_map
    machine/ram_context machine/memory_routes machine/memory_span)
shared_register_core_manifests(x86-core-base)
shared_register_core_corpus(x86-core-base)
add_test(NAME x86-core-base.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_LIST_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_types_boundary.cmake")
set_tests_properties(x86-core-base.test-types-boundary PROPERTIES LABELS "unit;x86-core-base" TIMEOUT 30)

foreach(root IN ITEMS src test)
    set(directory "${CMAKE_CURRENT_LIST_DIR}/../../${root}/x86-core-base")
    add_test(NAME x86-core-base.${root}-ownership COMMAND "${CMAKE_COMMAND}"
        "-DTEST_ROOT=${directory}" -DTEST_LAYER=x86-core-base
        -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake")
    set_tests_properties(x86-core-base.${root}-ownership
        PROPERTIES LABELS "unit;x86-core-base" TIMEOUT 30)
endforeach()
shared_verify_test_registration(x86-core-base)
