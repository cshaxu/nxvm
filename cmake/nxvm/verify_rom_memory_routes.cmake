if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/rom_mapping_interface.c" entry)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/memory_rom.c" rom)
string(APPEND rom "\n${entry}")
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/memory_interface.c" core)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/memory_routes.c" routes)
string(APPEND core "\n${routes}")

string(REGEX MATCHALL "x86_core_memory_map_install\\(map, &route, 1u"
    registrations "${rom}")
list(LENGTH registrations registration_count)
if(NOT registration_count EQUAL 1)
    message(FATAL_ERROR "ROM image and alias must share one Core route registration")
endif()

foreach(required "X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD"
    "X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY"
    "X86_CORE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY"
    "x86_core_machine_memory_unregister_owner(map, mapping)")
    string(FIND "${rom}" "${required}" position)
    if(position LESS 0)
        message(FATAL_ERROR "ROM Core memory route is missing ${required}")
    endif()
endforeach()

foreach(forbidden "connect.device_providers" "connect.device_provider_count"
    "x86_core_machine_memory_register_device_provider("
    "x86_core_machine_memory_register_overlay_device_provider("
    "x86_core_machine_memory_register_raw_overlay_device_provider(")
    string(FIND "${rom}" "${forbidden}" position)
    if(NOT position LESS 0)
        message(FATAL_ERROR "ROM retains a direct provider-table path: ${forbidden}")
    endif()
endforeach()

string(FIND "${core}" "lib_status core_machine_register_memory_device(" position)
if(NOT position LESS 0)
    message(FATAL_ERROR "Legacy direct memory registration wrapper remains")
endif()

string(FIND "${core}" "X86_CORE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY" position)
if(position LESS 0)
    message(FATAL_ERROR "Core reset-overlay route mode is missing")
endif()

message("ROM-MEMORY-ROUTES:OK")
