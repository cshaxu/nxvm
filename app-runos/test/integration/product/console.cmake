cmake_minimum_required(VERSION 3.23)

set(directory "${CMAKE_CURRENT_BINARY_DIR}/console-instance")
file(MAKE_DIRECTORY "${directory}")
file(WRITE "${directory}/commands.txt" "p\nr\nb\nr\nq\n")
execute_process(COMMAND "${PROGRAM}" INPUT_FILE "${directory}/commands.txt"
    OUTPUT_VARIABLE output TIMEOUT 20 COMMAND_ERROR_IS_FATAL ANY)
string(REGEX MATCHALL "Running|Paused|Reset|Stopped" states "${output}")
if(NOT states STREQUAL "Running;Paused;Running;Reset;Running;Stopped" OR
   NOT output MATCHES "Paused EIP=0000000A CS=FF00 halted=1" OR
   NOT output MATCHES "Stopped EIP=0000000A CS=FF00 halted=1")
    message(FATAL_ERROR "Unexpected console transcript:\n${output}")
endif()

file(REMOVE "${directory}/commands.txt")
