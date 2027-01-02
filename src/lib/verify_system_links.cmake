include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/verify_diagnostic.cmake")

# Both Base archives belong to the same component in source and target graphs.
macro(lib_link_owners items)
    list(TRANSFORM ${items} REPLACE "^lib-base-core$" "lib-base")
endmacro()

# Only production providers bind their own system libraries. Test targets
# receive the matching platform dependencies through those static libraries.
function(lib_check_native_link owner dependency)
    string(TOLOWER "${dependency}" name)
    if((name STREQUAL "user32" AND owner MATCHES "^(base|window|console)$") OR
       (name MATCHES "^(gdi32|imm32)$" AND owner STREQUAL "window") OR
       (name STREQUAL "ole32" AND owner STREQUAL "audio-pcm") OR
       (name STREQUAL "winmm" AND owner STREQUAL "audio-midi") OR
       (name MATCHES "^(threads::threads|bcrypt|dl)$" AND owner STREQUAL "base"))
        return()
    endif()
    lib_reject("Unadmitted link: ${owner} -> ${dependency}")
endfunction()

function(lib_reject_native_links owner links)
    string(TOLOWER "${links}" text)
    if(text MATCHES "(^|[^a-z0-9_])(-l|lib)?(bcrypt|user32|gdi32|imm32|kernel32|winmm|ole32|oleaut32|advapi32|shell32|comdlg32|comctl32|ws2_32|ntdll|msimg32|opengl32|dwmapi|uxtheme|dl|pthread|threads::threads|x11|asound|wayland-client)([^a-z0-9_]|$)")
        lib_reject("Direct platform library in portable build: ${owner} -> ${CMAKE_MATCH_3}")
    endif()
endfunction()
