cmake_minimum_required(VERSION 3.23)

function(x86_core_soft_test_host_arithmetic cpu_source)
    string(REPLACE "(lib_u32)X86_CORE_SOFT_CPU_STATE.data.dx" "widened_dx" shift_source "${cpu_source}")
    if(shift_source MATCHES "X86_CORE_SOFT_CPU_STATE\\.data\\.dx[ \t]*<<"
        OR cpu_source MATCHES "MASK_U64\\(1[ \t]*<<"
        OR cpu_source MATCHES "MASK_U64\\(\\(lib_i32\\)[^\r\n]*\\*"
        OR cpu_source MATCHES "_m_(read|write)_ref"
        OR cpu_source MATCHES "MASK_U(8|16|32)\\(\\(lib_i(8|16|32)\\)[^\r\n]*>>")
        set(problem "CPU pre-widening shift, signed mask/SAR or duplicate reference owner" PARENT_SCOPE)
        return()
    endif()
    set(problem "" PARENT_SCOPE)
endfunction()

if(DEFINED X86_ROOT OR CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    file(READ "${X86_ROOT}/cpu/cpu_instructions.c" cpu_source)
    x86_core_soft_test_host_arithmetic("${cpu_source}")
    if(problem)
        message(FATAL_ERROR "${problem}")
    endif()
    message(STATUS "CPU host arithmetic boundary: OK")
endif()
