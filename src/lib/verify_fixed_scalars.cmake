include("${CMAKE_CURRENT_LIST_DIR}/verify_diagnostic.cmake")

function(shared_c_tokens out source)
    # Match literals and comments together so a quoted // cannot hide code.
    set(replacement " ")
    if(ARGV2 STREQUAL "KEEP_LITERALS")
        set(replacement "\\1 ")
    endif()
    string(REGEX REPLACE "(\"([^\"\\\\]|\\\\.)*\"|'([^'\\\\]|\\\\.)*')|//[^\n]*|/\\*([^*]|\\*+[^*/])*\\*+/"
        "${replacement}" result "${source}")
    set(${out} "${result}" PARENT_SCOPE)
endfunction()

# Called by the shared C/H scanners. Only the Lib caller can exempt scalar_interface.h.
function(check_fixed_scalars path tokens)
    set(raw "(^|[^A-Za-z0-9_])(size_t|u?int([0-9]+|_least[0-9]+|_fast[0-9]+|ptr|max)_t)([^A-Za-z0-9_]|$)")
    if(tokens MATCHES "${raw}")
        shared_reject("Raw scalar ${CMAKE_MATCH_2} outside lib/types/scalar_interface.h in ${path}")
    endif()
endfunction()
