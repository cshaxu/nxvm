cmake_minimum_required(VERSION 3.23)
file(STRINGS "${X86_ROOT}/cpu/cpu_instructions.c" cpu_lines)
set(owner "")
foreach(line IN LISTS cpu_lines)
    if(line MATCHES "^static [a-zA-Z0-9_]+ ([a-zA-Z0-9_]+)\\(")
        set(owner "${CMAKE_MATCH_1}")
    endif()
    if(line MATCHES "mrm\\.offset \\+=" AND
       NOT owner STREQUAL "x86_core_soft_cpu_m_read_pair" AND NOT owner STREQUAL "x86_core_soft_cpu_d_bit_rmimm")
        message(FATAL_ERROR "Composite operand offset bypass in ${owner}")
    endif()
    if(line MATCHES "lower = rsreg->limit \\+" OR
       line MATCHES "!X86_CORE_SOFT_CPU_IS_PROTECTED && rsreg->sregtype == X86_CORE_SOFT_CPU_SREG_DATA" OR
       line MATCHES "roverds, \\(X86_CORE_SOFT_CPU_STATE\\.data\\.bx \\+")
        message(FATAL_ERROR "Unbounded segment/word-address expression")
    endif()
endforeach()
message(STATUS "CPU address/span owner boundary: OK")
