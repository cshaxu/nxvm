#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/memory.h"

/* Both ordinary and reset route resolution admit the complete span before
 * dispatch. The normal memory entry points also validate the buffers. */
lib_status x86_core_base_machine_rom_mapping_read(void *owner,
    lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    const x86_core_base_machine_immutable_rom_mapping *mapping = owner;

    (void)observe_only;
    lib_memory_copy((void *)destination,
        mapping->image + (physical - mapping->physical_start), bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_base_machine_rom_mapping_write(void *owner,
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

static lib_status x86_core_base_machine_rom_mapping_query(void *owner,
    lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    const x86_core_base_machine_immutable_rom_mapping *mapping =
        (const x86_core_base_machine_immutable_rom_mapping *)owner;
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

lib_bool x86_core_base_machine_rom_mapping_proves_read_span(
    const x86_core_base_machine_memory_device_provider *provider, lib_u32 physical, lib_size bytes)
{
    return !provider->cpu_only &&
        provider->read_instruction == LIB_NULL &&
        provider->read == x86_core_base_machine_rom_mapping_read &&
        provider->query == x86_core_base_machine_rom_mapping_query &&
        x86_core_base_machine_rom_mapping_query(provider->owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) == LIB_STATUS_OK;
}

static const x86_core_base_machine_memory_device_callbacks x86_core_base_machine_rom_callbacks = {
    x86_core_base_machine_rom_mapping_read, x86_core_base_machine_rom_mapping_write,
    x86_core_base_machine_rom_mapping_query
};

static lib_u8 *x86_core_base_machine_rom_source(const x86_core_base_machine_memory_map *map,
    lib_u32 physical, lib_size bytes)
{
    for (lib_size index = 0u; index < map->immutable_rom_mapping_count; ++index) {
        const x86_core_base_machine_immutable_rom_mapping *mapping =
            &map->immutable_rom_mappings[index];

        if (physical < mapping->physical_start) continue;
        lib_size offset = physical - mapping->physical_start;
        if (offset <= mapping->bytes && bytes <= mapping->bytes - offset)
            return mapping->image + offset;
    }
    return LIB_NULL;
}

lib_bool x86_core_base_machine_memory_map_contains_rom(
    const x86_core_base_machine_memory_map *map, lib_u32 physical_start, lib_size bytes)
{
    return map != LIB_NULL && bytes != 0u &&
        x86_core_base_machine_rom_source(map, physical_start, bytes) != LIB_NULL;
}

lib_status x86_core_base_machine_memory_map_install_rom(x86_core_base_machine_memory_map *map,
    lib_u32 physical_start, lib_size bytes, x86_core_base_machine_memory_provider_mode mode,
    const lib_u8 *image, lib_u32 source_start)
{
    const x86_core_base_machine_memory_device_route route = {
        physical_start, bytes, x86_core_base_machine_rom_callbacks, mode, LIB_NULL
    };
    const lib_bool copy = mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD;
    x86_core_base_machine_immutable_rom_mapping *mapping;
    lib_u8 *data;
    void *allocation = LIB_NULL;
    lib_status status;

    if (map == LIB_NULL || (copy && image == LIB_NULL) || bytes == 0u ||
        (!copy && mode != X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY &&
            mode != X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY) ||
        bytes > (lib_u64)LIB_UINT32_MAX + 1u - physical_start)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (map->immutable_rom_mapping_count >=
        X86_CORE_BASE_MACHINE_IMMUTABLE_ROM_MAPPING_CAPACITY) return LIB_STATUS_NO_MEMORY;

    if (copy) {
        data = x86_core_base_machine_memory_allocate_pages(bytes, &allocation);
        if (data == LIB_NULL) return LIB_STATUS_NO_MEMORY;
        lib_memory_copy(data, image, bytes);
    } else {
        data = x86_core_base_machine_rom_source(map, source_start, bytes);
        if (data == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    }
    mapping = &map->immutable_rom_mappings[map->immutable_rom_mapping_count];
    *mapping = (x86_core_base_machine_immutable_rom_mapping){physical_start, bytes, data, allocation};
    status = x86_core_base_machine_memory_map_install(map, &route, 1u,
        LIB_NULL, LIB_NULL, mapping);
    if (status != LIB_STATUS_OK) {
        lib_release(allocation);
        lib_memory_set(mapping, 0, sizeof(*mapping));
        return status;
    }
    ++map->immutable_rom_mapping_count;
    return LIB_STATUS_OK;
}

void x86_core_base_machine_memory_map_rollback_rom(x86_core_base_machine_memory_map *map,
    lib_size mapping_count)
{
    lib_size mapping_index;

    if (map == LIB_NULL || mapping_count > map->immutable_rom_mapping_count) {
        return;
    }
    for (mapping_index = map->immutable_rom_mapping_count;
            mapping_index > mapping_count; --mapping_index) {
        x86_core_base_machine_immutable_rom_mapping *mapping =
            &map->immutable_rom_mappings[mapping_index - 1u];

        x86_core_base_machine_memory_unregister_owner(map, mapping);
        lib_release(mapping->allocation);
        lib_memory_set(mapping, 0, sizeof(*mapping));
    }
    map->immutable_rom_mapping_count = mapping_count;
}

lib_status x86_core_base_machine_memory_map_reset_window(
    x86_core_base_machine_memory_map *map, lib_u32 source_start,
    lib_u32 physical_start, lib_size bytes)
{
    lib_size boundary;
    lib_u64 window_end;
    lib_status status = LIB_STATUS_INVALID_ARGUMENT;

    if (map == LIB_NULL || bytes == 0u ||
        bytes > (lib_u64)LIB_UINT32_MAX + 1u - source_start ||
        bytes > (lib_u64)LIB_UINT32_MAX + 1u - physical_start) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    boundary = map->immutable_rom_mapping_count;
    window_end = (lib_u64)source_start + bytes;
    for (lib_size index = 0u; index < boundary; ++index) {
        const x86_core_base_machine_immutable_rom_mapping *mapping =
            &map->immutable_rom_mappings[index];
        lib_u64 end = (lib_u64)mapping->physical_start + mapping->bytes;
        lib_u32 start;

        if (end <= source_start || mapping->physical_start >= window_end) continue;
        start = mapping->physical_start < source_start ? source_start :
            mapping->physical_start;
        if (end > window_end) end = window_end;
        status = x86_core_base_machine_memory_map_install_rom(map,
            physical_start + (start - source_start), (lib_size)(end - start),
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY, LIB_NULL, start);
        if (status != LIB_STATUS_OK) {
            x86_core_base_machine_memory_map_rollback_rom(map, boundary);
            return status;
        }
    }
    return status;
}
