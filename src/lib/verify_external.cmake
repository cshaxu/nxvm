# Independent families: catch unwrapped vocabulary too. This is a finite
# source gate, not a C parser; new external families still require review.
set(external_families "(U?INT[A-Z0-9_]*|SIZE|PTRDIFF|WCHAR|WINT)_(MAX|MIN)|INT[0-9]+_C|UINT[0-9]+_C|pthread_[A-Za-z0-9_]+|PTHREAD_[A-Za-z0-9_]+|CLOCK_[A-Za-z0-9_]+|VK_[A-Za-z0-9_]+|WM_[A-Za-z0-9_]+|WAIT_[A-Za-z0-9_]+|ERROR_[A-Za-z0-9_]+|LP[A-Z][A-Z0-9_]*|H(WND|ANDLE|DC|ICON|CURSOR|BRUSH|FONT|INSTANCE)|GetStdHandle|Cancel(IoEx|SynchronousIo)|CoTaskMemFree|IAudio[A-Za-z0-9_]+|AUDCLNT_[A-Z0-9_]+|DWORD|WORD|BOOL|UINT|LRESULT|WPARAM|LPARAM")
set(external_calls "strcpy|strncpy|strncmp|strstr|printf|fprintf|vsnprintf|fopen|fclose|fread|fwrite|fflush|fseek|ftell|ferror|feof|remove|rename|nanosleep|clock_gettime|open|close|read|write|lseek|fcntl|fsync|poll|select|Set[A-Z][A-Za-z0-9_]*|Get[A-Z][A-Za-z0-9_]*|Create[A-Z][A-Za-z0-9_]*|Destroy[A-Z][A-Za-z0-9_]*|WaitFor[A-Z][A-Za-z0-9_]*")

function(lib_check_external path body external_pattern)
    lib_check_types_aliases("${path}" "${body}" "${external_pattern}")
    # Native platform aliases are owned by Lib Types.
    string(REGEX MATCHALL "[A-Za-z0-9_]+_WIN32_[A-Za-z0-9_]+" aliases "${body}")
    foreach(alias IN LISTS aliases)
        if(NOT alias MATCHES "^LIB_")
            lib_reject("Foreign Win32 alias in ${path}: ${alias}")
        endif()
    endforeach()
    if(body MATCHES "(^|[^A-Za-z0-9_])(${external_families})([^A-Za-z0-9_]|$)" OR
       body MATCHES "(^|[^A-Za-z0-9_])(${external_calls})[ \t\r\n]*\\(")
        lib_reject("Unwrapped external vocabulary in ${path}: ${CMAKE_MATCH_2}")
    endif()
endfunction()
