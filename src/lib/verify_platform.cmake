# Neutral headers each provider can include directly, beyond Types and
# its own native headers. The component graph still checks every edge.
set(provider_base base/clock_interface.h base/process_interface.h base/sha256_interface.h
    base/text_interface.h base/input.h base/sync.h)
set(provider_storage storage/file.h base/text_interface.h)
set(provider_audio-midi audio/midi/output.h)
set(provider_audio-pcm audio/pcm/stream.h)
set(provider_console-broker console-broker/console_backend.h base/sync_interface.h)

# Headers can expose service declarations transitively. Reject references
# including aliases and address taking. Base provides platform primitives.
set(service_api)
foreach(contract IN LISTS library_headers)
    if(contract MATCHES "^(audio|console|console-broker|storage)/.*_interface[.]h$")
        shared_c_tokens(body "${library_body_${contract}}")
        string(REGEX MATCHALL "(lib_(audio|console|storage)|console_broker)_[a-z0-9_]+[ \t\r\n]*[(]" signatures "${body}")
        foreach(signature IN LISTS signatures)
            string(REGEX MATCH "[a-z_0-9]+" name "${signature}")
            list(APPEND service_api "${name}")
        endforeach()
    endif()
endforeach()
# Focus is a direct platform implementation, with no root-layer operation.
list(REMOVE_ITEM service_api console_broker_request_focus)
list(JOIN service_api "|" service_api)

# Reuse the layout verifier's C tokens and component-relative paths.
function(check_platform_owner path local_source code)
    if(path MATCHES "^audio/pcm/" AND NOT path STREQUAL "audio/pcm/stream.c" AND
       code MATCHES "struct[ \t\r\n]+lib_audio_pcm_stream[ \t\r\n]*[{]")
        shared_reject("PCM stream state belongs to stream.c: ${path}")
    endif()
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
    if(path MATCHES "^console-broker/")
        list(APPEND root_only "cursor_phase|cursor_(column|row)[ \t\r\n]*[<>]")
    elseif(path MATCHES "^audio/midi/")
        list(APPEND root_only "0[xX][fF]8([uU]?[^a-zA-Z0-9_]|$)|failure([^a-zA-Z0-9_]|$)")
    elseif(path MATCHES "^audio/pcm/")
        list(APPEND root_only "gains([^a-zA-Z0-9_]|$)|/[ \t\r\n]*65535")
    endif()
    if(service_api)
        list(APPEND root_only "(${service_api})([^a-zA-Z0-9_]|$)")
    endif()
    list(JOIN root_only "|" policy)
    if(code MATCHES "(^|[^A-Za-z0-9_])(${policy})")
        shared_reject("Service policy in native provider: ${path}: ${CMAKE_MATCH_2}")
    endif()
endfunction()
