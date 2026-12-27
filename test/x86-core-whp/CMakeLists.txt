cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-x86-core-whp LANGUAGES C)
    enable_testing()
endif()
if(NOT TARGET x86-core-whp)
    add_subdirectory(../../src/x86-core-whp x86-core-whp)
endif()
include(../register.cmake)
lib_test_register(x86-core-whp integration/layers x86-core-whp lib-base)
lib_test_register(x86-core-whp integration/executor x86-core-whp lib-base)
lib_test_register(x86-core-whp integration/machine x86-core-whp lib-base)
lib_test_register(x86-core-whp integration/management x86-core-whp lib-base)
if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    lib_test_register(x86-core-whp store x86-core-whp lib-base)
    target_link_options(x86-core-whp-test-store PRIVATE
        LINKER:--wrap=WHvGetVirtualProcessorRegisters LINKER:--wrap=WHvSetVirtualProcessorRegisters
        LINKER:--wrap=WHvTranslateGva)
    lib_test_register(x86-core-whp integration/deadline x86-core-whp lib-base)
    target_link_options(x86-core-whp-test-integration-deadline PRIVATE
        LINKER:--wrap=__imp_QueryPerformanceCounter LINKER:--wrap=__imp_QueryPerformanceFrequency
        LINKER:--wrap=__imp_CreateThreadpoolTimer LINKER:--wrap=__imp_SetThreadpoolTimer
        LINKER:--wrap=__imp_WaitForThreadpoolTimerCallbacks LINKER:--wrap=__imp_CloseThreadpoolTimer
        LINKER:--wrap=WHvRunVirtualProcessor LINKER:--wrap=WHvCancelRunVirtualProcessor
        LINKER:--wrap=WHvDeleteVirtualProcessor)
    lib_test_register(x86-core-whp integration/mapping x86-core-whp lib-base)
    target_link_options(x86-core-whp-test-integration-mapping PRIVATE
        LINKER:--wrap=WHvMapGpaRange LINKER:--wrap=WHvUnmapGpaRange)
    lib_test_register(x86-core-whp integration/poll x86-core-whp lib-base)
    target_link_options(x86-core-whp-test-integration-poll PRIVATE
        LINKER:--wrap=x86_core_whp_run_scheduled)
    lib_test_register(x86-core-whp integration/cleanup x86-core-whp lib-base)
    target_link_options(x86-core-whp-test-integration-cleanup PRIVATE
        LINKER:--wrap=x86_core_base_executor_create LINKER:--wrap=x86_core_base_executor_destroy
        LINKER:--wrap=x86_core_base_executor_capture_state)
endif()
shared_register_machine_contract(x86-core-whp x86-core-whp)
shared_register_core_manifests(x86-core-whp)
shared_verify_test_registration(x86-core-whp)
