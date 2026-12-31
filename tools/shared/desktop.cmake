cmake_minimum_required(VERSION 4.4.1)

# Bootstrap before the selected product graph exists. Never publish this tool.
function(nxvm_private_desktop output)
    set(source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../test/tools/private_desktop.c")
    set(dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../build/.ninja/private-desktop")
    find_program(compiler NAMES gcc REQUIRED NO_CACHE)
    file(SHA256 "${source}" key)
    set(image "${dir}/${key}.exe")
    file(MAKE_DIRECTORY "${dir}")
    file(LOCK "${dir}/compile.lock" GUARD FUNCTION TIMEOUT 30)
    if(NOT EXISTS "${image}")
        execute_process(COMMAND "${compiler}" -std=c11 -Wall -Wextra -Werror
            -municode "${source}" -o "${image}" -luser32 COMMAND_ERROR_IS_FATAL ANY)
    endif()
    file(REAL_PATH "${image}" absolute)
    set(${output} "${absolute}" PARENT_SCOPE)
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    nxvm_private_desktop(image)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "${image}")
endif()
