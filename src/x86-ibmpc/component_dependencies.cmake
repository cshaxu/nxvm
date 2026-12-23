include("${CMAKE_CURRENT_LIST_DIR}/../lib/verify_diagnostic.cmake")
set(components product)
set(edges_product emulator/machine emulator/session emulator/ui emulator/product x86-debug/product lib/kvm-types lib/kvm-base lib/types)

function(check_edge owner dependency)
    if(NOT dependency STREQUAL "x86-ibmpc/${owner}" AND NOT dependency IN_LIST edges_${owner})
        shared_reject("Forbidden x86-ibmpc edge: ${owner} -> ${dependency}")
    endif()
endfunction()
