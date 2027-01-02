include_guard(GLOBAL)

# MinGW also binds wide opens through its import pointer. Some units link
# production Storage without using its writer. Trap only actual calls.
if(MINGW)
    lib_test_probe(lib-test-types-win32-disk types/win32/disk.c)
    set_property(TARGET lib-test-types-win32-disk PROPERTY SHARED_TEST_INPUTS lib-test-types-win32-disk)
    lib_test_check_inputs(lib-test-types-win32-disk REGISTER)
endif()

function(lib_test_disk_policy target)
    if(MINGW OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
        set(blocked tmpfile remove rename unlink mkstemp fopen freopen)
        if(MINGW)
            set(import "__imp_")
            set(prefix "")
            if(CMAKE_SIZEOF_VOID_P EQUAL 4)
                set(prefix "_")
                set(import "_imp__")
            endif()
            target_link_libraries(${target} PRIVATE lib-test-types-win32-disk)
            target_link_options(${target} PRIVATE
                "-Wl,--defsym=__imp_${prefix}_wfopen=${prefix}lib_types_win32_test_disk_open"
                "-Wl,--defsym=__imp_${prefix}_fdopen=${prefix}lib_types_win32_test_disk_descriptor"
                "-Wl,--wrap=_wfopen" "-Wl,--wrap=_fdopen")
            list(APPEND blocked _wremove _wrename _unlink _wunlink _open _wopen)
        endif()
        foreach(symbol IN LISTS blocked)
            target_link_options(${target} PRIVATE "-Wl,--wrap=${symbol}")
            if(MINGW)
                target_link_options(${target} PRIVATE "-Wl,--wrap=${import}${symbol}")
            endif()
        endforeach()
    endif()
endfunction()
