include("${CMAKE_CURRENT_LIST_DIR}/verify_diagnostic.cmake")

# The common native groups must ship together, including on single-host builds.
function(verify_native_types root)
    foreach(platform IN ITEMS linux win32)
        file(GLOB headers RELATIVE "${root}" "${root}/${platform}/*.h")
        foreach(group IN ITEMS scalar clock file memory process sync)
            set(header "${platform}/${group}_interface.h")
            if(NOT header IN_LIST headers)
                shared_reject("Missing paired Types header: ${header}")
            endif()
        endforeach()
    endforeach()
endfunction()
