# Inspect the linked App without loading it or running guest code.
cmake_minimum_required(VERSION 4.4.1)

# ELF identification, little-endian ET_DYN and target machine.
file(READ "${MODULE}" header LIMIT 20 HEX)
string(SUBSTRING "${header}" 0 14 identification)
string(SUBSTRING "${header}" 32 8 machine)
if(WIDTH EQUAL 8)
    set(expected "7f454c4602010103003e00")
elseif(WIDTH EQUAL 4)
    set(expected "7f454c4601010103000300")
else()
    message(FATAL_ERROR "Unexpected App pointer size: ${WIDTH}")
endif()
if(NOT "${identification}${machine}" STREQUAL expected)
    message(FATAL_ERROR "Invalid App ELF class, type or architecture: ${MODULE}")
endif()

execute_process(COMMAND "${NM}" -D --defined-only --format=posix "${MODULE}"
    COMMAND_ERROR_IS_FATAL ANY OUTPUT_VARIABLE exports OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT exports MATCHES "^nxvm_backend_query T [^\r\n]+$")
    message(FATAL_ERROR "Expected nxvm_backend_query as sole App export: ${MODULE}\n${exports}")
endif()
