include("${CMAKE_CURRENT_LIST_DIR}/../../../tools/runos/runvid.cmake")
find_program(DUMP objdump REQUIRED)
execute_process(COMMAND "${DUMP}" -p "${out}/runvid.sys"
    OUTPUT_VARIABLE headers COMMAND_ERROR_IS_FATAL ANY)
string(REGEX MATCHALL "DLL Name: [^\r\n]+" imports "${headers}")
if(NOT imports STREQUAL "DLL Name: ntoskrnl.exe;DLL Name: videoprt.sys" OR
   NOT headers MATCHES "MmMapIoSpace" OR NOT headers MATCHES "MmUnmapIoSpace" OR
   NOT headers MATCHES "pei-i386" OR NOT headers MATCHES "NT native" OR
   NOT headers MATCHES "MajorSubsystemVersion[ \t]+5\r?\n" OR
   NOT headers MATCHES "MinorSubsystemVersion[ \t]+0\r?\n")
    message(FATAL_ERROR "Expected a native NT 5.0 i386 image importing ntoskrnl.exe and videoprt.sys")
endif()
