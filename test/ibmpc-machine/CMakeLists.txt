cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-ibmpc-machine LANGUAGES C)
    enable_testing()
endif()
if(DEFINED REPOSITORY_TEST_WORK)
    set(test_work "${REPOSITORY_TEST_WORK}/ibmpc-machine")
else()
    set(test_work "${CMAKE_CURRENT_BINARY_DIR}")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

get_filename_component(NXVM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/ibmpc-machine" ABSOLUTE)
if(NOT TARGET ibmpc-machine)
    add_subdirectory("${NXVM_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/ibmpc-machine")
endif()
set(SHARED_IBMPC_MACHINE_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/../register.cmake")
set(IBMPC_MACHINE_CASES)
add_library(ibmpc-machine-test-runtime-backend-contract OBJECT runtime/backend_contract_smoke.c)
target_link_libraries(ibmpc-machine-test-runtime-backend-contract PRIVATE lib-types)
if(MSVC)
    target_compile_options(ibmpc-machine-test-runtime-backend-contract PRIVATE /UNDEBUG)
else()
    target_compile_options(ibmpc-machine-test-runtime-backend-contract PRIVATE -UNDEBUG)
endif()
add_executable(ibmpc-machine-test-runtime-backend-contract-soft $<TARGET_OBJECTS:ibmpc-machine-test-runtime-backend-contract>)
target_link_libraries(ibmpc-machine-test-runtime-backend-contract-soft PRIVATE ibmpc-machine)
add_test(NAME ibmpc-machine.runtime/backend_contract COMMAND ibmpc-machine-test-runtime-backend-contract-soft)
set_tests_properties(ibmpc-machine.runtime/backend_contract PROPERTIES LABELS "unit;ibmpc-machine" TIMEOUT 30)
list(APPEND IBMPC_MACHINE_CASES ibmpc-machine-test-runtime-backend-contract-soft)
set(NXVM_TEST_ROOT "${CMAKE_CURRENT_LIST_DIR}")
foreach(media_case IN ITEMS provider direct_readonly)
    if(media_case STREQUAL "provider")
        set(media_target ibmpc-machine-test-media-provider)
    else()
        set(media_target ibmpc-machine-test-media-direct-readonly)
    endif()
    add_executable(${media_target} ${NXVM_TEST_ROOT}/media/${media_case}_smoke.c)
    target_link_libraries(${media_target} PRIVATE ibmpc-machine-media)
    if(media_case STREQUAL "provider")
        # This fixture also exercises the Board registry and dispatch.
        target_link_libraries(${media_target} PRIVATE ibmpc-hardware-board-support)
    endif()
    add_test(NAME ibmpc-machine.media/${media_case} COMMAND ${media_target})
    file(MAKE_DIRECTORY "${test_work}/test/${media_target}")
    set_tests_properties(ibmpc-machine.media/${media_case} PROPERTIES LABELS "unit;ibmpc-machine" TIMEOUT 30
        WORKING_DIRECTORY "${test_work}/test/${media_target}")
    list(APPEND IBMPC_MACHINE_CASES ${media_target})
endforeach()

# Compile the media owners with owner-local resource/I/O failure injection.
# Production retains its single Storage path and has no test seam.
add_executable(ibmpc-machine-test-media-close-failure ${NXVM_TEST_ROOT}/media/close_failure_smoke.c)
target_link_libraries(ibmpc-machine-test-media-close-failure PRIVATE lib-types lib-storage)
add_test(NAME ibmpc-machine.media/close_failure COMMAND ibmpc-machine-test-media-close-failure)
set_tests_properties(ibmpc-machine.media/close_failure PROPERTIES LABELS "unit;ibmpc-machine" TIMEOUT 30)
list(APPEND IBMPC_MACHINE_CASES ibmpc-machine-test-media-close-failure)

add_executable(ibmpc-machine-test-runtime-executor-state ${NXVM_TEST_ROOT}/runtime/executor_state_smoke.c)
target_link_libraries(ibmpc-machine-test-runtime-executor-state PRIVATE ibmpc-machine)
add_test(NAME ibmpc-machine.runtime/executor_state COMMAND ibmpc-machine-test-runtime-executor-state)
set_tests_properties(ibmpc-machine.runtime/executor_state PROPERTIES LABELS "unit;ibmpc-machine" TIMEOUT 30)
list(APPEND IBMPC_MACHINE_CASES ibmpc-machine-test-runtime-executor-state)
lib_test_register(ibmpc-machine runtime/debug_budget ibmpc-machine)
lib_test_register(ibmpc-machine runtime/construction ibmpc-machine)
lib_test_register(ibmpc-machine runtime/preparation ibmpc-machine)
lib_test_register(ibmpc-machine runtime/input lib-types)
if(TARGET ibmpc-machine-backend)
    lib_test_register(ibmpc-machine backend/machine ibmpc-machine-backend)
    lib_test_register(ibmpc-machine backend/ini ibmpc-machine-backend lib-ini)
    lib_test_register(ibmpc-machine backend/factory ibmpc-machine-backend)
    lib_test_register(ibmpc-machine backend/startup ibmpc-machine-backend)
endif()
foreach(target IN LISTS IBMPC_MACHINE_CASES)
    lib_test_assertions(${target})
endforeach()
add_custom_target(shared-ibmpc-machine-tests DEPENDS ${IBMPC_MACHINE_CASES} ${SHARED_IBMPC_MACHINE_TEST_TARGETS})

# Host harnesses launch Windows products or select the binding.
set(host_sources backend/setup/session_ini.c backend/integration/product_ini_identity_smoke.c
    backend/integration/dos/pc_profile_floppy_boot_matrix.c)
string(REPLACE ";" "\\;" host_sources_argument "${host_sources}")
add_test(NAME ibmpc-machine.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_LIST_DIR}"
    "-DTEST_HOST_SOURCES=${host_sources_argument}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_types_boundary.cmake")
add_test(NAME ibmpc-machine.test-ownership COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" "-DTEST_LAYER=ibmpc-machine"
    "-DTEST_HOST_SOURCES=${host_sources_argument}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake")
add_test(NAME ibmpc-machine.manifest COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" -P "${NXVM_ROOT}/verify_manifest.cmake")
add_test(NAME ibmpc-machine.corpus COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" -P "${NXVM_ROOT}/verify_corpus.cmake")
add_test(NAME ibmpc-machine.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
set_tests_properties(
    ibmpc-machine.test-types-boundary
    ibmpc-machine.test-ownership
    ibmpc-machine.manifest
    ibmpc-machine.corpus
    ibmpc-machine.test-manifest
    PROPERTIES LABELS "unit;ibmpc-machine" TIMEOUT 30)

shared_verify_test_links(ibmpc-machine)
