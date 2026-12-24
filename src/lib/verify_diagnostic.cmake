include_guard(GLOBAL)

# Normal validation stops here. A probe can collect a rejection in-process.
macro(lib_reject reason)
    if(COMMAND lib_test_capture_diagnostic AND DEFINED shared_expected)
        lib_test_capture_diagnostic("${reason}")
        return()
    endif()
    message(FATAL_ERROR "${reason}")
endmacro()
