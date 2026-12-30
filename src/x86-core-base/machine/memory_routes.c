#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/memory.h"

static lib_status x86_core_base_machine_memory_reserve_device_provider(x86_core_base_machine_memory_map *ram)
{
    x86_core_base_machine_memory_device_provider *providers;
    lib_uptr capacity;

    if (ram == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (ram->connect.device_provider_count < ram->connect.device_provider_capacity) {
        return LIB_STATUS_OK;
    }
    if (ram->connect.device_provider_capacity >= X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT) {
        return LIB_STATUS_NO_MEMORY;
    }
    capacity = ram->connect.device_provider_capacity == 0u ?
        X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY :
        ram->connect.device_provider_capacity * 2u;
    if (capacity > X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT) {
        capacity = X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT;
    }
    providers = (x86_core_base_machine_memory_device_provider *)lib_allocate_zero(capacity,
        sizeof(*providers));
    if (providers == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (ram->connect.device_provider_count != 0u) {
        lib_memory_copy(providers, ram->connect.device_providers,
            ram->connect.device_provider_count * sizeof(*providers));
    }
    lib_release(ram->connect.device_providers);
    ram->connect.device_providers = providers;
    ram->connect.device_provider_capacity = capacity;
    return LIB_STATUS_OK;
}

static lib_status x86_core_base_machine_memory_register_device_route(x86_core_base_machine_memory_map *ram,
    const x86_core_base_machine_memory_device_route *route, void *owner)
{
    lib_status status;
    lib_u64 end;

    if (route->bytes == 0u ||
        route->callbacks.read == LIB_NULL || route->callbacks.write == LIB_NULL ||
        route->callbacks.query == LIB_NULL || ram->connect.mappings_frozen ||
        (lib_u32)route->mode > X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_TRACKED_RAM_OVERLAY)
        return LIB_STATUS_INVALID_ARGUMENT;
    const lib_bool tracked = route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_TRACKED_RAM_OVERLAY;
    const lib_bool ram_overlay = tracked || route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_RAM_OVERLAY;
    const lib_bool paged = ram_overlay || route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_PAGE_OVERLAY;
    if (paged && (route->physical_start % X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES != 0u ||
            route->bytes % X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES != 0u))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (route->bytes > (lib_u64)LIB_UINT32_MAX + 1u - route->physical_start)
        return LIB_STATUS_NO_MEMORY;
    end = (lib_u64)route->physical_start + route->bytes;
    if (ram->connect.device_provider_count >=
            X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT)
        return LIB_STATUS_NO_MEMORY;
    const lib_bool overlay = route->mode != X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD;
    if (!overlay) {
        for (lib_uptr index = 0u; index < ram->connect.device_provider_count; ++index) {
            const x86_core_base_machine_memory_device_provider *existing =
                &ram->connect.device_providers[index];
            const lib_u64 existing_end = (lib_u64)existing->physical_start + existing->bytes;

            if (!existing->overlay && (lib_u64)route->physical_start < existing_end &&
                (lib_u64)existing->physical_start < end)
                return LIB_STATUS_INVALID_ARGUMENT;
        }
    }
    status = x86_core_base_machine_memory_reserve_device_provider(ram);
    if (status != LIB_STATUS_OK) return status;

    x86_core_base_machine_memory_device_provider *provider =
        &ram->connect.device_providers[ram->connect.device_provider_count++];
    *provider = (x86_core_base_machine_memory_device_provider){
        .physical_start = route->physical_start,
        .bytes = route->bytes,
        .read = route->callbacks.read,
        .write = route->callbacks.write,
        .query = route->callbacks.query,
        .failure = route->failure,
        .owner = owner,
        .overlay = overlay,
        .page_overlay = paged,
        .ram_overlay = ram_overlay,
        .track_dirty = tracked,
        .raw_decode = paged || route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY ||
            route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_OVERLAY,
        .cpu_only = paged || route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_OVERLAY,
        .replacement = route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT ||
            route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT_PARTIAL,
        .partial_claim = route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT_PARTIAL,
        .fallback = route->mode == X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_FALLBACK,
    };
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_memory_map_install_aliases(x86_core_base_machine_memory_map *memory,
    const x86_core_base_machine_memory_alias_config *aliases, lib_size count,
    lib_bool selected)
{
    if (memory == LIB_NULL || (selected != LIB_FALSE && selected != LIB_TRUE) ||
        (count != 0u && (aliases == LIB_NULL || memory->connect.mappings_frozen)))
        return LIB_STATUS_INVALID_ARGUMENT;

    /* Publish the new extent only after the complete batch validates. */
    lib_uptr next = memory->connect.mapping_count;
    for (lib_size index = 0u; index < count; ++index) {
        const x86_core_base_machine_memory_alias_config *alias = &aliases[index];
        if (alias->bytes == 0u || alias->backing_start > memory->connect.installed_bytes ||
            alias->bytes > memory->connect.installed_bytes - alias->backing_start ||
            alias->bytes > (lib_u64)LIB_UINT32_MAX + 1u - alias->physical_start)
            return LIB_STATUS_INVALID_ARGUMENT;
        if (next >= X86_CORE_BASE_MACHINE_MEMORY_MAPPING_CAPACITY) return LIB_STATUS_NO_MEMORY;
        memory->connect.mappings[next++] = (x86_core_base_machine_memory_mapping){
            .physical_start = alias->physical_start, .backing_start = alias->backing_start,
            .bytes = alias->bytes, .selected = selected, .writable = LIB_TRUE
        };
    }
    memory->connect.mapping_count = next;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_memory_map_set_alias(x86_core_base_machine_memory_map *memory,
    lib_u32 physical_start, lib_size bytes, lib_bool selected,
    lib_bool writable)
{
    if (memory == LIB_NULL || bytes == 0u ||
        (selected != LIB_FALSE && selected != LIB_TRUE) ||
        (writable != LIB_FALSE && writable != LIB_TRUE)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    for (lib_size index = 0u;
        index < memory->connect.mapping_count; ++index) {
        x86_core_base_machine_memory_mapping *mapping =
            &memory->connect.mappings[index];

        if (mapping->physical_start != physical_start || mapping->bytes != bytes) continue;
        if (mapping->selected != selected)
            x86_core_base_machine_memory_clear_page_routes(memory);
        mapping->selected = selected;
        mapping->writable = writable;
        return LIB_STATUS_OK;
    }
    return LIB_STATUS_INVALID_ARGUMENT;
}

lib_status x86_core_base_machine_memory_map_install(x86_core_base_machine_memory_map *memory,
    const x86_core_base_machine_memory_device_route *routes, lib_size count,
    const x86_core_base_machine_memory_watch *observer,
    const x86_core_base_machine_memory_parity_config *parity, void *owner)
{
    lib_size provider_count;
    lib_size observer_count;
    lib_status status = LIB_STATUS_OK;

    if (memory == LIB_NULL || owner == LIB_NULL || (count == 0u && observer == LIB_NULL &&
        parity == LIB_NULL) ||
        (count != 0u && routes == LIB_NULL)) return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_size index = 0u; index < memory->connect.device_provider_count; ++index)
        if (memory->connect.device_providers[index].owner == owner)
            return LIB_STATUS_INVALID_STATE;
    for (lib_size index = 0u; index < memory->connect.write_observer_count; ++index)
        if (memory->connect.write_observers[index].owner == owner)
            return LIB_STATUS_INVALID_STATE;
    provider_count = memory->connect.device_provider_count;
    observer_count = memory->connect.write_observer_count;
    if (parity != LIB_NULL) {
        status = x86_core_base_machine_memory_enable_parity(memory, parity->bytes,
            parity->fault, owner);
        if (status != LIB_STATUS_OK) return status;
    }
    for (lib_size index = 0u; index < count; ++index) {
        status = x86_core_base_machine_memory_register_device_route(memory, &routes[index], owner);
        if (status != LIB_STATUS_OK) break;
    }
    if (status == LIB_STATUS_OK && observer != LIB_NULL)
        status = x86_core_base_machine_memory_register_write_observer(memory, observer, owner);
    if (status != LIB_STATUS_OK) {
        memory->connect.device_provider_count = provider_count;
        memory->connect.write_observer_count = observer_count;
        if (parity != LIB_NULL) x86_core_base_machine_memory_release_parity(memory);
    }
    /* No lookup observes the tentative suffix. Index the final set once. */
    if (count != 0u) x86_core_base_machine_memory_order_devices(memory);
    return status;
}

lib_status x86_core_base_machine_memory_map_move(x86_core_base_machine_memory_map *memory,
    const void *owner, lib_u32 physical_start, lib_size bytes, lib_u32 *old_start,
    lib_size *old_bytes)
{
    x86_core_base_machine_memory_device_provider *selected = LIB_NULL;

    if (memory == LIB_NULL || owner == LIB_NULL || old_start == LIB_NULL || old_bytes == LIB_NULL ||
        (lib_u64)bytes > (lib_u64)LIB_UINT32_MAX + 1u - physical_start)
        return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_size index = 0u; index < memory->connect.device_provider_count; ++index) {
        x86_core_base_machine_memory_device_provider *provider =
            &memory->connect.device_providers[index];
        if (provider->owner != owner) continue;
        if (selected != LIB_NULL || !provider->overlay ||
            (provider->raw_decode && !provider->ram_overlay))
            return LIB_STATUS_INVALID_STATE;
        selected = provider;
    }
    if (selected == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (bytes == 0u) physical_start = 0u;
    if (selected->ram_overlay && ((physical_start | bytes) % X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES))
        return LIB_STATUS_INVALID_ARGUMENT;
    *old_start = selected->physical_start;
    *old_bytes = selected->bytes;
    if (selected->physical_start == physical_start && selected->bytes == bytes)
        return LIB_STATUS_OK;
    selected->physical_start = physical_start;
    selected->bytes = bytes;
    /* A moved CPU window changes the raw lookup floor. Disabled windows
     * must not pull every low RAM access through the raw provider path. */
    if (selected->ram_overlay) x86_core_base_machine_memory_order_devices(memory);
    else memory->data.route_pages[0].key = memory->data.route_pages[1].key = 0u;
    x86_core_base_machine_memory_clear_page_routes(memory);
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_memory_map_bind(x86_core_base_machine_memory_map *memory,
    const void *owner, x86_core_base_machine_memory_device_instruction_read instruction,
    x86_core_base_machine_memory_device_cache_probe probe,
    x86_core_base_machine_memory_device_read_span span)
{
    lib_status status = LIB_STATUS_INVALID_ARGUMENT;

    if (memory == LIB_NULL || owner == LIB_NULL ||
        (instruction == LIB_NULL && probe == LIB_NULL && span == LIB_NULL))
        return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_size index = 0u; index < memory->connect.device_provider_count; ++index) {
        x86_core_base_machine_memory_device_provider *provider =
            &memory->connect.device_providers[index];

        if (provider->owner != owner) continue;
        if (instruction != LIB_NULL) provider->read_instruction = instruction;
        if (probe != LIB_NULL) provider->cache_probe = probe;
        if (span != LIB_NULL) provider->read_span = span;
        status = LIB_STATUS_OK;
    }
    if (status == LIB_STATUS_OK && (instruction != LIB_NULL || span != LIB_NULL))
        x86_core_base_machine_memory_clear_page_routes(memory);
    return status;
}
