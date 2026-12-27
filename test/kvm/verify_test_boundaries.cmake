cmake_minimum_required(VERSION 3.23)

function(kvm_test_check_assertions relative includes source)
    if(relative MATCHES "^(console|window)/")
        set(leaf "${CMAKE_MATCH_1}")
        if(includes MATCHES "\"kvm/base/(window|console)_frame_interface[.]h\"" AND
           NOT includes MATCHES "\"kvm/${leaf}/")
            lib_reject("Frame-only test belongs to KVM Base: ${relative}")
        endif()
        lib_c_tokens(tokens "${source}")
        if(tokens MATCHES "(^|[^A-Za-z0-9_])(lib_window_test_keyboard_translations|pending_high_surrogate|pending_repeat_count)([^A-Za-z0-9_]|$)")
            lib_reject("Native keyboard translation and decoder internals belong to Lib: ${relative}")
        endif()
    endif()
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_test_boundaries.cmake")
