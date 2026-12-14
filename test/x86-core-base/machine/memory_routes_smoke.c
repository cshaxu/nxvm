#include "x86-core-base/machine/memory.h"

static lib_status overlay_read(void *opaque, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    lib_u8 *value = (lib_u8 *)opaque;

    (void)physical;
    (void)observe_only;
    if (value == LIB_NULL || destination == 0u || bytes != 1u || *value == 0u) {
        return LIB_STATUS_UNSUPPORTED;
    }
    if (*value == 0xffu) return LIB_STATUS_IO_ERROR;
    *(lib_u8 *)destination = *value;
    return LIB_STATUS_OK;
}

static lib_status overlay_write(void *opaque, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    lib_u8 *value = (lib_u8 *)opaque;

    (void)physical;
    if (value == LIB_NULL || source == 0u || bytes != 1u || *value == 0u) {
        return LIB_STATUS_UNSUPPORTED;
    }
    *value = *(const lib_u8 *)source;
    return LIB_STATUS_OK;
}

static lib_status overlay_query(void *opaque, lib_u32 physical,
    lib_uptr bytes, x86_core_machine_memory_access access)
{
    const lib_u8 *value = (const lib_u8 *)opaque;

    (void)physical;
    (void)access;
    return value != LIB_NULL && bytes == 1u && *value != 0u ? LIB_STATUS_OK :
        LIB_STATUS_UNSUPPORTED;
}

static void registration_observer(void *owner, lib_u32 physical, lib_uptr bytes)
{
    (void)owner;
    (void)physical;
    (void)bytes;
}

static const x86_core_machine_memory_watch all_writes = {
    0u, LIB_UINT32_MAX, registration_observer};

static void registration_fault(void *owner, lib_u32 physical)
{
    (void)owner;
    (void)physical;
}

typedef struct priority_provider {
    lib_u8 value;
    lib_bool decline;
} priority_provider;

static lib_status priority_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    priority_provider *provider = (priority_provider *)owner;

    (void)observe_only;
    if (provider == LIB_NULL || physical != 0x8000u || bytes != 1u) {
        return LIB_STATUS_INTERNAL_ERROR;
    }
    *(lib_u8 *)destination = provider->value;
    return LIB_STATUS_OK;
}

static lib_status priority_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_machine_memory_access access)
{
    priority_provider *provider = (priority_provider *)owner;

    if (provider == LIB_NULL || physical != 0x8000u || bytes != 1u ||
        access != X86_CORE_MACHINE_MEMORY_ACCESS_READ) return LIB_STATUS_INTERNAL_ERROR;
    return provider->decline ? LIB_STATUS_UNSUPPORTED : LIB_STATUS_OK;
}

static lib_i32 registration_growth_and_priority(void)
{
    x86_core_memory_map memory = {0};
    x86_core_machine_memory_test_allocation allocation = {LIB_TRUE, 0u};
    priority_provider first = {0x3cu, LIB_FALSE};
    priority_provider overlay = {0xa5u, LIB_FALSE};
    lib_u8 filler = 0u;
    lib_u8 value = 0u;
    lib_i32 failed = 0;

    if (x86_core_machine_memory_allocate_for(&memory, 16u * 1024u * 1024u) != LIB_STATUS_OK) return 1;
    for (lib_uptr index = 0u; index <
            X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY; ++index) {
        failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x1000u + (lib_u32)(index * 0x100u), 1u,
                {overlay_read, overlay_write, overlay_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL}, &filler) != LIB_STATUS_OK;
    }
    memory.connect.device_provider_test_allocation = &allocation;
    failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x1c00u, 1u,
                {overlay_read, overlay_write, overlay_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL}, &filler) != LIB_STATUS_NO_MEMORY;
    failed |= allocation.attempts != 1u ||
        memory.connect.device_provider_count !=
            X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY ||
        memory.connect.device_provider_capacity !=
            X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY;
    memory.connect.device_provider_test_allocation = LIB_NULL;
    failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x1c00u, 1u,
                {overlay_read, overlay_write, overlay_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL}, &filler) != LIB_STATUS_OK;
    failed |= memory.connect.device_provider_count !=
        X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY + 1u ||
        memory.connect.device_provider_capacity <=
            X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY;
    x86_core_machine_memory_finalize(&memory);

    if (x86_core_machine_memory_allocate_for(&memory, 0x10000u) != LIB_STATUS_OK) return 1;
    failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x8000u, 1u,
                {priority_read, overlay_write, priority_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL}, &first) != LIB_STATUS_OK;
    failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x8000u, 1u,
                {priority_read, overlay_write, priority_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL}, &overlay) != LIB_STATUS_OK;
    x86_core_machine_memory_freeze_mappings(&memory);
    failed |= x86_core_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != first.value;
    first.decline = LIB_TRUE;
    value = 0u;
    failed |= x86_core_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != overlay.value;
    failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x9000u, 1u,
                {overlay_read, overlay_write, overlay_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL}, &filler) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= memory.connect.device_provider_count != 2u;
    x86_core_machine_memory_finalize(&memory);
    return failed;
}

static lib_i32 registration_standard_transaction(void)
{
    x86_core_memory_map map = {0};
    x86_core_memory_map *memory = &map;
    lib_u8 filler = 0u;
    lib_u8 candidate_owner = 1u;
    const x86_core_machine_memory_device_route routes[2] = {
        {0x8000u, 1u, {overlay_read, overlay_write, overlay_query},
            X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL},
        {0x9000u, 1u, {overlay_read, overlay_write, overlay_query},
            X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL}
    };
    lib_i32 failed = 0;

    if (x86_core_machine_memory_allocate_for(memory, 16u * 1024u * 1024u) != LIB_STATUS_OK) return 1;
    for (lib_uptr index = 0u; index <
            X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT - 1u; ++index) {
        failed |= x86_core_machine_memory_register_device_route(memory,
            &(const x86_core_machine_memory_device_route){0x1000u + (lib_u32)(index * 0x100u), 1u,
                {overlay_read, overlay_write, overlay_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL}, &filler) != LIB_STATUS_OK;
    }
    failed |= x86_core_memory_map_install(memory, routes, 2u,
        &all_writes, LIB_NULL, &candidate_owner) != LIB_STATUS_NO_MEMORY;
    failed |= memory->connect.write_observer_count != 0u ||
        memory->connect.device_provider_count !=
            X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT - 1u;
    x86_core_machine_memory_unregister_owner(memory, &filler);
    failed |= x86_core_memory_map_install(memory, routes, 2u,
        &all_writes, LIB_NULL, &candidate_owner) != LIB_STATUS_OK;
    failed |= memory->connect.device_provider_count != 2u ||
        memory->connect.write_observer_count != 1u;
    failed |= x86_core_memory_map_install(memory, routes, 2u,
        &all_writes, LIB_NULL, &candidate_owner) != LIB_STATUS_INVALID_STATE ||
        memory->connect.device_provider_count != 2u ||
        memory->connect.write_observer_count != 1u;
    x86_core_machine_memory_unregister_owner(memory, &candidate_owner);
    failed |= memory->connect.device_provider_count != 0u ||
        memory->connect.write_observer_count != 0u;
    x86_core_machine_memory_finalize(memory);
    return failed;
}

static lib_i32 registration_mixed_tiers(void)
{
    x86_core_memory_map memory = {0};
    priority_provider raw = {0x11u, LIB_FALSE};
    priority_provider replacement = {0x22u, LIB_FALSE};
    priority_provider ordinary = {0x33u, LIB_FALSE};
    priority_provider fallback = {0x44u, LIB_FALSE};
    lib_u8 value = 0u;
    lib_u8 highest = 0x55u;
    lib_i32 failed = 0;

    if (x86_core_machine_memory_allocate_for(&memory, 0x10000u) !=
            LIB_STATUS_OK) return 1;
    failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x8000u, 1u,
                {priority_read, overlay_write, priority_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_FALLBACK, LIB_NULL}, &fallback) != LIB_STATUS_OK;
    failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x8000u, 1u,
                {priority_read, overlay_write, priority_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL}, &ordinary) != LIB_STATUS_OK;
    failed |= memory.connect.decoded_provider_order[0] != 1u;
    failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x8000u, 1u,
                {priority_read, overlay_write, priority_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_REPLACEMENT, LIB_NULL}, &replacement) != LIB_STATUS_OK;
    failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x8000u, 1u,
                {priority_read, overlay_write, priority_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY, LIB_NULL}, &raw) != LIB_STATUS_OK;
    failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){LIB_UINT32_MAX, 1u,
                {overlay_read, overlay_write, overlay_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY, LIB_NULL}, &highest) != LIB_STATUS_OK;
    x86_core_machine_memory_freeze_mappings(&memory);
    failed |= x86_core_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != raw.value;
    raw.decline = LIB_TRUE;
    failed |= x86_core_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != replacement.value;
    replacement.decline = LIB_TRUE;
    failed |= x86_core_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != ordinary.value;
    ordinary.decline = LIB_TRUE;
    failed |= x86_core_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != fallback.value;
    x86_core_machine_memory_unregister_owner(&memory, &raw);
    failed |= memory.connect.raw_provider_first != LIB_UINT32_MAX ||
        x86_core_machine_memory_read_physical(&memory, LIB_UINT32_MAX,
            (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != highest;
    x86_core_machine_memory_unregister_owner(&memory, &highest);
    failed |= memory.connect.raw_provider_first != LIB_UINT32_MAX;
    x86_core_machine_memory_finalize(&memory);
    return failed;
}

static lib_i32 registration_matching_capacity(void)
{
    x86_core_memory_map memory = {0};
    priority_provider providers[X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT] = {0};
    lib_u8 value = 0u;
    lib_i32 failed = 0;

    if (x86_core_machine_memory_allocate_for(&memory, 0x10000u) !=
            LIB_STATUS_OK) return 1;
    for (lib_uptr index = 0u; index < X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT; ++index) {
        providers[index].value = (lib_u8)index;
        providers[index].decline = index + 1u != X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT;
        failed |= x86_core_machine_memory_register_device_route(&memory,
            &(const x86_core_machine_memory_device_route){0x8000u, 1u,
                {priority_read, overlay_write, priority_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL}, &providers[index]) !=
                LIB_STATUS_OK;
    }
    x86_core_machine_memory_freeze_mappings(&memory);
    failed |= x86_core_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK ||
        value != X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT - 1u;
    providers[0].decline = LIB_FALSE;
    failed |= x86_core_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != 0u;
    x86_core_machine_memory_finalize(&memory);
    return failed;
}

/* Registry representation is checked here, at Machine's owner. Outer device
 * tests exercise their own configuration and callbacks through public APIs. */
static lib_i32 registration_atomicity(lib_u32 mode, lib_bool raw)
{
    x86_core_memory_map map = {0};
    x86_core_memory_map *memory = &map;
    const x86_core_machine_memory_provider_mode route_mode = raw ?
        X86_CORE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY : X86_CORE_MACHINE_MEMORY_PROVIDER_REPLACEMENT;
    x86_core_machine_memory_device_route routes[2] = {
        {0x80000000u, 1u, {overlay_read, overlay_write, overlay_query},
            route_mode, LIB_NULL},
        {0x80000100u, 1u, {overlay_read, overlay_write, overlay_query},
            route_mode, LIB_NULL}
    };
    const x86_core_machine_memory_parity_config parity = {
        2u * 1024u * 1024u, registration_fault
    };
    lib_u8 filler = 0u;
    lib_u8 owner = 1u;
    lib_size providers_before;
    lib_size observers_before;
    lib_uptr parity_before;
    lib_i32 failed = 0;
    const lib_status expected = mode == 2u || mode == 4u ?
        LIB_STATUS_INVALID_ARGUMENT : LIB_STATUS_NO_MEMORY;

    if (x86_core_machine_memory_allocate_for(memory, parity.bytes) !=
            LIB_STATUS_OK) return 1;
    if (mode <= 1u) {
        const lib_size count = X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT -
            (mode == 0u ? 0u : 1u);

        for (lib_size index = 0u; index < count; ++index)
            failed |= x86_core_machine_memory_register_device_route(memory,
            &(const x86_core_machine_memory_device_route){0x1000u + (lib_u32)index * 0x100u, 1u,
                {overlay_read, overlay_write, overlay_query},
                X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL}, &filler) != LIB_STATUS_OK;
    } else if (mode == 2u) {
        failed |= x86_core_machine_memory_enable_parity(memory, 1024u,
            registration_fault, &filler) != LIB_STATUS_OK;
    } else if (mode == 3u) {
        for (lib_size index = 0u; index <
                X86_CORE_MACHINE_MEMORY_WRITE_OBSERVER_CAPACITY; ++index)
            failed |= x86_core_machine_memory_register_write_observer(memory,
                &all_writes, &filler) != LIB_STATUS_OK;
    } else {
        routes[1].mode = (x86_core_machine_memory_provider_mode)LIB_UINT32_MAX;
    }
    providers_before = memory->connect.device_provider_count;
    observers_before = memory->connect.write_observer_count;
    parity_before = memory->connect.parity;
    failed |= x86_core_memory_map_install(memory, routes, 2u,
        &all_writes, &parity, &owner) != expected ||
        memory->connect.device_provider_count != providers_before ||
        memory->connect.raw_provider_mask != 0u ||
        memory->connect.write_observer_count != observers_before ||
        memory->connect.parity != parity_before;

    if (raw && mode != 2u) failed |= memory->connect.raw_provider_first != LIB_UINT32_MAX;
    x86_core_machine_memory_unregister_owner(memory, &filler);
    if (mode == 2u) x86_core_machine_memory_release_parity(memory);
    routes[1].mode = route_mode;
    failed |= x86_core_memory_map_install(memory, routes, 2u,
        &all_writes, &parity, &owner) != LIB_STATUS_OK ||
        memory->connect.device_provider_count != 2u ||
        memory->connect.write_observer_count != 1u ||
        memory->connect.parity_owner != &owner ||
        memory->connect.device_providers[0].owner != &owner ||
        memory->connect.device_providers[1].owner != &owner ||
        memory->connect.device_providers[0].raw_decode != raw ||
        memory->connect.raw_provider_mask != (raw ? 3u : 0u) ||
        memory->connect.device_providers[1].raw_decode != raw ||
        memory->connect.device_providers[0].replacement != !raw ||
        memory->connect.device_providers[1].replacement != !raw ||
        memory->connect.write_observers[0].owner != &owner;
    if (raw) failed |= memory->connect.raw_provider_first != 0x80000000u;
    x86_core_machine_memory_unregister_owner(memory, &owner);
    failed |= memory->connect.device_provider_count != 0u ||
        memory->connect.raw_provider_mask != 0u ||
        memory->connect.write_observer_count != 0u || memory->connect.parity != 0u;
    if (raw) failed |= memory->connect.raw_provider_first != LIB_UINT32_MAX;
    x86_core_machine_memory_finalize(memory);
    return failed;
}

static lib_bool registration_cacheable(void *owner, lib_u32 physical, lib_size bytes)
{
    return owner != LIB_NULL && physical == 0xa0000u && bytes == 1u;
}

static lib_i32 registration_allocation_failure(void)
{
    const x86_core_machine_memory_device_route route = {
        0xa0000u, 1u, {overlay_read, overlay_write, overlay_query},
        X86_CORE_MACHINE_MEMORY_PROVIDER_FALLBACK, LIB_NULL
    };
    x86_core_machine_memory_test_allocation allocation = {LIB_TRUE, 0u};
    x86_core_memory_map map = {0};
    lib_u8 owner = 0x3cu;
    lib_i32 failed;

    if (x86_core_machine_memory_allocate_for(&map, 0x10000u) != LIB_STATUS_OK)
        return 1;
    map.connect.device_provider_test_allocation = &allocation;
    failed = x86_core_memory_map_install(&map, &route, 1u,
        LIB_NULL, LIB_NULL, &owner) != LIB_STATUS_NO_MEMORY ||
        allocation.attempts != 1u ||
        map.connect.device_provider_count != 0u ||
        map.connect.device_provider_capacity != 0u;
    map.connect.device_provider_test_allocation = LIB_NULL;
    failed |= x86_core_memory_map_install(&map, &route, 1u,
        LIB_NULL, LIB_NULL, &owner) != LIB_STATUS_OK ||
        map.connect.device_provider_count != 1u ||
        map.connect.device_providers[0].owner != &owner;
    failed |= x86_core_memory_map_bind(&map, &owner, overlay_read,
        registration_cacheable, LIB_NULL) != LIB_STATUS_OK ||
        map.connect.device_providers[0].read_instruction != overlay_read ||
        map.connect.device_providers[0].cache_probe != registration_cacheable;
    x86_core_machine_memory_unregister_owner(&map, &owner);
    failed |= map.connect.device_provider_count != 0u ||
        x86_core_memory_map_install(&map, &route, 1u,
            LIB_NULL, LIB_NULL, &owner) != LIB_STATUS_OK ||
        map.connect.device_providers[0].read_instruction != LIB_NULL ||
        map.connect.device_providers[0].cache_probe != LIB_NULL;
    x86_core_machine_memory_finalize(&map);
    return failed;
}

static lib_i32 registration_boundaries(void)
{
    const x86_core_machine_memory_alias_config aliases[] = {
        {0x20000u, 0x100u, 16u}, {0x30000u, 0u, 0u}};
    x86_core_memory_map *map = x86_core_memory_map_create(0x40000u,
        (x86_core_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    static const lib_u8 image[4096] = {0x90u};
    lib_i32 failed;

    if (map == LIB_NULL) return 1;
    const x86_core_region storage = x86_core_memory_map_storage(map);
    failed = !x86_core_region_valid(&storage) ||
        x86_core_machine_memory_allocate_for(map, LIB_SIZE_MAX) != LIB_STATUS_NO_MEMORY ||
        x86_core_memory_map_storage(map).backing != storage.backing ||
        x86_core_memory_map_install_aliases(map, aliases, 2u, LIB_TRUE) !=
        LIB_STATUS_INVALID_ARGUMENT || map->connect.mapping_count != 0u ||
        x86_core_memory_map_install_aliases(map, aliases, 1u, LIB_TRUE) != LIB_STATUS_OK ||
        map->connect.mapping_count != 1u;
    failed |= x86_core_memory_map_install_rom(map, 0x1000u, sizeof(image),
        X86_CORE_MACHINE_MEMORY_PROVIDER_STANDARD, image, 0u) != LIB_STATUS_OK ||
        x86_core_memory_map_install_rom(map, 0x2000u, 1u,
            X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL, 0x1000u) != LIB_STATUS_OK ||
        map->connect.device_provider_count != 2u ||
        map->immutable_rom_mappings[0].allocation == LIB_NULL ||
        map->immutable_rom_mappings[1].allocation != LIB_NULL ||
        map->immutable_rom_mappings[1].image != map->immutable_rom_mappings[0].image ||
        (lib_pointer_to_uptr(map->immutable_rom_mappings[0].image) & 4095u) != 0u;
    failed |= x86_core_memory_map_page(map, 0u).backing != 0u ||
        x86_core_machine_memory_enable_parity(map, 4096u,
            registration_fault, map) != LIB_STATUS_OK ||
        x86_core_machine_memory_register_write_observer(map, &all_writes,
            map) != LIB_STATUS_OK;
    x86_core_machine_memory_freeze_mappings(map);
    const x86_core_region rom = x86_core_memory_map_page(map, 0x1000u);
    const x86_core_region observed = x86_core_memory_map_page(map, 0x3000u);
    failed |= rom.writable || rom.backing != lib_pointer_to_uptr(map->immutable_rom_mappings[0].image) ||
        x86_core_memory_map_page(map, 0u).backing != 0u ||
        x86_core_memory_map_page(map, 0x2000u).backing != 0u ||
        x86_core_memory_map_page(map, 0x20000u).backing != 0u ||
        observed.writable || observed.backing != storage.backing + 0x3000u;
    x86_core_memory_map_rollback_rom(map, 1u);
    failed |= map->connect.device_provider_count != 1u ||
        map->connect.device_providers[0].owner != &map->immutable_rom_mappings[0];
    x86_core_memory_map_destroy(map);
    return failed;
}

static void count_write(void *owner, lib_u32 physical, lib_uptr bytes)
{
    (void)physical;
    (void)bytes;
    ++*(lib_u32 *)owner;
}

static lib_i32 registration_watch(void)
{
    x86_core_memory_map *map = x86_core_memory_map_create(0x4000u,
        (x86_core_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    x86_core_machine_memory_watch watch = {0x2000u, 0x1fffu, count_write};
    lib_u32 calls = 0u;
    lib_u16 value = 1u;

    if (map == LIB_NULL) return 1;
    lib_i32 failed = x86_core_memory_map_install(map, LIB_NULL, 0u, &watch,
        LIB_NULL, &calls) != LIB_STATUS_INVALID_ARGUMENT;
    watch.first = 0x1fffu;
    watch.last = 0x2000u;
    failed |= x86_core_memory_map_install(map, LIB_NULL, 0u, &watch,
        LIB_NULL, &calls) != LIB_STATUS_OK;
    watch.first = 0u;
    x86_core_machine_memory_freeze_mappings(map);
    for (lib_u32 page = 0u; page < 4u; ++page) {
        const x86_core_region region = x86_core_memory_map_page(map, page * 4096u);
        failed |= !region.backing || region.writable != (page == 0u || page == 3u);
    }
    failed |= x86_core_machine_memory_write_physical(map, 0x1ffdu,
        lib_pointer_to_uptr(&value), sizeof(value), LIB_TRUE) != LIB_STATUS_OK || calls != 0u;
    failed |= x86_core_machine_memory_write_physical(map, 0x1ffeu,
        lib_pointer_to_uptr(&value), sizeof(value), LIB_TRUE) != LIB_STATUS_OK || calls != 1u;
    failed |= x86_core_machine_memory_write_physical(map, 0x2000u,
        lib_pointer_to_uptr(&value), sizeof(value), LIB_TRUE) != LIB_STATUS_OK || calls != 2u;
    x86_core_memory_map_destroy(map);
    return failed;
}

lib_i32 main(void)
{
    lib_i32 failed = registration_growth_and_priority() ||
        registration_mixed_tiers() || registration_matching_capacity() ||
        registration_standard_transaction() || registration_allocation_failure() ||
        registration_boundaries() || registration_watch();

    for (lib_u32 mode = 0u; mode < 5u; ++mode)
        failed |= registration_atomicity(mode, LIB_FALSE) || registration_atomicity(mode, LIB_TRUE);
    return failed;
}
