include("${CMAKE_CURRENT_LIST_DIR}/../lib/verify_diagnostic.cmake")
set(components app-utils)
set(edges_app-utils lib/types lib/base lib/storage kvm/types emulator/machine)

function(check_edge owner dependency)
    if(NOT dependency STREQUAL owner AND NOT dependency IN_LIST edges_${owner})
        shared_reject("Forbidden app-utils edge: ${owner} -> ${dependency}")
    endif()
endfunction()
