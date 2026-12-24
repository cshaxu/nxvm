cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-nxvm-product LANGUAGES C)
    enable_testing()
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

get_filename_component(NXVM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/nxvm-product" ABSOLUTE)
if(NOT TARGET nxvm-product)
    add_subdirectory("${NXVM_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/nxvm-product")
endif()
set(SHARED_NXVM_PRODUCT_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/../register.cmake")
shared_register_test(nxvm-product composition/machine nxvm-product)
shared_register_test(nxvm-product composition/ini nxvm-product)
shared_register_test(nxvm-product composition/factory nxvm-product)
shared_register_test(nxvm-product composition/startup nxvm-product)
add_custom_target(shared-nxvm-product-tests DEPENDS ${SHARED_NXVM_PRODUCT_TEST_TARGETS})

# These three host harnesses launch real products or select their binding.
# New integration tests and all fixture headers follow the unit rules by default.
set(host_sources setup/session_ini.c
    integration/product_ini_identity_smoke.c integration/dos/pc_profile_floppy_boot_matrix.c)
string(REPLACE ";" "\\;" host_sources_argument "${host_sources}")

add_test(NAME nxvm-product.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_LIST_DIR}"
    "-DTEST_HOST_SOURCES=${host_sources_argument}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_types_boundary.cmake")
add_test(NAME nxvm-product.test-ownership COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" "-DTEST_LAYER=nxvm-product"
    "-DTEST_HOST_SOURCES=${host_sources_argument}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake")
add_test(NAME nxvm-product.manifest COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" -P "${NXVM_ROOT}/verify_manifest.cmake")
add_test(NAME nxvm-product.corpus COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" -P "${NXVM_ROOT}/verify_corpus.cmake")
add_test(NAME nxvm-product.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
set_tests_properties(
    nxvm-product.test-types-boundary
    nxvm-product.test-ownership
    nxvm-product.manifest
    nxvm-product.corpus
    nxvm-product.test-manifest
    PROPERTIES LABELS "unit;nxvm-product" TIMEOUT 30)

shared_verify_test_links(nxvm-product)
