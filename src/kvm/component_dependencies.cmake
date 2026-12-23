include("${CMAKE_CURRENT_LIST_DIR}/../lib/verify_diagnostic.cmake")

set(components types base console window session)
set(edges_types lib/types)
set(edges_base lib/types lib/base kvm/types)
set(edges_console lib/types lib/base lib/console kvm/types kvm/base)
set(edges_window lib/types lib/base kvm/types kvm/base)
set(edges_session lib/types lib/console kvm/types kvm/base kvm/window kvm/console)

function(check_edge owner dependency)
    if(NOT owner IN_LIST components OR
       (NOT dependency STREQUAL "kvm/${owner}" AND NOT dependency IN_LIST edges_${owner}))
        shared_reject("Forbidden component edge: ${owner} -> ${dependency}")
    endif()
    if(owner STREQUAL "session" AND dependency STREQUAL "kvm/base" AND ARGC GREATER 2 AND
       NOT ARGV2 MATCHES "^kvm/base/(component|publisher)_interface[.]h$")
        shared_reject("Private KVM Base support in Session: ${ARGV2}")
    endif()
endfunction()

# Consumer grants scoped to KVM verification.
set(shared_console_writer "^src/kvm/console/worker[.]c$")
set(shared_publisher "^src/kvm/base/(publisher[.]c|frame_exchange([.]c|_interface[.]h)|(window|console)_frame_interface[.]h)$")
set(shared_publication_test "^test/kvm/base/.+[.]c$")
set(shared_binding_test "^test/kvm/console/win32/kvm_(shutdown_failure|console_retirement_barrier)_smoke[.]c$")
set(shared_adapter "^src/kvm/base/input_interface[.]h$")
set(shared_adapter_test "^test/kvm/base/keyboard_layout[.]c$")
