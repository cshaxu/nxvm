# Optional host transport. SLIRP_ROOT is an installed MSYS2 mingw64 prefix.
cmake_minimum_required(VERSION 3.24)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Temp.cmake")
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
if(NOT WIN32 OR NOT EXISTS "${SLIRP_ROOT}/include/slirp/libslirp.h")
    message(FATAL_ERROR "Select a Windows x64 libslirp 4.9 prefix with -DSLIRP_ROOT=...")
endif()
find_program(cc NAMES x86_64-w64-mingw32-gcc gcc REQUIRED)
set(work "${NXVM_TEMP}/current/runos/network")
set(output "${root}/assets/runos/network")
file(MAKE_DIRECTORY "${work}" "${output}")
execute_process(COMMAND "${cc}" -std=c17 -O2 -Wall -Wextra -Werror -shared
    "${root}/src/dll-runos/network/nat.c" "-I${root}/src" "-I${SLIRP_ROOT}/include"
    "${SLIRP_ROOT}/lib/libslirp.dll.a" -lws2_32 -o runos-nat.dll
    WORKING_DIRECTORY "${work}" COMMAND_ERROR_IS_FATAL ANY)
foreach(name libslirp-0 libglib-2.0-0 libintl-8 libiconv-2 libpcre2-8-0)
    file(COPY_FILE "${SLIRP_ROOT}/bin/${name}.dll" "${output}/${name}.dll" ONLY_IF_DIFFERENT)
endforeach()
file(COPY_FILE "${work}/runos-nat.dll" "${output}/runos-nat.dll" ONLY_IF_DIFFERENT)
file(REMOVE "${work}/runos-nat.dll")
