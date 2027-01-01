cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-x86-core-whp LANGUAGES C)
    enable_testing()
endif()
if(NOT TARGET x86-core-whp)
    add_subdirectory(../../src/x86-core-whp x86-core-whp)
endif()
include(../register.cmake)
repository_test_package(x86-core-whp)
if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    lib_test_register(x86-core-whp store x86-core-whp lib-base)
    target_link_options(x86-core-whp-test-store PRIVATE
        LINKER:--wrap=WHvGetVirtualProcessorRegisters LINKER:--wrap=WHvSetVirtualProcessorRegisters
        LINKER:--wrap=WHvTranslateGva)
endif()
shared_register_machine_contract(x86-core-whp x86-core-whp)
shared_register_core_manifests(x86-core-whp)
shared_register_core_corpus(x86-core-whp)
add_test(NAME x86-core-whp.test-ownership COMMAND "${CMAKE_COMMAND}" ${LIB_CHECK_OPTIONS}
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" -DTEST_LAYER=x86-core-whp
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake")
set_tests_properties(x86-core-whp.test-ownership PROPERTIES LABELS "unit;x86-core-whp" TIMEOUT 30)
lib_test_verify_registration(x86-core-whp)
