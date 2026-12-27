cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-nxvm-machine LANGUAGES C)
    enable_testing()
endif()
if(DEFINED REPOSITORY_TEST_WORK)
    set(test_work "${REPOSITORY_TEST_WORK}/nxvm-machine")
else()
    set(test_work "${CMAKE_CURRENT_BINARY_DIR}")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

get_filename_component(NXVM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/nxvm-machine" ABSOLUTE)
if(NOT TARGET nxvm-machine)
    add_subdirectory("${NXVM_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/nxvm-machine")
endif()
set(SHARED_NXVM_MACHINE_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/../register.cmake")
set(NXVM_MACHINE_CASES)
add_library(nxvm-machine-test-runtime-backend-contract OBJECT runtime/backend_contract_smoke.c)
target_link_libraries(nxvm-machine-test-runtime-backend-contract PRIVATE lib-types)
if(MSVC)
    target_compile_options(nxvm-machine-test-runtime-backend-contract PRIVATE /UNDEBUG)
else()
    target_compile_options(nxvm-machine-test-runtime-backend-contract PRIVATE -UNDEBUG)
endif()
add_executable(nxvm-machine-test-runtime-backend-contract-soft $<TARGET_OBJECTS:nxvm-machine-test-runtime-backend-contract>)
target_link_libraries(nxvm-machine-test-runtime-backend-contract-soft PRIVATE nxvm-machine)
add_test(NAME nxvm-machine.runtime/backend_contract COMMAND nxvm-machine-test-runtime-backend-contract-soft)
set_tests_properties(nxvm-machine.runtime/backend_contract PROPERTIES LABELS "unit;nxvm-machine" TIMEOUT 30)
list(APPEND NXVM_MACHINE_CASES nxvm-machine-test-runtime-backend-contract-soft)
set(NXVM_TEST_ROOT "${CMAKE_CURRENT_LIST_DIR}")
foreach(media_case IN ITEMS provider direct_readonly)
    if(media_case STREQUAL "provider")
        set(media_target nxvm-machine-test-media-provider)
    else()
        set(media_target nxvm-machine-test-media-direct-readonly)
    endif()
    add_executable(${media_target} ${NXVM_TEST_ROOT}/media/${media_case}_smoke.c)
    target_link_libraries(${media_target} PRIVATE nxvm-machine-media)
    if(media_case STREQUAL "provider")
        # This fixture also exercises the Board registry and dispatch.
        target_link_libraries(${media_target} PRIVATE nxvm-hardware-board-support)
    endif()
    add_test(NAME nxvm-machine.media/${media_case} COMMAND ${media_target})
    file(MAKE_DIRECTORY "${test_work}/test/${media_target}")
    set_tests_properties(nxvm-machine.media/${media_case} PROPERTIES LABELS "unit;nxvm-machine" TIMEOUT 30
        WORKING_DIRECTORY "${test_work}/test/${media_target}")
    list(APPEND NXVM_MACHINE_CASES ${media_target})
endforeach()

# Compile the media owners with owner-local resource/I/O failure injection.
# Production retains its single Storage path and has no test seam.
add_executable(nxvm-machine-test-media-close-failure ${NXVM_TEST_ROOT}/media/close_failure_smoke.c)
target_link_libraries(nxvm-machine-test-media-close-failure PRIVATE lib-types lib-storage)
add_test(NAME nxvm-machine.media/close_failure COMMAND nxvm-machine-test-media-close-failure)
set_tests_properties(nxvm-machine.media/close_failure PROPERTIES LABELS "unit;nxvm-machine" TIMEOUT 30)
list(APPEND NXVM_MACHINE_CASES nxvm-machine-test-media-close-failure)

add_executable(nxvm-machine-test-runtime-executor-state ${NXVM_TEST_ROOT}/runtime/executor_state_smoke.c)
target_link_libraries(nxvm-machine-test-runtime-executor-state PRIVATE nxvm-machine)
add_test(NAME nxvm-machine.runtime/executor_state COMMAND nxvm-machine-test-runtime-executor-state)
set_tests_properties(nxvm-machine.runtime/executor_state PROPERTIES LABELS "unit;nxvm-machine" TIMEOUT 30)
list(APPEND NXVM_MACHINE_CASES nxvm-machine-test-runtime-executor-state)
lib_test_register(nxvm-machine runtime/debug_budget nxvm-machine)
lib_test_register(nxvm-machine runtime/construction nxvm-machine)
lib_test_register(nxvm-machine runtime/preparation nxvm-machine)
lib_test_register(nxvm-machine runtime/input lib-types)
foreach(target IN LISTS NXVM_MACHINE_CASES)
    lib_test_assertions(${target})
endforeach()
add_custom_target(shared-nxvm-machine-tests DEPENDS ${NXVM_MACHINE_CASES} ${SHARED_NXVM_MACHINE_TEST_TARGETS})

add_test(NAME nxvm-machine.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_LIST_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_types_boundary.cmake")
add_test(NAME nxvm-machine.test-ownership COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" "-DTEST_LAYER=nxvm-machine"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake")
add_test(NAME nxvm-machine.manifest COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" -P "${NXVM_ROOT}/verify_manifest.cmake")
add_test(NAME nxvm-machine.corpus COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" -P "${NXVM_ROOT}/verify_corpus.cmake")
add_test(NAME nxvm-machine.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
set_tests_properties(
    nxvm-machine.test-types-boundary
    nxvm-machine.test-ownership
    nxvm-machine.manifest
    nxvm-machine.corpus
    nxvm-machine.test-manifest
    PROPERTIES LABELS "unit;nxvm-machine" TIMEOUT 30)

shared_verify_test_links(nxvm-machine)
