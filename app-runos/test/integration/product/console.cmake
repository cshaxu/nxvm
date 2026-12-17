cmake_minimum_required(VERSION 3.23)

if(DEFINED SEND_KEYS)
    foreach(key IN ITEMS p r b r q)
        if(key STREQUAL "p" OR key STREQUAL "q")
            execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 3)
        endif()
        execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "${key}")
    endforeach()
    return()
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" -DSEND_KEYS=1 -P "${CMAKE_CURRENT_LIST_FILE}"
    COMMAND "${PROGRAM}"
    OUTPUT_VARIABLE output TIMEOUT 20 COMMAND_ERROR_IS_FATAL ANY)
message(STATUS "${output}")
string(REGEX MATCHALL "Running|Paused|Reset|Stopped" states "${output}")
if(NOT states STREQUAL "Running;Paused;Running;Reset;Running;Stopped")
    message(FATAL_ERROR "Unexpected control transitions")
endif()
foreach(state IN ITEMS Paused Stopped)
    if(NOT output MATCHES "${state} [^\n]*\nIRQ0=[1-9][0-9]* IRQ8=[1-9][0-9]* CMOS=0700")
        message(FATAL_ERROR "Missing guest interrupt or memory observation at ${state}")
    endif()
endforeach()
