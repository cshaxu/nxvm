#include "lib/types/types_interface.h"

#include "x86-core-soft/machine/machine.h"

lib_bool x86_core_machine_immutable_rom_mapping_contains(
    const x86_core_machine *machine, lib_u32 physical_start, lib_size bytes)
{
    return machine != LIB_NULL &&
        x86_core_memory_map_contains_rom(machine->executor_memory, physical_start, bytes);
}

lib_status x86_core_machine_install_rom(x86_core_machine *machine,
    lib_u32 physical_start, lib_size bytes, x86_core_machine_memory_provider_mode mode,
    const lib_u8 *image, lib_u32 source_start, lib_bool firmware_call)
{
    if (machine == LIB_NULL || bytes == 0u ||
        (mode == X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD && image == LIB_NULL) ||
        bytes > (lib_u64)LIB_UINT32_MAX + 1u - physical_start)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (firmware_call ? !(machine->firmware_operation_active &&
            machine->firmware_context.active && machine->firmware_context.configuring) :
        !x86_core_machine_configuration_is_open(machine))
        return LIB_STATUS_INVALID_STATE;
    return x86_core_memory_map_install_rom(machine->executor_memory, physical_start,
        bytes, mode, image, source_start);
}

lib_status x86_core_machine_register_immutable_rom_mapping(
    x86_core_machine *machine, lib_u32 physical_start,
    const lib_u8 *image, lib_size bytes)
{
    return x86_core_machine_install_rom(machine, physical_start, bytes,
        X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, image, 0u, LIB_FALSE);
}

lib_status x86_core_machine_register_immutable_rom_mapping_alias(
    x86_core_machine *machine, lib_u32 source_start,
    lib_u32 physical_start, lib_size bytes)
{
    return x86_core_machine_install_rom(machine, physical_start, bytes,
        X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL, source_start, LIB_FALSE);
}

lib_status x86_core_machine_register_immutable_rom_mapping_reset_alias(
    x86_core_machine *machine, lib_u32 source_start,
    lib_u32 physical_start, lib_size bytes)
{
    return x86_core_machine_install_rom(machine, physical_start, bytes,
        X86_CORE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY, LIB_NULL, source_start, LIB_FALSE);
}

lib_status x86_core_machine_register_immutable_rom_mapping_reset_window(
    x86_core_machine *machine, lib_u32 source_start,
    lib_u32 physical_start, lib_size bytes)
{
    if (machine == LIB_NULL || bytes == 0u ||
        bytes > (lib_u64)LIB_UINT32_MAX + 1u - source_start ||
        bytes > (lib_u64)LIB_UINT32_MAX + 1u - physical_start) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!x86_core_machine_configuration_is_open(machine)) return LIB_STATUS_INVALID_STATE;
    return x86_core_memory_map_reset_window(machine->executor_memory,
        source_start, physical_start, bytes);
}
