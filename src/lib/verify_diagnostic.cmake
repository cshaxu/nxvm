include_guard(GLOBAL)

macro(lib_reject reason)
    message(FATAL_ERROR "${reason}")
endmacro()
