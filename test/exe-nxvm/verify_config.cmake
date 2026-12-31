cmake_minimum_required(VERSION 4.4.1)

execute_process(COMMAND "${PROBE}" COMMAND_ERROR_IS_FATAL ANY
    ERROR_VARIABLE diagnostics ECHO_ERROR_VARIABLE)
# Both adjacent and separated duplicate sections must produce diagnostics.
foreach(reason IN ITEMS
        ": duplicate section\nnxvm.ini: [common] : duplicate section"
        "backend=b.dll: duplicate option"
        "unknown=7: unknown option"
        "backend=cwd/extension.dll: expected a DLL filename without a path")
    string(FIND "${diagnostics}" "nxvm.ini: [common] ${reason}" match)
    if(match EQUAL -1)
        message(FATAL_ERROR "Missing configuration diagnostic: ${reason}")
    endif()
endforeach()
