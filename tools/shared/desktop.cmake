cmake_minimum_required(VERSION 4.4.1)
include("${CMAKE_CURRENT_LIST_DIR}/../test-launcher/bootstrap.cmake")

function(nxvm_private_desktop output)
    test_launcher(image "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../build/.ninja/private-desktop")
    set(${output} "${image}" PARENT_SCOPE)
endfunction()

function(nxvm_private_console_command output target)
    get_property(image GLOBAL PROPERTY nxvm_console_launcher)
    if(NOT image)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../test-launcher/launcher.c"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../test-launcher/private_console_interface.h")
        nxvm_private_desktop(image)
        set_property(GLOBAL PROPERTY nxvm_console_launcher "${image}")
    endif()
    set(mode --private-console)
    if(ARGC GREATER 2)
        set(mode "${ARGV2}")
    endif()
    set(${output} "${image}" "$<TARGET_FILE:${target}>" "${mode}" PARENT_SCOPE)
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    if(WORKSPACE_USAGE)
        test_launcher_build(image "${CMAKE_CURRENT_LIST_DIR}/../../build/.ninja/workspace-usage"
            "${CMAKE_CURRENT_LIST_DIR}/../../test/tools/workspace_usage.c")
    else()
        nxvm_private_desktop(image)
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "${image}")
endif()
