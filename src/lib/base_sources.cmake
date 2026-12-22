include("${CMAKE_CURRENT_LIST_DIR}/verify_diagnostic.cmake")

# Both hosts ship the same five providers. Only the selected ones are compiled.
function(base_sources root platform output)
    set(providers clock.c input.c process.c sha256.c sync.c)
    foreach(host IN ITEMS linux win32)
        file(GLOB actual RELATIVE "${root}/${host}" "${root}/${host}/*.c")
        if(NOT actual STREQUAL providers)
            shared_reject("Base provider mismatch for ${host}: ${actual}")
        endif()
    endforeach()
    list(TRANSFORM providers PREPEND "base/${platform}/")
    set(${output} ${providers} PARENT_SCOPE)
endfunction()
