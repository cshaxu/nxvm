include("${CMAKE_CURRENT_LIST_DIR}/../lib/verify_diagnostic.cmake")
set(components machine snapshot session control product)
set(edges_machine lib/base kvm/types lib/types)
set(edges_snapshot emulator/machine lib/storage)
set(edges_session emulator/machine emulator/control kvm/session lib/base lib/console lib/console-broker kvm/base kvm/types lib/types)
set(edges_control lib/console lib/console-broker lib/types)
set(edges_product emulator/machine emulator/session lib/base lib/types kvm/base)

function(emulator_check_edge owner dependency)
    if(owner STREQUAL "machine" AND ARGV2 STREQUAL "lib/storage/mode_interface.h")
        return()
    endif()
    if(ARGV2 MATCHES "^lib/types/os_")
        lib_reject("Native Types require a platform consumer: ${ARGV2}")
    endif()
    if(ARGV3 STREQUAL "test" AND owner STREQUAL "snapshot" AND
       ARGV2 MATCHES "^lib/types/(test|file)_interface[.]h$")
        return()
    endif()
    if(ARGV3 STREQUAL "test" AND ARGV4 STREQUAL "session/presentation_smoke.c" AND
       ARGV2 MATCHES "^kvm/(window/window|console/console)_interface[.]h$")
        return()
    endif()
    if(NOT dependency STREQUAL "emulator/${owner}" AND NOT dependency IN_LIST edges_${owner})
        lib_reject("Forbidden Emulator edge: ${owner} -> ${dependency}")
    endif()
    if(dependency STREQUAL "kvm/base" AND ARGC GREATER 2 AND
       NOT ARGV2 STREQUAL "kvm/base/publisher_interface.h" AND
       NOT (ARGV3 STREQUAL "test" AND ARGV4 MATCHES "^product/machine_(fixture|smoke)[.]c$" AND
            ARGV2 STREQUAL "kvm/base/window_frame_interface.h"))
        lib_reject("Private KVM support in Emulator: ${ARGV2}")
    endif()
endfunction()
