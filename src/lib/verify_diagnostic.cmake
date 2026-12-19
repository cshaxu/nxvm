include_guard(GLOBAL)

# Normal validation stops here. A probe can collect a rejection in-process.
macro(shared_reject reason)
    if(COMMAND shared_capture_diagnostic AND DEFINED shared_expected)
        shared_capture_diagnostic("${reason}")
        return()
    endif()
    message(FATAL_ERROR "${reason}")
endmacro()
