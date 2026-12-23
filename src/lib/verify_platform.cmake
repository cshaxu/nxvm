# Reuse the layout verifier's C tokens and component-relative paths.
function(check_platform_owner path local_source code)
    if(NOT local_source MATCHES "^(win32|linux)/")
        if(code MATCHES "(^|[^a-zA-Z0-9_])(lib_(win32|linux)_|LIB_(WIN32|LINUX)_|_WIN32|__linux__)")
            shared_reject("Native vocabulary in portable Lib code: ${path}")
        endif()
        return()
    endif()
    if((local_source MATCHES "^win32/" AND code MATCHES "lib_linux_|LIB_LINUX_") OR
       (local_source MATCHES "^linux/" AND code MATCHES "lib_win32_|LIB_WIN32_"))
        shared_reject("Wrong native provider: ${path}")
    endif()

    # Match protocol families even in new platform files and private headers.
    set(root_only
        "KVM_(WINDOW_(CONTENT|CONTROL)|COMPONENT_CONTROL|HOTKEY|CURSOR|EVENT)_"
        "kvm_component_mailboxes_(take_control|take_frame|finish_frame)"
        "kvm_window_(should_capture|keep_capture_on_unfocus)|pending_mouse_d[xy]|cursor_blink_due|viewport_pending"
        "LIB_CONSOLE_EVENT_|lib_console_(deliver_event|set_event_sink)|restore_cooked_request"
        "kvm_console_worker_(start|join)|LIB_STORAGE_MEDIUM_|lib_storage_medium_"
        "lib_audio_midi_output_|audio_midi_short_pack|audio_midi_sysex_validate"
        "AUDIO_PCM_STREAM_CONTROL_|lib_audio_pcm_stream_[a-z_]+[ \t\r\n]*[(]|audio_pcm_stream_platform_set_gain")
    if(path MATCHES "^audio/midi/")
        list(APPEND root_only "0[xX][fF]8([uU]?[^a-zA-Z0-9_]|$)|failure([^a-zA-Z0-9_]|$)")
    elseif(path MATCHES "^audio/pcm/")
        list(APPEND root_only "gains([^a-zA-Z0-9_]|$)|/[ \t\r\n]*65535")
    endif()
    list(JOIN root_only "|" policy)
    if(code MATCHES "(^|[^A-Za-z0-9_])(${policy})")
        shared_reject("Service policy in native provider: ${path}: ${CMAKE_MATCH_2}")
    endif()
endfunction()
