if(CMAKE_SCRIPT_MODE_FILE AND DEFINED ROM_CHECK)
    execute_process(COMMAND "${ROM_CHECK}" --check-rom OUTPUT_VARIABLE output
        COMMAND_ERROR_IS_FATAL ANY)
    if(NOT output STREQUAL "runos: ROM signature 534F524E and HLT verified twice\n")
        message(FATAL_ERROR "Unexpected ROM result: ${output}")
    endif()
    return()
endif()

if(CMAKE_SCRIPT_MODE_FILE)
    execute_process(COMMAND "${SOFT_CHECK}" --check-machine RESULT_VARIABLE status)
    if(NOT status STREQUAL "2")
        message(FATAL_ERROR "Expected unsupported native execution (2), got ${status}")
    endif()
    return()
endif()

add_test(NAME runos.governance
    COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_LIST_DIR}/../tools/check.cmake")
set_tests_properties(runos.governance PROPERTIES LABELS "runos;governance" TIMEOUT 60)

if(TARGET runos)
    add_executable(runos-soft-check $<TARGET_OBJECTS:runos-object>)
    x86_core_select_machine(runos-soft-check x86-core-machine)
    target_link_libraries(runos-soft-check PRIVATE x86-core-machine-api)
    # Keep provider symbols inspectable when the native test aggregate is absent.
    if(repository_core_ipo)
        target_link_options(runos-soft-check PRIVATE "$<$<CONFIG:Release>:-fno-lto>")
    endif()
    shared_register_machine_link_check(x86-core-whp runos)
    shared_register_machine_link_check(x86-core-soft runos-soft-check)

    add_test(NAME runos.machine COMMAND runos --check-machine)
    add_test(NAME runos.soft COMMAND "${CMAKE_COMMAND}"
        "-DSOFT_CHECK=$<TARGET_FILE:runos-soft-check>" -P "${CMAKE_CURRENT_LIST_FILE}")
    add_test(NAME runos.rom COMMAND "${CMAKE_COMMAND}"
        "-DROM_CHECK=$<TARGET_FILE:runos>" -P "${CMAKE_CURRENT_LIST_FILE}")
    set_tests_properties(runos.machine runos.soft runos.rom PROPERTIES LABELS "runos;integration" TIMEOUT 60)
    if(TARGET build-unit-tests)
        # Keep root test-only link flags off the production binary.
        add_custom_target(runos-check-binaries DEPENDS runos runos-soft-check)
        add_dependencies(build-unit-tests runos-check-binaries)
        add_dependencies(build-integration-tests runos runos-soft-check)
    endif()
endif()
