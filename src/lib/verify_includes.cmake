include("${CMAKE_CURRENT_LIST_DIR}/verify_fixed_scalars.cmake")

# Optional source text, then output names for tokens and literal-preserving text.
function(lib_includes file output)
    if(ARGC GREATER_EQUAL 3)
        set(source "${ARGV2}")
    else()
        file(READ "${file}" source)
    endif()
    # Include address-taking and aliases, not only direct calls.
    string(REGEX REPLACE "\\\\\r?\n" "" source "${source}")
    if(ARGC GREATER 3 OR source MATCHES "lib_console_write_text_frame|_base_frame_exchange_publish" OR
       (DEFINED shared_publish_symbol AND source MATCHES "${shared_publish_symbol}"))
        lib_c_tokens(tokens "${source}")
        if(ARGC GREATER 3)
            set(${ARGV3} "${tokens}" PARENT_SCOPE)
        endif()
        if(tokens MATCHES "(^|[^A-Za-z0-9_])lib_console_write_text_frame([^A-Za-z0-9_]|$)" AND
           NOT file MATCHES "^src/lib/console/console([.]c|_interface[.]h)$" AND
           (NOT DEFINED shared_console_writer OR NOT file MATCHES "${shared_console_writer}") AND
           NOT file MATCHES "^test/lib/(console|console-broker)/.+[.]c$")
            lib_reject("Unauthorized Console frame writer: ${file}")
        endif()
        if(NOT DEFINED shared_publish_symbol AND tokens MATCHES "_base_frame_exchange_publish([^A-Za-z0-9_]|$)")
            lib_reject("Untyped frame publication: ${file}")
        endif()
        if(DEFINED shared_publish_symbol AND
           tokens MATCHES "(^|[^A-Za-z0-9_])${shared_publish_symbol}([^A-Za-z0-9_]|$)" AND
           (NOT DEFINED shared_publisher OR NOT file MATCHES "${shared_publisher}") AND
           (NOT DEFINED shared_publication_test OR NOT file MATCHES "${shared_publication_test}"))
            lib_reject("Untyped frame publication: ${file}")
        endif()
    endif()
    if(source MATCHES "/[*/]")
        lib_c_tokens(source "${source}" KEEP_LITERALS)
    endif()
    if(ARGC GREATER 4)
        set(${ARGV4} "${source}" PARENT_SCOPE)
    endif()
    string(REGEX MATCHALL "(^|[\r\n])[ \t]*#[ \t]*include[^\r\n]*" lines "${source}")
    set(headers)
    foreach(line IN LISTS lines)
        string(STRIP "${line}" line)
        if(NOT line MATCHES "^[ \t]*#[ \t]*include[ \t]*(\"[^\"]+\"|<[^>]+>)")
            lib_reject("Computed include bypasses ownership check: ${file}: ${line}")
        endif()
        list(APPEND headers "${CMAKE_MATCH_1}")
    endforeach()
    string(TOLOWER "${headers}" normalized)
    string(REPLACE "\\" "/" normalized "${normalized}")
    foreach(owner IN ITEMS types base)
        if(normalized MATCHES "lib/${owner}/(linux|win32)/" AND
           NOT file MATCHES "^(src|test)/lib/${owner}/")
            lib_reject("Platform implementation is component-local: ${file} -> ${owner}")
        endif()
    endforeach()
    if(normalized MATCHES "/console/+backend_interface[.]h" AND
       NOT file MATCHES "^(src|test)/lib/(console|console-broker)/")
        lib_reject("Unauthorized Console backend consumer: ${file}")
    endif()
    if(normalized MATCHES "/console/+binding_interface[.]h" AND
       NOT file MATCHES "^(src|test)/lib/(console|console-broker)/.+[.]c$" AND
       (NOT DEFINED shared_binding_test OR NOT file MATCHES "${shared_binding_test}"))
        lib_reject("Unauthorized Console binding consumer: ${file}")
    endif()
    if(normalized MATCHES "input_adapter_interface[.]h" AND
       NOT file MATCHES "^src/lib/(base/input|window/window_interface)[.]h$" AND
       (NOT DEFINED shared_adapter OR NOT file MATCHES "${shared_adapter}"))
        lib_reject("Unauthorized Base input adapter consumer: ${file}")
    endif()
    set(${output} "${headers}" PARENT_SCOPE)
endfunction()
