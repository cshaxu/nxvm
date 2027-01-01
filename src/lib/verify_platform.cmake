# Neutral headers each provider can include directly, beyond Types and
# its own native headers. The component graph still checks every edge.
set(provider_base base/clock_interface.h base/process_interface.h base/sha256_interface.h
    base/text_interface.h base/input.h base/sync.h)
set(provider_storage storage/file.h base/text_interface.h)
set(provider_audio-midi audio/midi/output.h)
set(provider_audio-pcm audio/pcm/stream.h)
set(provider_console console/backend_interface.h console/input.h console/console_interface.h base/sync_interface.h)
set(provider_window window/window_interface.h base/sync_interface.h base/input_adapter_interface.h)

# Headers can expose service declarations transitively. Reject references
# including aliases and address taking. Base provides platform primitives.
function(lib_collect_service_api)
    set(service_api)
    foreach(contract IN LISTS library_headers)
        if(contract MATCHES "^(audio|console|console-broker|ini|storage)/.*_interface[.]h$")
            lib_c_tokens(body "${library_body_${contract}}")
            string(REGEX MATCHALL "[a-zA-Z_][a-zA-Z0-9_]*[ \t\r\n]*[(]" signatures "${body}")
            foreach(signature IN LISTS signatures)
                string(REGEX MATCH "^[a-zA-Z0-9_]+" name "${signature}")
                list(APPEND service_api "${name}")
            endforeach()
        endif()
    endforeach()
    # Focus is a direct platform implementation, with no root-layer operation.
    list(FILTER service_api INCLUDE REGEX "^lib_(audio|console|ini|storage)_")
    list(REMOVE_ITEM service_api lib_console_request_focus lib_console_bound)
    list(FILTER service_api EXCLUDE REGEX "^lib_console_backend_")
    list(JOIN service_api "|" service_api)
    set(service_api "${service_api}" PARENT_SCOPE)
endfunction()

# Reuse the layout verifier's C tokens and component-relative paths.
function(lib_check_platform_owner path local_source code)
    if(path MATCHES "^audio/pcm/" AND NOT path STREQUAL "audio/pcm/stream.c" AND
       code MATCHES "(^|[^A-Za-z0-9_])struct[ \t\r\n]+lib_audio_pcm_stream[ \t\r\n]*[{]")
        lib_reject("PCM stream state belongs to stream.c: ${path}")
    endif()
    if(NOT local_source MATCHES "^(win32|linux)/")
        if(code MATCHES "(^|[^a-zA-Z0-9_])(lib_(win32|linux)_|LIB_(WIN32|LINUX)_|(_WIN32|__linux__)([^A-Za-z0-9_]|$))")
            lib_reject("Native vocabulary in portable Lib code: ${path}")
        endif()
        return()
    endif()
    if((local_source MATCHES "^win32/" AND code MATCHES "(^|[^A-Za-z0-9_])(lib_linux_|LIB_LINUX_)") OR
       (local_source MATCHES "^linux/" AND code MATCHES "(^|[^A-Za-z0-9_])(lib_win32_|LIB_WIN32_)"))
        lib_reject("Wrong native provider: ${path}")
    endif()

    # Match protocol families even in new platform files and private headers.
    set(root_only
        "LIB_CONSOLE_EVENT_|(lib_console_(deliver_event|set_event_sink)|restore_cooked_request)([^A-Za-z0-9_]|$)"
        "LIB_STORAGE_MEDIUM_|lib_storage_medium_"
        "lib_audio_midi_output_|(lib_audio_midi_short_pack|lib_audio_midi_sysex_validate)([^A-Za-z0-9_]|$)"
        "LIB_AUDIO_PCM_STREAM_CONTROL_|lib_audio_pcm_stream_[a-z_]+[ \t\r\n]*[(]|lib_audio_pcm_platform_stream_set_gain([^A-Za-z0-9_]|$)")
    if(path MATCHES "^window/")
        list(APPEND root_only "(mode|motion|frozen|fullscreen|frame|layout|scale_source|scale_pixels|keyboard_normalizer|cursor_blink_visible|mouse_buttons|mouse_delivery_posted)([^a-zA-Z0-9_]|$)")
    elseif(path MATCHES "^console/")
        list(APPEND root_only "cursor_phase([^A-Za-z0-9_]|$)|cursor_(column|row)[ \t\r\n]*[<>]")
    elseif(path MATCHES "^audio/midi/")
        list(APPEND root_only "0[xX][fF]8([uU]?[^a-zA-Z0-9_]|$)|failure([^a-zA-Z0-9_]|$)")
    elseif(path MATCHES "^audio/pcm/")
        list(APPEND root_only "gains([^a-zA-Z0-9_]|$)|/[ \t\r\n]*65535")
    endif()
    if(LIB_PROVIDER_EXCLUSIONS)
        list(APPEND root_only "${LIB_PROVIDER_EXCLUSIONS}")
    endif()
    if(service_api)
        list(APPEND root_only "(${service_api})([^a-zA-Z0-9_]|$)")
    endif()
    list(JOIN root_only "|" policy)
    if(code MATCHES "(^|[^A-Za-z0-9_])(${policy})")
        lib_reject("Service policy in native provider: ${path}: ${CMAKE_MATCH_2}")
    endif()
endfunction()
