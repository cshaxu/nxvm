include("${CMAKE_CURRENT_LIST_DIR}/verify_fixed_scalars.cmake")

# The caller selects the policies. A component grants exceptions only
# inside its own dependency check, never in a shared policy file.
list(APPEND lib_restricted_symbols lib_console_write_text_frame)
set(lib_symbol_owner_lib_console_write_text_frame
    "^src/lib/console/console([.]c|_interface[.]h)$|^test/lib/(console|console-broker)/.+[.]c$")
string(REPLACE "|" ";" lib_symbol_policies "${LIB_SYMBOL_POLICIES}")
foreach(policy IN LISTS lib_symbol_policies)
    include("${policy}")
endforeach()
list(REMOVE_DUPLICATES lib_restricted_symbols)

# Optional source text, then output names for tokens and literal-preserving text.
function(lib_includes file output)
    if(ARGC GREATER_EQUAL 3)
        set(source "${ARGV2}")
    else()
        file(READ "${file}" source)
    endif()
    # Include address-taking and aliases, not only direct calls.
    string(REGEX REPLACE "\\\\\r?\n" "" source "${source}")
    list(JOIN lib_restricted_symbols "|" restricted)
    if(ARGC GREATER 3 OR source MATCHES "${restricted}")
        lib_c_tokens(tokens "${source}")
        if(ARGC GREATER 3)
            set(${ARGV3} "${tokens}" PARENT_SCOPE)
        endif()
        foreach(symbol IN LISTS lib_restricted_symbols)
            if(tokens MATCHES "(^|[^A-Za-z0-9_])${symbol}([^A-Za-z0-9_]|$)" AND
               (NOT DEFINED lib_symbol_owner_${symbol} OR NOT file MATCHES "${lib_symbol_owner_${symbol}}") AND
               (NOT DEFINED lib_symbol_grant_${symbol} OR NOT file MATCHES "${lib_symbol_grant_${symbol}}"))
                lib_reject("Unauthorized symbol ${symbol}: ${file}")
            endif()
        endforeach()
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
