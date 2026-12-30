if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(GLOB_RECURSE vm_firmware_sources
    "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/rom/*.[ch]")
foreach(source IN LISTS vm_firmware_sources)
    file(READ "${source}" contents)
    foreach(forbidden "core_machine_profile_binding" "context_memory"
            "context_execution" "core_machine_configuration_memory_borrow")
        string(FIND "${contents}" "${forbidden}" found)
        if(NOT found EQUAL -1)
            message(FATAL_ERROR "Firmware raw binding remains in ${source}: ${forbidden}")
        endif()
    endforeach()
endforeach()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/firmware_interface.h" contract)
foreach(required "x86_core_base_machine_firmware_memory_read"
        "x86_core_base_machine_firmware_memory_write" "x86_core_base_machine_firmware_port_read"
        "x86_core_base_machine_firmware_port_write")
    string(FIND "${contract}" "${required}" found)
    if(found EQUAL -1)
        message(FATAL_ERROR "Firmware capability whitelist is missing ${required}")
    endif()
endforeach()
foreach(forbidden "t_cpu" "x86_core_soft_cpu_registers" "t_ram" "execution_context" "set_cr" "set_mode")
    string(FIND "${contract}" "${forbidden}" found)
    if(NOT found EQUAL -1)
        message(FATAL_ERROR "Firmware capability exposes forbidden ${forbidden}")
    endif()
endforeach()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/firmware_bus.c" firmware_machine)
foreach(required "boundary = x86_core_base_machine_memory_map_rom_count(bus->memory)"
        "x86_core_base_machine_memory_map_rollback_rom(bus->memory, boundary)"
        "lib_memory_set(firmware, 0, sizeof(*firmware))")
    string(FIND "${firmware_machine}" "${required}" found)
    if(found EQUAL -1)
        message(FATAL_ERROR "Firmware bind failure rollback is missing ${required}")
    endif()
endforeach()
string(FIND "${firmware_machine}" "firmware_provider_frozen" found)
if(NOT found EQUAL -1)
    message(FATAL_ERROR "Firmware bind retains write-only frozen state")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/memory_rom.c" rom_mapping)
foreach(required "x86_core_base_machine_memory_map_rollback_rom"
        "lib_release(mapping->allocation)" "x86_core_base_machine_memory_unregister_owner(map, mapping)")
    string(FIND "${rom_mapping}" "${required}" found)
    if(found EQUAL -1)
        message(FATAL_ERROR "Firmware ROM rollback is missing ${required}")
    endif()
endforeach()

message("FIRMWARE-CAPABILITY-STATIC:OK")
