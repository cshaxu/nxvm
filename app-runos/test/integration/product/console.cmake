cmake_minimum_required(VERSION 3.23)

if(DEFINED SEND_KEYS)
    foreach(key IN ITEMS a m p r b r a m q)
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
set(timer "IRQ0=[1-9][0-9]* IRQ8=[1-9][0-9]* CMOS=0700")
set(input "A20=A55A IRQ1=2 IRQ12=3 keys=00001E9E mouse=00080500")
set(speed "Guest [^\n]*Active host [^\n]*Speed [0-9.]+x[^\n]*\nDMA=6655 TC=1")
foreach(state IN ITEMS Paused Stopped)
    if(NOT output MATCHES "${state} [^\n]*\n${timer}\n${input}\n${speed}")
        message(FATAL_ERROR "Missing device or speed observation at ${state}")
    endif()
endforeach()
