include("${CMAKE_CURRENT_LIST_DIR}/verify_fixed_scalars.cmake")

# A transitive include does not establish ownership of the atomic API.
function(check_atomic_dependency path source)
    set(atomic "(^|[^A-Za-z0-9_])(lib_atomic_|LIB_ATOMIC_|LIB_MEMORY_ORDER_|lib_memory_order([^A-Za-z0-9_]|$))")
    if(source MATCHES "${atomic}")
        # Preserve the header name while stripping comments and string literals.
        string(REPLACE "\"lib/types/atomic_interface.h\"" "<lib/types/atomic_interface.h>" code "${source}")
        shared_c_tokens(tokens "${code}")
        if(tokens MATCHES "${atomic}" AND NOT tokens MATCHES "(^|[\r\n])[ \t]*#[ \t]*include[ \t]*<lib/types/atomic_interface[.]h>")
            shared_reject("Atomic consumer must include lib/types/atomic_interface.h: ${path}")
        endif()
    endif()
endfunction()

# Native tests select their platform. Portable product layers cannot.
function(check_shared_vocabulary path source layer)
    check_atomic_dependency("${path}" "${source}")
    check_fixed_scalars("${path}" "${source}")
    shared_c_tokens(tokens "${source}")
    set(raw_crt "NULL|memset|memcpy|memmove|memcmp|memchr|strlen|strcmp|strchr|strtok|calloc|malloc|realloc|free|snprintf")
    set(raw_types
        "BYTE|DWORD|BOOL|LONG|LONGLONG|UINT|WORD|SHORT|WCHAR|SIZE_T|LP[A-Z][A-Z0-9_]*|P(C?RAWINPUTDEVICE|CONSOLE_SCREEN_BUFFER_INFO(EX)?|INPUT_RECORD|UINT|SMALL_RECT)|H(WND|ANDLE|DC|BITMAP|CURSOR|MENU|ICON|BRUSH|FONT|INSTANCE)|WPARAM|LPARAM|LRESULT|FILE")
    set(raw_constants
        "TRUE|FALSE|INFINITE|EOF|WAIT_[A-Z0-9_]+|VK_[A-Z0-9_]+|WM_[A-Z0-9_]+|SC_[A-Z0-9_]+|MAPVK_[A-Z0-9_]+|MEM_(COMMIT|RESERVE|RELEASE|DECOMMIT|FREE|PRIVATE|MAPPED|IMAGE|RESET|RESET_UNDO|TOP_DOWN|WRITE_WATCH|PHYSICAL|LARGE_PAGES)|PAGE_[A-Z0-9_]+|PROT_[A-Z0-9_]+|MAP_[A-Z0-9_]+|_SC_[A-Z0-9_]+|U?INT[0-9]+_C|PTHREAD_[A-Za-z0-9_]+|pthread_[a-z0-9_]+|CRITICAL_SECTION|WINAPI")
    set(raw_calls
        "assert|fopen|fclose|fread|fwrite|fflush|fprintf|printf|remove|sysconf|mmap|mprotect|munmap|Create[A-Z][A-Za-z0-9_]*|Set[A-Z][A-Za-z0-9_]*|Get[A-Z][A-Za-z0-9_]*|WaitFor[A-Z][A-Za-z0-9_]*|CloseHandle|Sleep|ResetEvent|TryEnterCriticalSection|Interlocked[A-Za-z0-9_]*|Virtual[A-Za-z0-9_]*")
    string(APPEND raw_calls "|AllocConsole|FreeConsole|FillConsoleOutputCharacterW|CallWindowProcW|EnumWindows|InitializeCriticalSection|ReleaseSemaphore|TerminateProcess")
    string(APPEND raw_calls "|puts|fputs|putchar|fputc|perror|fseek|ftell|rewind|feof|ferror|sscanf|fscanf|tmpfile|exit|abort|strcpy|strncpy|strncmp|strstr|sprintf|vsnprintf|rename|nanosleep|clock_gettime|Destroy[A-Z][A-Za-z0-9_]*")
    # Tests also reserve the MEM_ prefix. The assembler uses it for addressing modes.
    if(layer STREQUAL "TEST")
        string(APPEND raw_constants "|MEM_[A-Z0-9_]+")
    endif()
    if(tokens MATCHES "(^|[^A-Za-z0-9_])(${raw_crt})([^A-Za-z0-9_]|$)")
        shared_reject("Raw CRT vocabulary bypasses Types: ${path}: ${CMAKE_MATCH_2}")
    endif()
    if(tokens MATCHES "(^|[^A-Za-z0-9_])((U?INT[A-Z0-9_]*|SIZE|PTRDIFF|WCHAR|WINT)_(MAX|MIN))([^A-Za-z0-9_]|$)")
        shared_reject("Raw integer limit bypasses Types: ${path}: ${CMAKE_MATCH_2}")
    endif()
    if(tokens MATCHES "(^|[^A-Za-z0-9_])(${raw_types}|${raw_constants})([^A-Za-z0-9_]|$)")
        shared_reject("Platform implementation bypasses Types: ${path}: ${CMAKE_MATCH_2}")
    endif()
    if(tokens MATCHES "(^|[^A-Za-z0-9_])(${raw_calls})[ \t\r\n]*\\(")
        shared_reject("External function/macro bypasses Types: ${path}: ${CMAKE_MATCH_2}")
    endif()
    if(NOT layer STREQUAL "TEST" AND tokens MATCHES "(^|[^A-Za-z0-9_])(_WIN32|_WIN64|__linux__|Interlocked[A-Za-z]+|WaitForSingleObject|CreateEvent[A-W]?|SetEvent|ResetEvent|CloseHandle)([^A-Za-z0-9_]|$)")
        shared_reject("Platform implementation in ${path}: ${CMAKE_MATCH_2}")
    endif()
endfunction()
