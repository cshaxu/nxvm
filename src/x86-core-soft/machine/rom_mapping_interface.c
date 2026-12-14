#include "lib/types/types_interface.h"

#include "x86-core-soft/machine/machine.h"

/* Both ordinary and reset route resolution admit the complete span before
 * dispatch. The normal memory entry points also validate the buffers. */
lib_status x86_core_machine_rom_mapping_read(void *owner,
    lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    const x86_core_machine_immutable_rom_mapping *mapping = owner;

    (void)observe_only;
    lib_memory_copy((void *)destination,
        mapping->image + (physical - mapping->physical_start), bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_machine_rom_mapping_write(void *owner,
    lib_u32 physical, lib_uptr source,
    lib_uptr bytes)
{
    (void)owner;
    (void)physical;
    (void)source;
    (void)bytes;
    /* A selected board RAM mapping has already won route selection before this
     * ordinary ROM provider. Otherwise the bus consumes the write. */
    return LIB_STATUS_OK;
}

static lib_status x86_core_machine_rom_mapping_query(void *owner,
    lib_u32 physical, lib_uptr bytes,
    x86_core_machine_memory_access access)
{
    const x86_core_machine_immutable_rom_mapping *mapping =
        (const x86_core_machine_immutable_rom_mapping *)owner;
    lib_size offset;

    if (mapping == LIB_NULL || mapping->image == LIB_NULL ||
        physical < mapping->physical_start) return LIB_STATUS_INTERNAL_ERROR;
    offset = (lib_size)((lib_u64)physical - mapping->physical_start);
    if (offset > mapping->bytes || bytes > mapping->bytes - offset) {
        return LIB_STATUS_INTERNAL_ERROR;
    }
    (void)access;
    return LIB_STATUS_OK;
}

lib_bool x86_core_machine_rom_mapping_proves_read_span(
    const x86_core_machine_memory_device_provider *provider, lib_u32 physical, lib_size bytes)
{
    return !provider->raw_decode && !provider->cpu_only &&
        provider->read_instruction == LIB_NULL &&
        provider->read == x86_core_machine_rom_mapping_read &&
        provider->query == x86_core_machine_rom_mapping_query &&
        x86_core_machine_rom_mapping_query(provider->owner, physical, bytes,
            X86_CORE_MACHINE_MEMORY_ACCESS_READ) == LIB_STATUS_OK;
}

static const x86_core_machine_memory_device_callbacks rom_callbacks = {
    x86_core_machine_rom_mapping_read, x86_core_machine_rom_mapping_write,
    x86_core_machine_rom_mapping_query
};

static lib_u8 *x86_core_machine_rom_source(const x86_core_machine *machine,
    lib_u32 physical, lib_size bytes)
{
    for (lib_size index = 0u; index < machine->immutable_rom_mapping_count; ++index) {
        const x86_core_machine_immutable_rom_mapping *mapping =
            &machine->immutable_rom_mappings[index];

        if (physical < mapping->physical_start) continue;
        lib_size offset = physical - mapping->physical_start;
        if (offset <= mapping->bytes && bytes <= mapping->bytes - offset)
            return mapping->image + offset;
    }
    return LIB_NULL;
}

lib_bool x86_core_machine_immutable_rom_mapping_contains(
    const x86_core_machine *machine, lib_u32 physical_start, lib_size bytes)
{
    return machine != LIB_NULL && bytes != 0u &&
        x86_core_machine_rom_source(machine, physical_start, bytes) != LIB_NULL;
}

lib_status x86_core_machine_install_rom(x86_core_machine *machine,
    lib_u32 physical_start, lib_size bytes, x86_core_machine_memory_provider_mode mode,
    const lib_u8 *image, lib_u32 source_start, lib_bool firmware_call)
{
    const x86_core_machine_memory_device_route route = {
        physical_start, bytes, rom_callbacks, mode, LIB_NULL
    };
    const lib_bool copy = mode == X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD;
    x86_core_machine_immutable_rom_mapping *mapping;
    lib_u8 *data;
    lib_status status;

    if (machine == LIB_NULL || (copy && image == LIB_NULL) || bytes == 0u ||
        bytes > (lib_u64)LIB_UINT32_MAX + 1u - physical_start)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (firmware_call ? !(machine->firmware_operation_active &&
            machine->firmware_context.active && machine->firmware_context.configuring) :
        !x86_core_machine_configuration_is_open(machine))
        return LIB_STATUS_INVALID_STATE;
    if (machine->immutable_rom_mapping_count >=
        X86_CORE_MACHINE_IMMUTABLE_ROM_MAPPING_CAPACITY) return LIB_STATUS_NO_MEMORY;

    if (copy) {
        data = lib_allocate_zero(1u, bytes);
        if (data == LIB_NULL) return LIB_STATUS_NO_MEMORY;
        lib_memory_copy(data, image, bytes);
    } else {
        data = x86_core_machine_rom_source(machine, source_start, bytes);
        if (data == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    }
    mapping = &machine->immutable_rom_mappings[machine->immutable_rom_mapping_count];
    *mapping = (x86_core_machine_immutable_rom_mapping){physical_start, bytes, data, copy};
    status = x86_core_machine_install_memory_device_routes(machine, &route, 1u,
        LIB_NULL, LIB_NULL, mapping);
    if (status != LIB_STATUS_OK) {
        if (copy) lib_release(data);
        lib_memory_set(mapping, 0, sizeof(*mapping));
        return status;
    }
    ++machine->immutable_rom_mapping_count;
    return LIB_STATUS_OK;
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

void x86_core_machine_rollback_immutable_rom_mappings(x86_core_machine *machine,
    lib_size mapping_count)
{
    lib_size mapping_index;

    if (machine == LIB_NULL || mapping_count > machine->immutable_rom_mapping_count) {
        return;
    }
    for (mapping_index = machine->immutable_rom_mapping_count;
            mapping_index > mapping_count; --mapping_index) {
        x86_core_machine_immutable_rom_mapping *mapping =
            &machine->immutable_rom_mappings[mapping_index - 1u];

        (void)x86_core_machine_remove_memory_device_routes(machine, mapping);
        if (mapping->owns_image) lib_release(mapping->image);
        lib_memory_set(mapping, 0, sizeof(*mapping));
    }
    machine->immutable_rom_mapping_count = mapping_count;
}

lib_status x86_core_machine_register_immutable_rom_mapping_reset_window(
    x86_core_machine *machine, lib_u32 source_start,
    lib_u32 physical_start, lib_size bytes)
{
    lib_size boundary;
    lib_u64 window_end;
    lib_status status = LIB_STATUS_INVALID_ARGUMENT;

    if (machine == LIB_NULL || bytes == 0u ||
        bytes > (lib_u64)LIB_UINT32_MAX + 1u - source_start ||
        bytes > (lib_u64)LIB_UINT32_MAX + 1u - physical_start) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!x86_core_machine_configuration_is_open(machine)) return LIB_STATUS_INVALID_STATE;
    boundary = machine->immutable_rom_mapping_count;
    window_end = (lib_u64)source_start + bytes;
    for (lib_size index = 0u; index < boundary; ++index) {
        const x86_core_machine_immutable_rom_mapping *mapping =
            &machine->immutable_rom_mappings[index];
        lib_u64 end = (lib_u64)mapping->physical_start + mapping->bytes;
        lib_u32 start;

        if (end <= source_start || mapping->physical_start >= window_end) continue;
        start = mapping->physical_start < source_start ? source_start :
            mapping->physical_start;
        if (end > window_end) end = window_end;
        status = x86_core_machine_register_immutable_rom_mapping_reset_alias(machine,
            start, physical_start + (start - source_start), (lib_size)(end - start));
        if (status != LIB_STATUS_OK) {
            x86_core_machine_rollback_immutable_rom_mappings(machine, boundary);
            return status;
        }
    }
    return status;
}
