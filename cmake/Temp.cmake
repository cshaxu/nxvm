include_guard(GLOBAL)
set(_policy "${CMAKE_CURRENT_LIST_DIR}/../tools/shared/temp.js")
execute_process(COMMAND node "${_policy}" OUTPUT_VARIABLE NXVM_TEMP
    OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
file(TO_NATIVE_PATH "${NXVM_TEMP}/current" _scratch)
foreach(key TMP TEMP TMPDIR)
    set(ENV{${key}} "${_scratch}")
endforeach()
