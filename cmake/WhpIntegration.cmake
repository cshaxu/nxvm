set(whp_cases layers executor machine management)
if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    list(APPEND whp_cases deadline mapping poll cleanup)
endif()
foreach(probe IN LISTS whp_cases)
    set(target x86-core-whp-test-integration-${probe})
    add_executable(${target} test/integration/whp/${probe}_smoke.c)
    target_link_libraries(${target} PRIVATE x86-core-whp lib-base)
    repository_host_test_options(${target})
    add_dependencies(build-platform-integrations ${target})
    set(case x86-core-whp.integration/${probe})
    owner_test(platform ${case} ${target})
    owner_properties(${case} PROPERTIES LABELS "integration;platform;x86-core-whp"
        TIMEOUT 30 WORKING_DIRECTORY "${REPOSITORY_TEST_WORK}/host/${target}")
endforeach()

if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_link_options(x86-core-whp-test-integration-deadline PRIVATE
        LINKER:--wrap=__imp_QueryPerformanceCounter LINKER:--wrap=__imp_QueryPerformanceFrequency
        LINKER:--wrap=__imp_CreateThreadpoolTimer LINKER:--wrap=__imp_SetThreadpoolTimer
        LINKER:--wrap=__imp_WaitForThreadpoolTimerCallbacks LINKER:--wrap=__imp_CloseThreadpoolTimer
        LINKER:--wrap=WHvRunVirtualProcessor LINKER:--wrap=WHvCancelRunVirtualProcessor
        LINKER:--wrap=WHvDeleteVirtualProcessor)
    target_link_options(x86-core-whp-test-integration-mapping PRIVATE
        LINKER:--wrap=WHvMapGpaRange LINKER:--wrap=WHvUnmapGpaRange)
    target_link_options(x86-core-whp-test-integration-poll PRIVATE
        LINKER:--wrap=x86_core_whp_run_scheduled)
    target_link_options(x86-core-whp-test-integration-cleanup PRIVATE
        LINKER:--wrap=x86_core_base_executor_create LINKER:--wrap=x86_core_base_executor_destroy
        LINKER:--wrap=x86_core_base_executor_capture_state)
endif()
