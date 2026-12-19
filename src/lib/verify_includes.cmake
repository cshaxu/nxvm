include("${CMAKE_CURRENT_LIST_DIR}/verify_diagnostic.cmake")

# The caller checks ownership. Retain the delimiters for platform header rules.
function(shared_includes file output)
    file(STRINGS "${file}" lines REGEX "^[ \t]*#[ \t]*include([^A-Za-z0-9_]|$)")
    set(headers)
    foreach(line IN LISTS lines)
        if(NOT line MATCHES "^[ \t]*#[ \t]*include[ \t]*(\"[^\"]+\"|<[^>]+>)")
            shared_reject("Computed include bypasses ownership check: ${file}: ${line}")
        endif()
        list(APPEND headers "${CMAKE_MATCH_1}")
    endforeach()
    set(${output} "${headers}" PARENT_SCOPE)
endfunction()
