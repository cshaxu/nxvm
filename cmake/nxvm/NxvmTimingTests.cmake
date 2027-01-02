# Repository evidence runners depend on the NXVM manual ledger and tools.
# They are not part of the independently configurable component test package.
set(NXVM_TEST_REPOSITORY_ROOT "${PROJECT_SOURCE_DIR}")
set(NXVM_TEST_ROOT "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware")
set(NXVM_X86_TEST_TARGETS)
if(NOT TARGET cpu-timing-manifest-catalog)
    set(NXVM_CPU_TIMING_MANIFEST_METADATA_CATALOG
        "${CMAKE_BINARY_DIR}/generated/cpu_timing_manifest_metadata_catalog.inc")
    add_custom_command(
        OUTPUT "${NXVM_CPU_TIMING_MANIFEST_METADATA_CATALOG}"
        COMMAND node
            "${NXVM_TEST_REPOSITORY_ROOT}/tools/nxvm/cpu_timing_manifest.js"
            --catalog "${NXVM_CPU_TIMING_MANIFEST_METADATA_CATALOG}"
        DEPENDS "${NXVM_TEST_REPOSITORY_ROOT}/tools/nxvm/cpu_timing_manifest.js"
            "${NXVM_TEST_REPOSITORY_ROOT}/docs/nxvm/etc/cpu-timing/t435-s2-8086-timing-manifest.json"
            "${NXVM_TEST_REPOSITORY_ROOT}/docs/nxvm/etc/cpu-timing/t512-s5-8088-timing-manifest.json"
            "${NXVM_TEST_REPOSITORY_ROOT}/docs/nxvm/etc/cpu-timing/t435-s2-80186-timing-manifest.json"
            "${NXVM_TEST_REPOSITORY_ROOT}/docs/nxvm/etc/cpu-timing/t435-s2-80286-timing-manifest.json"
            "${NXVM_TEST_REPOSITORY_ROOT}/docs/nxvm/etc/cpu-timing/t435-s2-80386-timing-manifest.json"
        VERBATIM)
    add_custom_target(cpu-timing-manifest-catalog
        DEPENDS "${NXVM_CPU_TIMING_MANIFEST_METADATA_CATALOG}")
endif()

foreach(cpu IN ITEMS 8086 8088 80186 80286 80386)
    set(target machine-${cpu}-timing-manifest-runner)
    set(source ${cpu})
    set(libraries x86-core-soft)
    if(cpu STREQUAL "8088")
        set(source 8086)
    elseif(cpu STREQUAL "80286")
        set(libraries ibmpc-hardware-board-base x86-core-soft)
    elseif(cpu STREQUAL "80386")
        set(libraries ibmpc-hardware-board-base-observable x86-core-soft-observable)
    endif()
    add_executable(${target}
        "${NXVM_TEST_ROOT}/board-base/qualification/machine_${source}_timing_manifest_runner.c")
    target_link_libraries(${target} PRIVATE ${libraries})
    add_dependencies(${target} cpu-timing-manifest-catalog)
    target_include_directories(${target} PRIVATE "${CMAKE_BINARY_DIR}/generated")
    lib_test_assertions(${target})
    lib_test_disk_policy(${target})
    if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    list(APPEND NXVM_X86_TEST_TARGETS ${target})
    if(source STREQUAL "8086")
        continue()
    endif()
    owner_test(ibmpc-hardware "unit.${target}" ${target})
    owner_properties("unit.${target}" PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
endforeach()

target_compile_definitions(machine-8088-timing-manifest-runner PRIVATE
    IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_MANIFEST_CONFIG_CPU_PROFILE=X86_CORE_BASE_CPU_PROFILE_8088
    IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_MANIFEST_CONFIG_PROFILE_NAME="8088"
    IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_MANIFEST_CONFIG_KEY_PREFIX="I88-")

# Verify both profiles and their shared ledger from a single pair of runs.
owner_test(ibmpc-hardware unit.core-machine-8086-8088-timing node
    "${NXVM_TEST_REPOSITORY_ROOT}/tools/nxvm/verify_8086_decoder_ledger.js"
    "${NXVM_CPU_TIMING_MANIFEST_METADATA_CATALOG}"
    "$<TARGET_FILE:machine-8086-timing-manifest-runner>"
    "$<TARGET_FILE:machine-8088-timing-manifest-runner>")
owner_properties(unit.core-machine-8086-8088-timing PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 60)
add_custom_target(ibmpc-hardware-timing-tests DEPENDS ${NXVM_X86_TEST_TARGETS})
