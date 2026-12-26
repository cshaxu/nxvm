function(lib_window_test_fixture target fixture)
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/win32/${fixture}.c")
    target_link_libraries(${target} PRIVATE lib-window)
endfunction()
