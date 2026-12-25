# Repository evidence runners depend on the NXVM manual ledger and tools.
# They are not part of the independently configurable component test package.
set(NXVM_TEST_REPOSITORY_ROOT "${PROJECT_SOURCE_DIR}")
set(NXVM_TEST_ROOT "${PROJECT_SOURCE_DIR}/test/nxvm-hardware")
set(NXVM_X86_TEST_TARGETS)
if(REPOSITORY_PRODUCTS_ONLY)
    # Node is only invoked by unselected timing test targets.
    set(PROJECT_NODE_EXECUTABLE node)
else()
    find_program(PROJECT_NODE_EXECUTABLE NAMES node REQUIRED)
endif()
if(NOT TARGET cpu-timing-manifest-catalog)
    set(NXVM_CPU_TIMING_MANIFEST_METADATA_CATALOG
        "${CMAKE_BINARY_DIR}/generated/cpu_timing_manifest_metadata_catalog.inc")
    add_custom_command(
        OUTPUT "${NXVM_CPU_TIMING_MANIFEST_METADATA_CATALOG}"
        COMMAND "${PROJECT_NODE_EXECUTABLE}"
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

file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated/test-results")
add_executable(machine-8086-timing-manifest-runner
    ${NXVM_TEST_ROOT}/board-base/qualification/machine_8086_timing_manifest_runner.c)
target_link_libraries(machine-8086-timing-manifest-runner PRIVATE x86-core-machine)
target_compile_definitions(machine-8086-timing-manifest-runner PRIVATE
    PROJECT_TEST_8086_RESULTS_PATH="${CMAKE_BINARY_DIR}/generated/test-results/8086-timing-results.json"
    PROJECT_TEST_8086_DECODER_INVENTORY_PATH="${CMAKE_BINARY_DIR}/generated/test-results/8086-decoder-inventory.json")
add_dependencies(machine-8086-timing-manifest-runner cpu-timing-manifest-catalog)
target_include_directories(machine-8086-timing-manifest-runner PRIVATE "${CMAKE_BINARY_DIR}/generated")

add_executable(machine-8088-timing-manifest-runner
    ${NXVM_TEST_ROOT}/board-base/qualification/machine_8086_timing_manifest_runner.c)
target_link_libraries(machine-8088-timing-manifest-runner PRIVATE x86-core-machine)
target_compile_definitions(machine-8088-timing-manifest-runner PRIVATE
    NXVM_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_MANIFEST_CONFIG_CPU_PROFILE=X86_CORE_BASE_CPU_PROFILE_8088
    NXVM_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_MANIFEST_CONFIG_PROFILE_NAME="8088"
    NXVM_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_MANIFEST_CONFIG_KEY_PREFIX="I88-"
    NXVM_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_MANIFEST_CONFIG_RESULTS_PATH="${CMAKE_BINARY_DIR}/generated/test-results/8088-timing-results.json"
    NXVM_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_MANIFEST_CONFIG_DECODER_INVENTORY_PATH="${CMAKE_BINARY_DIR}/generated/test-results/8088-decoder-inventory.json")
add_dependencies(machine-8088-timing-manifest-runner cpu-timing-manifest-catalog)
target_include_directories(machine-8088-timing-manifest-runner PRIVATE "${CMAKE_BINARY_DIR}/generated")

add_executable(machine-80186-timing-manifest-runner
    ${NXVM_TEST_ROOT}/board-base/qualification/machine_80186_timing_manifest_runner.c)
target_link_libraries(machine-80186-timing-manifest-runner PRIVATE x86-core-machine)
target_compile_definitions(machine-80186-timing-manifest-runner PRIVATE
    PROJECT_TEST_80186_RESULTS_PATH="${CMAKE_BINARY_DIR}/generated/test-results/80186-timing-results.json")
add_dependencies(machine-80186-timing-manifest-runner cpu-timing-manifest-catalog)
target_include_directories(machine-80186-timing-manifest-runner PRIVATE "${CMAKE_BINARY_DIR}/generated")

add_executable(machine-80286-timing-manifest-runner
    ${NXVM_TEST_ROOT}/board-base/qualification/machine_80286_timing_manifest_runner.c)
target_link_libraries(machine-80286-timing-manifest-runner PRIVATE nxvm-hardware-board-base x86-core-machine)
target_compile_definitions(machine-80286-timing-manifest-runner PRIVATE
    PROJECT_TEST_80286_RESULTS_PATH="${CMAKE_BINARY_DIR}/generated/test-results/80286-timing-results.json")
add_dependencies(machine-80286-timing-manifest-runner cpu-timing-manifest-catalog)
target_include_directories(machine-80286-timing-manifest-runner PRIVATE "${CMAKE_BINARY_DIR}/generated")

add_executable(machine-80386-timing-manifest-runner
    ${NXVM_TEST_ROOT}/board-base/qualification/machine_80386_timing_manifest_runner.c)
target_link_libraries(machine-80386-timing-manifest-runner PRIVATE nxvm-hardware-board-base-observable x86-core-machine-observable)
target_compile_definitions(machine-80386-timing-manifest-runner PRIVATE
    PROJECT_TEST_80386_RESULTS_PATH="${CMAKE_BINARY_DIR}/generated/test-results/80386-timing-results.json")
add_dependencies(machine-80386-timing-manifest-runner cpu-timing-manifest-catalog)
target_include_directories(machine-80386-timing-manifest-runner PRIVATE "${CMAKE_BINARY_DIR}/generated")


foreach(target IN ITEMS
    machine-8086-timing-manifest-runner
    machine-8088-timing-manifest-runner
    machine-80186-timing-manifest-runner
    machine-80286-timing-manifest-runner
    machine-80386-timing-manifest-runner)
    if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    list(APPEND NXVM_X86_TEST_TARGETS ${target})
endforeach()

foreach(target IN ITEMS
    machine-8086-timing-manifest-runner
    machine-8088-timing-manifest-runner
    machine-80186-timing-manifest-runner
    machine-80286-timing-manifest-runner
    machine-80386-timing-manifest-runner)
    owner_test(nxvm-hardware "unit.${target}" ${target})
    owner_properties("unit.${target}" PROPERTIES
        LABELS "unit;nxvm-hardware" TIMEOUT 30
        WORKING_DIRECTORY "${NXVM_TEST_REPOSITORY_ROOT}")
endforeach()


set(results_verifier "${NXVM_TEST_REPOSITORY_ROOT}/tools/nxvm/verify_cpu_timing_results.js")
set(results_directory "${CMAKE_BINARY_DIR}/generated/test-results")
owner_test(nxvm-hardware unit.core-machine-8086-timing-results "${PROJECT_NODE_EXECUTABLE}" "${results_verifier}" 8086
        "${NXVM_CPU_TIMING_MANIFEST_METADATA_CATALOG}" "${results_directory}/8086-timing-results.json")
owner_properties(unit.core-machine-8086-timing-results PROPERTIES
    DEPENDS "unit.machine-8086-timing-manifest-runner" LABELS "unit;nxvm-hardware" TIMEOUT 30)
owner_test(nxvm-hardware unit.core-machine-8088-timing-results "${PROJECT_NODE_EXECUTABLE}" "${results_verifier}" 8088
        "${NXVM_CPU_TIMING_MANIFEST_METADATA_CATALOG}" "${results_directory}/8088-timing-results.json"
        "${results_directory}/8086-timing-results.json")
owner_properties(unit.core-machine-8088-timing-results PROPERTIES
    DEPENDS "unit.machine-8086-timing-manifest-runner;unit.machine-8088-timing-manifest-runner"
    LABELS "unit;nxvm-hardware" TIMEOUT 30)
owner_test(nxvm-hardware unit.core-machine-8086-decoder-ledger "${PROJECT_NODE_EXECUTABLE}"
        "${NXVM_TEST_REPOSITORY_ROOT}/tools/nxvm/verify_8086_decoder_ledger.js"
        "${NXVM_CPU_TIMING_MANIFEST_METADATA_CATALOG}" "${results_directory}/8086-timing-results.json")
owner_properties(unit.core-machine-8086-decoder-ledger PROPERTIES
    DEPENDS "unit.machine-8086-timing-manifest-runner" LABELS "unit;nxvm-hardware" TIMEOUT 30)


# Repository-owned qualification build entry.

foreach(target IN LISTS NXVM_X86_TEST_TARGETS)
    if(MSVC)
        target_compile_options(${target} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${target} PRIVATE -UNDEBUG)
    endif()
endforeach()
add_custom_target(nxvm-hardware-timing-tests DEPENDS ${NXVM_X86_TEST_TARGETS})
