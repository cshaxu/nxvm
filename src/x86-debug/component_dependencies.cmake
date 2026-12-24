include("${CMAKE_CURRENT_LIST_DIR}/../lib/verify_diagnostic.cmake")
set(components product xasm32)

set(edges_xasm32 lib/types)
set(edges_product emulator/machine x86-debug/xasm32 lib/storage lib/types)

function(x86_debug_check_edge owner dependency)
    if(owner STREQUAL "product" AND dependency STREQUAL "lib/base" AND
       ARGV3 STREQUAL "test" AND ARGV4 STREQUAL "product/machine_smoke.c" AND
       ARGV2 STREQUAL "lib/base/sync_interface.h")
        return()
    endif()
    if(NOT dependency STREQUAL "x86-debug/${owner}" AND NOT dependency IN_LIST edges_${owner})
        lib_reject("Forbidden x86-debug edge: ${owner} -> ${dependency}")
    endif()
endfunction()
