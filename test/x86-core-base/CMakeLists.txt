cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-x86-core-base LANGUAGES C)
    enable_testing()
endif()
if(NOT TARGET x86-core-base)
    add_subdirectory(../../src/x86-core-base x86-core-base)
endif()
include(../register.cmake)
shared_register_test(x86-core-base cpu/alu x86-core-base)
shared_register_test(x86-core-base plan x86-core-base)
shared_register_test(x86-core-base machine/clock x86-core-base)
shared_register_test(x86-core-base machine/configuration x86-core-base)
shared_register_test(x86-core-base machine/port_map x86-core-base)
shared_register_test(x86-core-base machine/ram_context x86-core-base)
shared_register_test(x86-core-base machine/memory_routes x86-core-base)
shared_register_test(x86-core-base machine/memory_span x86-core-base)
shared_verify_test_registration(x86-core-base)

foreach(root IN ITEMS src test)
    set(directory "${CMAKE_CURRENT_LIST_DIR}/../../${root}/x86-core-base")
    add_test(NAME x86-core-base.${root}-manifest COMMAND "${CMAKE_COMMAND}"
        "-DTEST_ROOT=${directory}" -P "${CMAKE_CURRENT_LIST_DIR}/../verify_manifest.cmake")
    add_test(NAME x86-core-base.${root}-ownership COMMAND "${CMAKE_COMMAND}"
        "-DTEST_ROOT=${directory}" -DTEST_LAYER=x86-core-base
        -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake")
    set_tests_properties(x86-core-base.${root}-manifest x86-core-base.${root}-ownership
        PROPERTIES LABELS "unit;x86-core-base" TIMEOUT 30)
endforeach()
