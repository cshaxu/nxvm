include("${CMAKE_CURRENT_LIST_DIR}/../lib/verify_diagnostic.cmake")
set(components product)
set(edges_product emulator/machine emulator/session emulator/product x86-debug/product kvm/types kvm/base lib/types)

function(check_edge owner dependency)
    # PC product embeds the Session contract without linking its implementation.
    if(owner STREQUAL "product" AND ARGV2 STREQUAL "kvm/session/session_interface.h")
        return()
    endif()
    if(NOT dependency STREQUAL "x86-ibmpc/${owner}" AND NOT dependency IN_LIST edges_${owner})
        shared_reject("Forbidden x86-ibmpc edge: ${owner} -> ${dependency}")
    endif()
    if(dependency STREQUAL "kvm/base" AND ARGC GREATER 2 AND
       NOT ARGV2 STREQUAL "kvm/base/hotkey_interface.h")
        shared_reject("Private KVM support in PC product: ${ARGV2}")
    endif()
endfunction()
