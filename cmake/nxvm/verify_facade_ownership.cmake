if(NOT DEFINED PROJECT_SOURCE_DIR OR NOT IS_DIRECTORY "${PROJECT_SOURCE_DIR}/src")
    message(FATAL_ERROR "PROJECT_SOURCE_DIR must contain src")
endif()
file(GLOB_RECURSE source_files LIST_DIRECTORIES FALSE "${PROJECT_SOURCE_DIR}/src/*.c")
set(patterns
    "core_machine_keyboard_(bind|apply_host_state|receive_key_press|get_modifier)[ \t\r\n]*\\("
    "core_machine_display_(bind|notify_mode_changed|bind_snapshot_provider|capture_snapshot)[ \t\r\n]*\\("
    "core_product_debug_(bind_target|get_target)[ \t\r\n]*\\("
    "core_product_wait_bind[ \t\r\n]*\\("
    "vm_platform_keyboard_bind[ \t\r\n]*\\("
    "vm_platform_execution_bind[ \t\r\n]*\\("
    "platform\\.flagMode([^A-Za-z0-9_]|$)"
    "(hOut|w32aHWnd)([^A-Za-z0-9_]|$)"
    "core_platform_display_(initialize|publish|capture)[ \t\r\n]*\\("
    "win32KeyboardBindStateSink[ \t\r\n]*\\("
    "core_machine_block_(bind_provider|get_geometry|read|write)[ \t\r\n]*\\("
)
set(failures "")
foreach(source IN LISTS source_files)
    file(READ "${source}" contents)
    file(RELATIVE_PATH relative "${PROJECT_SOURCE_DIR}" "${source}")
    foreach(pattern IN LISTS patterns)
        if(contents MATCHES "(^|[^A-Za-z0-9_])${pattern}")
            string(APPEND failures "\n${relative}: ${pattern}")
        endif()
    endforeach()
endforeach()
if(failures)
    message(FATAL_ERROR "Unexpected legacy facade call sites:${failures}")
endif()
message(STATUS "FACADE-OWNERSHIP:OK")
