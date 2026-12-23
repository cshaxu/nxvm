include("${CMAKE_CURRENT_LIST_DIR}/verify_fixed_scalars.cmake")

# Optional arguments are source text and the exact paired publisher path.
function(shared_includes file output)
    if(ARGC GREATER_EQUAL 3)
        set(source "${ARGV2}")
    else()
        file(READ "${file}" source)
    endif()
    # Include address-taking and aliases, not only direct calls.
    string(REGEX REPLACE "\\\\\r?\n" "" source "${source}")
    if(source MATCHES "lib_console_write_text_frame|kvm_frame_exchange_publish")
        shared_c_tokens(tokens "${source}")
        if(tokens MATCHES "(^|[^A-Za-z0-9_])lib_console_write_text_frame([^A-Za-z0-9_]|$)" AND
           NOT file MATCHES "^src/lib/(console/console([.]c|_interface[.]h)|kvm-console/worker[.]c)$" AND
           NOT file MATCHES "^test/lib/(console|console-broker)/.+[.]c$")
            shared_reject("Unauthorized Console frame writer: ${file}")
        endif()
        if(tokens MATCHES "(^|[^A-Za-z0-9_])kvm_frame_exchange_publish([^A-Za-z0-9_]|$)" AND
           NOT file MATCHES "^src/lib/(kvm-base/frame_exchange([.]c|_interface[.]h)|kvm-(window|console)/frame_interface[.]h)$" AND
           NOT file STREQUAL ARGV3 AND
           NOT file MATCHES "^test/lib/kvm-base/.+[.]c$")
            shared_reject("Untyped frame publication: ${file}")
        endif()
    endif()
    string(REGEX MATCHALL "(^|[\r\n])[ \t]*#[ \t]*include[^\r\n]*" lines "${source}")
    set(headers)
    foreach(line IN LISTS lines)
        string(STRIP "${line}" line)
        if(NOT line MATCHES "^[ \t]*#[ \t]*include[ \t]*(\"[^\"]+\"|<[^>]+>)")
            shared_reject("Computed include bypasses ownership check: ${file}: ${line}")
        endif()
        list(APPEND headers "${CMAKE_MATCH_1}")
    endforeach()
    string(TOLOWER "${headers}" normalized)
    string(REPLACE "\\" "/" normalized "${normalized}")
    foreach(owner IN ITEMS types base)
        if(normalized MATCHES "lib/${owner}/(linux|win32)/" AND
           NOT file MATCHES "^(src|test)/lib/${owner}/")
            shared_reject("Platform implementation is component-local: ${file} -> ${owner}")
        endif()
    endforeach()
    if(normalized MATCHES "/console/+binding_interface[.]h" AND
       NOT file MATCHES "^(src|test)/lib/(console|console-broker)/.+[.]c$" AND
       NOT file MATCHES "^test/lib/kvm-console/win32/kvm_(shutdown_failure|console_retirement_barrier)_smoke[.]c$")
        shared_reject("Unauthorized Console binding consumer: ${file}")
    endif()
    if(normalized MATCHES "input_adapter_interface[.]h" AND
       NOT file MATCHES "^src/lib/(base/input[.]h|console-broker/win32/backend[.]h|kvm-base/input_interface[.]h|kvm-window/win32/context[.]h)$" AND
       NOT file MATCHES "^test/lib/(base/keyboard_character_interface[.]h|kvm-base/keyboard_layout[.]c)$")
        shared_reject("Unauthorized Base input adapter consumer: ${file}")
    endif()
    set(${output} "${headers}" PARENT_SCOPE)
endfunction()
