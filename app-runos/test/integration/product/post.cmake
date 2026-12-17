cmake_minimum_required(VERSION 3.23)

if(DEFINED SEND_KEYS)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 6)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E echo q)
    return()
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" -DSEND_KEYS=1 -P "${CMAKE_CURRENT_LIST_FILE}"
    COMMAND "${PROGRAM}"
    OUTPUT_VARIABLE output TIMEOUT 30 COMMAND_ERROR_IS_FATAL ANY)
message(STATUS "${output}")
foreach(marker IN ITEMS "Start SeaVGABIOS" "set VGA mode 3" "SeaBIOS (version 1.16.3"
        "No bootable device." "VGA ROM bytes delivered: 38912" "Stopped")
    string(FIND "${output}" "${marker}" found)
    if(found EQUAL -1)
        message(FATAL_ERROR "Missing ${marker}")
    endif()
endforeach()
