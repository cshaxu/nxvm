add_test(NAME repository.line-endings
    COMMAND "${CMAKE_COMMAND}" -DREPOSITORY_ROOT=${CMAKE_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_line_endings.cmake")
set_tests_properties(repository.line-endings PROPERTIES LABELS "checks;repository" TIMEOUT 60)

add_test(NAME repository.automation
    COMMAND "${CMAKE_COMMAND}" "-DREPOSITORY_ROOT=${CMAKE_SOURCE_DIR}"
        "-DGRAPH=${CMAKE_BINARY_DIR}" "-DGENERATOR=${CMAKE_GENERATOR}"
        "-DNINJA=${CMAKE_MAKE_PROGRAM}" -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_automation.cmake")
set_tests_properties(repository.automation PROPERTIES LABELS "checks;repository" TIMEOUT 60)

find_program(REPOSITORY_TEST_NODE NAMES node REQUIRED)
add_test(NAME repository.component-headers
    COMMAND "${REPOSITORY_TEST_NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/component_headers.js"
        "${CMAKE_BINARY_DIR}")
set_tests_properties(repository.component-headers PROPERTIES
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" LABELS "checks;repository" TIMEOUT 60)

add_test(NAME repository.decoder-80186-ledger
    COMMAND "${REPOSITORY_TEST_NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/decoder_80186_ledger.js")
set_tests_properties(repository.decoder-80186-ledger PROPERTIES LABELS "checks;repository" TIMEOUT 30)
add_test(NAME repository.decoder-protected-ledger
    COMMAND "${REPOSITORY_TEST_NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/decoder_protected_ledger.js")
set_tests_properties(repository.decoder-protected-ledger PROPERTIES LABELS "checks;repository" TIMEOUT 30)
add_test(NAME repository.cpu-timing-manifest
    COMMAND "${REPOSITORY_TEST_NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/cpu_timing_manifest.js"
        "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(repository.cpu-timing-manifest PROPERTIES LABELS "checks;repository" TIMEOUT 30)
if(REPOSITORY_BUILD_MYOB300)
    owner_test(myob300 repository.myob300-desktop-data "${REPOSITORY_TEST_NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/myob300_desktop_data.js")
    owner_properties(repository.myob300-desktop-data PROPERTIES LABELS "checks;repository" TIMEOUT 30)
endif()

if(WIN32)
    add_test(NAME repository.build-cleanup
        COMMAND "${REPOSITORY_TEST_NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/build_cleanup.js")
    set_tests_properties(repository.build-cleanup PROPERTIES LABELS "checks;repository" TIMEOUT 60)
endif()
add_test(NAME repository.build-environment
    COMMAND "${CMAKE_COMMAND}" "-DREPOSITORY_ROOT=${CMAKE_SOURCE_DIR}"
        "-DCOMPILER=${CMAKE_C_COMPILER}" "-DCOMPILER_ID=${CMAKE_C_COMPILER_ID}"
        "-DARCHITECTURE=${PROJECT_ARTIFACT_ARCHITECTURE}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/build_environment.cmake")
set_tests_properties(repository.build-environment PROPERTIES LABELS "checks;repository" TIMEOUT 180)

if(WIN32 AND PROJECT_ARTIFACT_ARCHITECTURE STREQUAL "x64" AND CMAKE_GENERATOR STREQUAL "Ninja")
    add_test(NAME repository.machine-provider-conflict
        COMMAND "${CMAKE_COMMAND}" "-DROOT=${CMAKE_SOURCE_DIR}"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/provider-conflict"
            "-DCC=${CMAKE_C_COMPILER}" "-DNINJA=${CMAKE_MAKE_PROGRAM}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/machine_provider.cmake")
    set_tests_properties(repository.machine-provider-conflict PROPERTIES
        LABELS "checks;repository" TIMEOUT 90)
endif()

if(WIN32)
    add_test(NAME repository.product-publication
        COMMAND "${CMAKE_COMMAND}" -DREPOSITORY_ROOT=${CMAKE_SOURCE_DIR}
            -DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
            -DINPUT=$<TARGET_FILE:lib-test-base-win32-keyboard-decode>
            -DARCHITECTURE=${PROJECT_ARTIFACT_ARCHITECTURE}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/publish_product.cmake")
    set_tests_properties(repository.product-publication PROPERTIES
        LABELS "checks;repository" TIMEOUT 60)
endif()

option(REPOSITORY_ENABLE_HEADLESS_RUN_TESTS "Run verified headless-run process-tree behavior test" OFF)
if(WIN32 AND REPOSITORY_ENABLE_HEADLESS_RUN_TESTS)
    include("${CMAKE_SOURCE_DIR}/tools/shared/headless_run.cmake")
    nxvm_headless_run_path(NXVM_HEADLESS_RUN_EXECUTABLE)
    add_test(NAME repository.headless-run-behavior
        COMMAND "${REPOSITORY_TEST_NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/headless_run_behavior.js"
            "${NXVM_HEADLESS_RUN_EXECUTABLE}" "${CMAKE_CURRENT_BINARY_DIR}")
    set_tests_properties(repository.headless-run-behavior PROPERTIES
        LABELS "checks;repository" TIMEOUT 45)
endif()

add_test(NAME repository.shared-boundaries COMMAND "${CMAKE_COMMAND}"
    "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/shared-boundaries"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/shared_boundaries.cmake")
set_tests_properties(repository.shared-boundaries PROPERTIES LABELS "checks;repository" TIMEOUT 90)

if(WIN32)
    foreach(gate IN ITEMS coverage publication handoff impact application owners)
        add_test(NAME repository.${gate} COMMAND "${REPOSITORY_TEST_NODE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/${gate}.js")
        set_tests_properties(repository.${gate} PROPERTIES LABELS "checks;repository" TIMEOUT 90)
    endforeach()
endif()
