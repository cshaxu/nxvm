#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/memory.h"
#include "route_allocation.h"

#define lib_allocate_zero x86_core_base_test_machine_route_allocate_zero
#include "x86-core-base/machine/memory_routes.c"
#undef lib_allocate_zero

static lib_status x86_core_base_test_machine_overlay_read(void *opaque, lib_u32 physical,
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

static lib_status x86_core_base_test_machine_overlay_write(void *opaque, lib_u32 physical,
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

static lib_status x86_core_base_test_machine_overlay_query(void *opaque, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    const lib_u8 *value = (const lib_u8 *)opaque;

    (void)physical;
    (void)access;
    return value != LIB_NULL && bytes == 1u && *value != 0u ? LIB_STATUS_OK :
        LIB_STATUS_UNSUPPORTED;
}

static void x86_core_base_test_machine_registration_observer(void *owner, lib_u32 physical, lib_uptr bytes)
{
    (void)owner;
    (void)physical;
    (void)bytes;
}

static const x86_core_base_machine_memory_watch x86_core_base_test_machine_all_writes = {
    0u, LIB_UINT32_MAX, x86_core_base_test_machine_registration_observer};

static void x86_core_base_test_machine_registration_fault(void *owner, lib_u32 physical)
{
    (void)owner;
    (void)physical;
}

typedef struct x86_core_base_test_machine_priority_provider {
    lib_u8 value;
    lib_bool decline;
} x86_core_base_test_machine_priority_provider;

static lib_status x86_core_base_test_machine_priority_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    x86_core_base_test_machine_priority_provider *provider = (x86_core_base_test_machine_priority_provider *)owner;

    (void)observe_only;
    if (provider == LIB_NULL || physical != 0x8000u || bytes != 1u) {
        return LIB_STATUS_INTERNAL_ERROR;
    }
    *(lib_u8 *)destination = provider->value;
    return LIB_STATUS_OK;
}

static lib_status x86_core_base_test_machine_priority_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    x86_core_base_test_machine_priority_provider *provider = (x86_core_base_test_machine_priority_provider *)owner;

    if (provider == LIB_NULL || physical != 0x8000u || bytes != 1u ||
        access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) return LIB_STATUS_INTERNAL_ERROR;
    return provider->decline ? LIB_STATUS_UNSUPPORTED : LIB_STATUS_OK;
}

static lib_status x86_core_base_test_machine_registration_fill(x86_core_base_machine_memory_map *memory,
    lib_size count, lib_u8 *owner)
{
    x86_core_base_machine_memory_device_route routes[X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT];

    for (lib_size index = 0u; index < count; ++index) {
        routes[index] = (x86_core_base_machine_memory_device_route){
            0x1000u + (lib_u32)index * 0x100u, 1u,
            {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL};
    }
    return x86_core_base_machine_memory_map_install(memory, routes, count, LIB_NULL, LIB_NULL, owner);
}

static lib_i32 x86_core_base_test_machine_registration_growth_and_priority(void)
{
    x86_core_base_machine_memory_map memory = {0};
    x86_core_base_test_machine_priority_provider first = {0x3cu, LIB_FALSE};
    x86_core_base_test_machine_priority_provider overlay = {0xa5u, LIB_FALSE};
    lib_u8 filler = 0u;
    lib_u8 growth = 0u;
    const x86_core_base_machine_memory_device_route extra = {0x1c00u, 1u,
        {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL};
    lib_u8 value = 0u;
    lib_i32 failed = 0;

    if (x86_core_base_machine_memory_allocate_for(&memory, 16u * 1024u * 1024u) != LIB_STATUS_OK) return 1;
    failed |= x86_core_base_test_machine_registration_fill(&memory,
        X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY, &filler) != LIB_STATUS_OK;
    x86_core_base_test_machine_route_fail_on(1u);
    failed |= x86_core_base_machine_memory_map_install(&memory, &extra, 1u,
        LIB_NULL, LIB_NULL, &growth) != LIB_STATUS_NO_MEMORY;
    failed |= x86_core_base_test_machine_route_attempts != 1u ||
        memory.connect.device_provider_count !=
            X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY ||
        memory.connect.device_provider_capacity !=
            X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY;
    x86_core_base_test_machine_route_fail_on(0u);
    failed |= x86_core_base_machine_memory_map_install(&memory, &extra, 1u,
        LIB_NULL, LIB_NULL, &growth) != LIB_STATUS_OK;
    failed |= memory.connect.device_provider_count !=
        X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY + 1u ||
        memory.connect.device_provider_capacity <=
            X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY;
    x86_core_base_machine_memory_finalize(&memory);

    if (x86_core_base_machine_memory_allocate_for(&memory, 0x10000u) != LIB_STATUS_OK) return 1;
    failed |= x86_core_base_machine_memory_map_install(&memory,
        &(const x86_core_base_machine_memory_device_route){0x8000u, 1u,
            {x86_core_base_test_machine_priority_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_priority_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL},
        1u, LIB_NULL, LIB_NULL, &first) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_map_install(&memory,
        &(const x86_core_base_machine_memory_device_route){0x8000u, 1u,
            {x86_core_base_test_machine_priority_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_priority_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL},
        1u, LIB_NULL, LIB_NULL, &overlay) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(&memory);
    failed |= x86_core_base_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != first.value;
    first.decline = LIB_TRUE;
    value = 0u;
    failed |= x86_core_base_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != overlay.value;
    failed |= x86_core_base_machine_memory_map_install(&memory,
        &(const x86_core_base_machine_memory_device_route){0x9000u, 1u,
            {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL},
        1u, LIB_NULL, LIB_NULL, &filler) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= memory.connect.device_provider_count != 2u;
    x86_core_base_machine_memory_finalize(&memory);
    return failed;
}

static lib_i32 x86_core_base_test_machine_registration_standard_transaction(void)
{
    x86_core_base_machine_memory_map map = {0};
    x86_core_base_machine_memory_map *memory = &map;
    lib_u8 filler = 0u;
    lib_u8 candidate_owner = 1u;
    const x86_core_base_machine_memory_device_route routes[2] = {
        {0x8000u, 1u, {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL},
        {0x9000u, 1u, {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL}
    };
    lib_i32 failed = 0;

    if (x86_core_base_machine_memory_allocate_for(memory, 16u * 1024u * 1024u) != LIB_STATUS_OK) return 1;
    failed |= x86_core_base_test_machine_registration_fill(memory,
        X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT - 1u, &filler) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_map_install(memory, routes, 2u,
        &x86_core_base_test_machine_all_writes, LIB_NULL, &candidate_owner) != LIB_STATUS_NO_MEMORY;
    failed |= memory->connect.write_observer_count != 0u ||
        memory->connect.device_provider_count !=
            X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT - 1u;
    x86_core_base_machine_memory_unregister_owner(memory, &filler);
    failed |= x86_core_base_machine_memory_map_install(memory, routes, 2u,
        &x86_core_base_test_machine_all_writes, LIB_NULL, &candidate_owner) != LIB_STATUS_OK;
    failed |= memory->connect.device_provider_count != 2u ||
        memory->connect.write_observer_count != 1u;
    failed |= x86_core_base_machine_memory_map_install(memory, routes, 2u,
        &x86_core_base_test_machine_all_writes, LIB_NULL, &candidate_owner) != LIB_STATUS_INVALID_STATE ||
        memory->connect.device_provider_count != 2u ||
        memory->connect.write_observer_count != 1u;
    x86_core_base_machine_memory_unregister_owner(memory, &candidate_owner);
    failed |= memory->connect.device_provider_count != 0u ||
        memory->connect.write_observer_count != 0u;
    x86_core_base_machine_memory_finalize(memory);
    return failed;
}

static lib_i32 x86_core_base_test_machine_registration_mixed_tiers(void)
{
    x86_core_base_machine_memory_map memory = {0};
    x86_core_base_test_machine_priority_provider raw = {0x11u, LIB_FALSE};
    x86_core_base_test_machine_priority_provider replacement = {0x22u, LIB_FALSE};
    x86_core_base_test_machine_priority_provider ordinary = {0x33u, LIB_FALSE};
    x86_core_base_test_machine_priority_provider fallback = {0x44u, LIB_FALSE};
    lib_u8 value = 0u;
    lib_u8 highest = 0x55u;
    lib_i32 failed = 0;

    if (x86_core_base_machine_memory_allocate_for(&memory, 0x10000u) !=
            LIB_STATUS_OK) return 1;
    failed |= x86_core_base_machine_memory_map_install(&memory,
        &(const x86_core_base_machine_memory_device_route){0x8000u, 1u,
            {x86_core_base_test_machine_priority_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_priority_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_FALLBACK, LIB_NULL},
        1u, LIB_NULL, LIB_NULL, &fallback) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_map_install(&memory,
        &(const x86_core_base_machine_memory_device_route){0x8000u, 1u,
            {x86_core_base_test_machine_priority_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_priority_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL},
        1u, LIB_NULL, LIB_NULL, &ordinary) != LIB_STATUS_OK;
    failed |= memory.connect.decoded_provider_order[0] != 1u;
    failed |= x86_core_base_machine_memory_map_install(&memory,
        &(const x86_core_base_machine_memory_device_route){0x8000u, 1u,
            {x86_core_base_test_machine_priority_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_priority_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT, LIB_NULL},
        1u, LIB_NULL, LIB_NULL, &replacement) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_map_install(&memory,
        &(const x86_core_base_machine_memory_device_route){0x8000u, 1u,
            {x86_core_base_test_machine_priority_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_priority_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY, LIB_NULL},
        1u, LIB_NULL, LIB_NULL, &raw) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_map_install(&memory,
        &(const x86_core_base_machine_memory_device_route){LIB_UINT32_MAX, 1u,
            {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY, LIB_NULL},
        1u, LIB_NULL, LIB_NULL, &highest) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(&memory);
    failed |= x86_core_base_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != raw.value;
    raw.decline = LIB_TRUE;
    failed |= x86_core_base_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != replacement.value;
    replacement.decline = LIB_TRUE;
    failed |= x86_core_base_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != ordinary.value;
    ordinary.decline = LIB_TRUE;
    failed |= x86_core_base_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != fallback.value;
    x86_core_base_machine_memory_unregister_owner(&memory, &raw);
    failed |= memory.connect.raw_provider_first != LIB_UINT32_MAX ||
        x86_core_base_machine_memory_read_physical(&memory, LIB_UINT32_MAX,
            (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != highest;
    x86_core_base_machine_memory_unregister_owner(&memory, &highest);
    failed |= memory.connect.raw_provider_first != LIB_UINT32_MAX;
    x86_core_base_machine_memory_finalize(&memory);
    return failed;
}

static lib_i32 x86_core_base_test_machine_registration_matching_capacity(void)
{
    x86_core_base_machine_memory_map memory = {0};
    x86_core_base_test_machine_priority_provider providers[X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT] = {0};
    lib_u8 value = 0u;
    lib_i32 failed = 0;

    if (x86_core_base_machine_memory_allocate_for(&memory, 0x10000u) !=
            LIB_STATUS_OK) return 1;
    for (lib_uptr index = 0u; index < X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT; ++index) {
        providers[index].value = (lib_u8)index;
        providers[index].decline = index + 1u != X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT;
        failed |= x86_core_base_machine_memory_map_install(&memory,
        &(const x86_core_base_machine_memory_device_route){0x8000u, 1u,
            {x86_core_base_test_machine_priority_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_priority_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL},
        1u, LIB_NULL, LIB_NULL, &providers[index]) != LIB_STATUS_OK;
    }
    x86_core_base_machine_memory_freeze_mappings(&memory);
    failed |= x86_core_base_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK ||
        value != X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT - 1u;
    providers[0].decline = LIB_FALSE;
    failed |= x86_core_base_machine_memory_read_physical(&memory, 0x8000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != 0u;
    x86_core_base_machine_memory_finalize(&memory);
    return failed;
}

/* Registry representation is checked here, at Machine's owner. Outer device
 * tests exercise their own configuration and callbacks through public APIs. */
static lib_i32 x86_core_base_test_machine_registration_atomicity(lib_u32 mode, lib_bool raw)
{
    x86_core_base_machine_memory_map map = {0};
    x86_core_base_machine_memory_map *memory = &map;
    const x86_core_base_machine_memory_provider_mode route_mode = raw ?
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY : X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT;
    x86_core_base_machine_memory_device_route routes[2] = {
        {0x80000000u, 1u, {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
            route_mode, LIB_NULL},
        {0x80000100u, 1u, {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
            route_mode, LIB_NULL}
    };
    const x86_core_base_machine_memory_parity_config parity = {
        2u * 1024u * 1024u, x86_core_base_test_machine_registration_fault
    };
    lib_u8 filler = 0u;
    lib_u8 owner = 1u;
    lib_size providers_before;
    lib_size observers_before;
    lib_uptr parity_before;
    lib_i32 failed = 0;
    const lib_status expected = mode == 2u || mode == 4u ?
        LIB_STATUS_INVALID_ARGUMENT : LIB_STATUS_NO_MEMORY;

    if (x86_core_base_machine_memory_allocate_for(memory, parity.bytes) !=
            LIB_STATUS_OK) return 1;
    if (mode <= 1u) {
        const lib_size count = X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT -
            (mode == 0u ? 0u : 1u);

        failed |= x86_core_base_test_machine_registration_fill(memory, count, &filler) != LIB_STATUS_OK;
    } else if (mode == 2u) {
        failed |= x86_core_base_machine_memory_enable_parity(memory, 1024u,
            x86_core_base_test_machine_registration_fault, &filler) != LIB_STATUS_OK;
    } else if (mode == 3u) {
        for (lib_size index = 0u; index <
                X86_CORE_BASE_MACHINE_MEMORY_WRITE_OBSERVER_CAPACITY; ++index)
            failed |= x86_core_base_machine_memory_register_write_observer(memory,
                &x86_core_base_test_machine_all_writes, &filler) != LIB_STATUS_OK;
    } else {
        routes[1].mode = (x86_core_base_machine_memory_provider_mode)LIB_UINT32_MAX;
    }
    providers_before = memory->connect.device_provider_count;
    observers_before = memory->connect.write_observer_count;
    parity_before = memory->connect.parity;
    failed |= x86_core_base_machine_memory_map_install(memory, routes, 2u,
        &x86_core_base_test_machine_all_writes, &parity, &owner) != expected ||
        memory->connect.device_provider_count != providers_before ||
        memory->connect.raw_provider_mask != 0u ||
        memory->connect.write_observer_count != observers_before ||
        memory->connect.parity != parity_before;

    if (raw && mode != 2u) failed |= memory->connect.raw_provider_first != LIB_UINT32_MAX;
    if (mode == 1u && !failed) {
        const lib_u32 last = 0x1000u + (lib_u32)(providers_before - 1u) * 0x100u;
        lib_u8 value = 0u;

        filler = 0x5au;
        failed |= x86_core_base_machine_memory_read_physical(memory, last,
            (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK || value != filler;
    }
    x86_core_base_machine_memory_unregister_owner(memory, &filler);
    if (mode == 2u) x86_core_base_machine_memory_release_parity(memory);
    routes[1].mode = route_mode;
    failed |= x86_core_base_machine_memory_map_install(memory, routes, 2u,
        &x86_core_base_test_machine_all_writes, &parity, &owner) != LIB_STATUS_OK ||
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
    x86_core_base_machine_memory_unregister_owner(memory, &owner);
    failed |= memory->connect.device_provider_count != 0u ||
        memory->connect.raw_provider_mask != 0u ||
        memory->connect.write_observer_count != 0u || memory->connect.parity != 0u;
    if (raw) failed |= memory->connect.raw_provider_first != LIB_UINT32_MAX;
    x86_core_base_machine_memory_finalize(memory);
    return failed;
}

static lib_bool x86_core_base_test_machine_registration_cacheable(void *owner, lib_u32 physical, lib_size bytes)
{
    return owner != LIB_NULL && physical == 0xa0000u && bytes == 1u;
}

static lib_i32 x86_core_base_test_machine_registration_allocation_failure(void)
{
    const x86_core_base_machine_memory_device_route route = {
        0xa0000u, 1u, {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_FALLBACK, LIB_NULL
    };
    x86_core_base_machine_memory_map map = {0};
    lib_u8 owner = 0x3cu;
    lib_i32 failed;

    if (x86_core_base_machine_memory_allocate_for(&map, 0x10000u) != LIB_STATUS_OK)
        return 1;
    x86_core_base_test_machine_route_fail_on(1u);
    failed = x86_core_base_machine_memory_map_install(&map, &route, 1u,
        LIB_NULL, LIB_NULL, &owner) != LIB_STATUS_NO_MEMORY ||
        x86_core_base_test_machine_route_attempts != 1u ||
        map.connect.device_provider_count != 0u ||
        map.connect.device_provider_capacity != 0u;
    x86_core_base_test_machine_route_fail_on(0u);
    failed |= x86_core_base_machine_memory_map_install(&map, &route, 1u,
        LIB_NULL, LIB_NULL, &owner) != LIB_STATUS_OK ||
        map.connect.device_provider_count != 1u ||
        map.connect.device_providers[0].owner != &owner;
    failed |= x86_core_base_machine_memory_map_bind(&map, &owner, x86_core_base_test_machine_overlay_read,
        x86_core_base_test_machine_registration_cacheable, LIB_NULL) != LIB_STATUS_OK ||
        map.connect.device_providers[0].read_instruction != x86_core_base_test_machine_overlay_read ||
        map.connect.device_providers[0].cache_probe != x86_core_base_test_machine_registration_cacheable;
    x86_core_base_machine_memory_unregister_owner(&map, &owner);
    failed |= map.connect.device_provider_count != 0u ||
        x86_core_base_machine_memory_map_install(&map, &route, 1u,
            LIB_NULL, LIB_NULL, &owner) != LIB_STATUS_OK ||
        map.connect.device_providers[0].read_instruction != LIB_NULL ||
        map.connect.device_providers[0].cache_probe != LIB_NULL;
    x86_core_base_machine_memory_finalize(&map);
    return failed;
}

static lib_i32 x86_core_base_test_machine_registration_boundaries(void)
{
    const x86_core_base_machine_memory_alias_config aliases[] = {
        {0x20000u, 0x100u, 16u}, {0x30000u, 0u, 0u}};
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(0x40000u,
        (x86_core_base_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    static const lib_u8 image[4096] = {0x90u};
    lib_i32 failed;

    if (map == LIB_NULL) return 1;
    const x86_core_base_region storage = x86_core_base_machine_memory_map_storage(map);
    failed = !x86_core_base_region_valid(&storage) ||
        x86_core_base_machine_memory_allocate_for(map, LIB_SIZE_MAX) != LIB_STATUS_NO_MEMORY ||
        x86_core_base_machine_memory_map_storage(map).backing != storage.backing ||
        x86_core_base_machine_memory_map_install_aliases(map, aliases, 2u, LIB_TRUE) !=
        LIB_STATUS_INVALID_ARGUMENT || map->connect.mapping_count != 0u ||
        x86_core_base_machine_memory_map_install_aliases(map, aliases, 1u, LIB_TRUE) != LIB_STATUS_OK ||
        map->connect.mapping_count != 1u;
    failed |= x86_core_base_machine_memory_map_install_rom(map, 0x1000u, sizeof(image),
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, image, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_install_rom(map, 0x2000u, 1u,
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL, 0x1000u) != LIB_STATUS_OK ||
        map->connect.device_provider_count != 2u ||
        map->immutable_rom_mappings[0].allocation == LIB_NULL ||
        map->immutable_rom_mappings[1].allocation != LIB_NULL ||
        map->immutable_rom_mappings[1].image != map->immutable_rom_mappings[0].image ||
        (lib_pointer_to_uptr(map->immutable_rom_mappings[0].image) & 4095u) != 0u;
    failed |= x86_core_base_machine_memory_map_page(map, 0u).backing != 0u ||
        x86_core_base_machine_memory_enable_parity(map, 4096u,
            x86_core_base_test_machine_registration_fault, map) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_register_write_observer(map, &x86_core_base_test_machine_all_writes,
            map) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(map);
    const x86_core_base_region rom = x86_core_base_machine_memory_map_page(map, 0x1000u);
    const x86_core_base_region observed = x86_core_base_machine_memory_map_page(map, 0x3000u);
    failed |= rom.writable || rom.backing != lib_pointer_to_uptr(map->immutable_rom_mappings[0].image) ||
        x86_core_base_machine_memory_map_page(map, 0u).backing != 0u ||
        x86_core_base_machine_memory_map_page(map, 0x2000u).backing != 0u ||
        x86_core_base_machine_memory_map_page(map, 0x20000u).backing != 0u ||
        observed.writable || observed.backing != storage.backing + 0x3000u;
    x86_core_base_machine_memory_map_rollback_rom(map, 1u);
    failed |= map->connect.device_provider_count != 1u ||
        map->connect.device_providers[0].owner != &map->immutable_rom_mappings[0];
    x86_core_base_machine_memory_map_destroy(map);
    return failed;
}

static void x86_core_base_test_machine_count_write(void *owner, lib_u32 physical, lib_uptr bytes)
{
    (void)physical;
    (void)bytes;
    ++*(lib_u32 *)owner;
}

static lib_i32 x86_core_base_test_machine_mapping_runs(void)
{
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(0x14a001u,
        (x86_core_base_machine_address_decode){0x110000u, 0x110fffu, 0u}, LIB_NULL, LIB_NULL);
    if (map == LIB_NULL) return 1;
    lib_u32 calls = 0u;
    const x86_core_base_machine_memory_parity_config parity = {4096u, x86_core_base_test_machine_registration_fault};
    const x86_core_base_machine_memory_watch watch = {0xdf001u, 0xdf001u, x86_core_base_test_machine_count_write};
    const x86_core_base_machine_memory_device_route device = {0x63001u, 1u,
        {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL};
    const x86_core_base_machine_memory_alias_config alias = {0x92001u, 0u, 16u};
    lib_i32 failed = x86_core_base_machine_memory_map_install(map, &device, 1u, &watch, &parity, &calls) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_install_aliases(map, &alias, 1u, LIB_TRUE) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(map);

    /* A narrow device may decline the line yet claim a single byte. */
    lib_bool fill;
    lib_u32 address;
    failed |= x86_core_base_machine_memory_query_cpu_cache(map, 0x63004u, LIB_FALSE,
        LIB_TRUE, &address, &fill) != LIB_STATUS_OK || !fill || address != 0x63004u;
    calls = 1u;
    failed |= x86_core_base_machine_memory_query_cpu_cache(map, 0x63004u, LIB_FALSE,
        LIB_TRUE, &address, &fill) != LIB_STATUS_OK || fill;
    calls = 0u;

    /* The very first loan can start on a complete group. */
    failed |= x86_core_base_machine_memory_map_next(map, 0x100000u).bytes != 0x4a000u ||
        map->data.fresh_backing;

    /* Partial device and alias claims leave holes. A watched page remains
     * mapped read-only. The last incomplete page has no direct mapping. */
    const lib_uptr base = map->connect.backing;
    const x86_core_base_region runs[] = {
        {0u, 0x1000u, base, LIB_TRUE, map, LIB_FALSE},
        {0x1000u, 0x62000u, base + 0x1000u, LIB_TRUE, LIB_NULL, LIB_FALSE},
        {0x64000u, 0x2e000u, base + 0x64000u, LIB_TRUE, LIB_NULL, LIB_FALSE},
        {0x93000u, 0x4c000u, base + 0x93000u, LIB_TRUE, LIB_NULL, LIB_FALSE},
        {0xdf000u, 0x1000u, base + 0xdf000u, LIB_FALSE, LIB_NULL, LIB_FALSE},
        {0xe0000u, 0x6a000u, base + 0xe0000u, LIB_TRUE, LIB_NULL, LIB_FALSE}
    };
    lib_u64 cursor = 0u;
    for (lib_size i = 0u; i < sizeof(runs) / sizeof(runs[0]); ++i) {
        const x86_core_base_region run = x86_core_base_machine_memory_map_next(map, cursor);
        failed |= run.address != runs[i].address || run.bytes != runs[i].bytes ||
            run.backing != runs[i].backing || run.writable != runs[i].writable || run.parity_map != runs[i].parity_map;
        cursor = run.address + run.bytes;
    }
    failed |= x86_core_base_machine_memory_map_next(map, cursor).bytes != 0u;
    x86_core_base_machine_memory_map_set_mask(map, 0x10000u);
    failed |= x86_core_base_machine_memory_map_next(map, 0x100000u).bytes != 0x10000u ||
        x86_core_base_machine_memory_map_next(map, 0x110000u).backing != base + 0x100000u;
    x86_core_base_machine_memory_map_destroy(map);
    return failed;
}

static lib_i32 x86_core_base_test_machine_registration_watch(void)
{
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(0x4000u,
        (x86_core_base_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    x86_core_base_machine_memory_watch watch = {0x2000u, 0x1fffu, x86_core_base_test_machine_count_write};
    lib_u32 calls = 0u;
    lib_u16 value = 1u;

    if (map == LIB_NULL) return 1;
    lib_i32 failed = x86_core_base_machine_memory_map_install(map, LIB_NULL, 0u, &watch,
        LIB_NULL, &calls) != LIB_STATUS_INVALID_ARGUMENT;
    watch.first = 0x1fffu;
    watch.last = 0x2000u;
    failed |= x86_core_base_machine_memory_map_install(map, LIB_NULL, 0u, &watch,
        LIB_NULL, &calls) != LIB_STATUS_OK;
    watch.first = 0u;
    x86_core_base_machine_memory_freeze_mappings(map);
    for (lib_u32 page = 0u; page < 4u; ++page) {
        const x86_core_base_region region = x86_core_base_machine_memory_map_page(map, page * 4096u);
        failed |= !region.backing || region.writable != (page == 0u || page == 3u);
    }
    failed |= x86_core_base_machine_memory_write_physical(map, 0x1ffdu,
        lib_pointer_to_uptr(&value), sizeof(value), LIB_TRUE) != LIB_STATUS_OK || calls != 0u;
    failed |= x86_core_base_machine_memory_write_physical(map, 0x1ffeu,
        lib_pointer_to_uptr(&value), sizeof(value), LIB_TRUE) != LIB_STATUS_OK || calls != 1u;
    failed |= x86_core_base_machine_memory_write_physical(map, 0x2000u,
        lib_pointer_to_uptr(&value), sizeof(value), LIB_TRUE) != LIB_STATUS_OK || calls != 2u;
    x86_core_base_machine_memory_map_destroy(map);
    return failed;
}

static lib_status x86_core_base_test_machine_borrowed_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)owner;
    return access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ &&
        bytes <= 4096u - (physical & 4095u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status x86_core_base_test_machine_borrowed_read(void *owner, lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    (void)observe_only;
    if (bytes > 4096u - (physical & 4095u)) return LIB_STATUS_UNSUPPORTED;
    lib_memory_copy(lib_uptr_to_pointer(destination), (lib_u8 *)owner + (physical & 4095u), bytes);
    return LIB_STATUS_OK;
}

static const lib_u8 *x86_core_base_test_machine_borrow_page(void *owner, lib_u32 physical, lib_size bytes)
{
    if (bytes != 4096u || physical == 0xfffe0000u) return LIB_NULL;
    return (lib_u8 *)owner + (physical == 0xfffe1000u ? 1u : 0u);
}

static lib_i32 x86_core_base_test_machine_registration_borrowed_pages(void)
{
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(0x40000u,
        (x86_core_base_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    if (map == LIB_NULL) return 1;
    const x86_core_base_region storage = x86_core_base_machine_memory_map_storage(map);
    void *owner = lib_uptr_to_pointer(storage.backing);
    const x86_core_base_machine_memory_device_callbacks callbacks = {
        x86_core_base_test_machine_borrowed_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_borrowed_query};
    const x86_core_base_machine_memory_device_route routes[] = {
        {0x10000u, 4096u, callbacks, X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_OVERLAY, LIB_NULL},
        {0xfffe0000u, 0x20000u, callbacks, X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY, LIB_NULL},
        {0xe0000u, 4096u, callbacks, X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT, LIB_NULL}
    };
    const x86_core_base_machine_memory_device_route partial = {
        0xffff1001u, 1u, {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY, LIB_NULL};
    lib_u8 other = 1u;
    lib_i32 failed = x86_core_base_machine_memory_map_install(map, &partial, 1u, LIB_NULL,
        LIB_NULL, &other) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_install(map, routes, 3u, LIB_NULL, LIB_NULL, owner) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_bind(map, owner, LIB_NULL, LIB_NULL, x86_core_base_test_machine_borrow_page) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(map);
    const x86_core_base_region reset = x86_core_base_machine_memory_map_page(map, 0xfffff000u);
    const x86_core_base_region low = x86_core_base_machine_memory_map_page(map, 0xe0000u);
    failed |= reset.backing != storage.backing || reset.writable ||
        low.backing != storage.backing || low.writable ||
        x86_core_base_machine_memory_map_page(map, 0x10000u).backing != 0u ||
        x86_core_base_machine_memory_map_page(map, 0xfffe0000u).backing != 0u ||
        x86_core_base_machine_memory_map_page(map, 0xfffe1000u).backing != 0u ||
        x86_core_base_machine_memory_map_page(map, 0xffff1000u).backing != 0u;
    x86_core_base_machine_memory_map_destroy(map);
    return failed;
}

static lib_status x86_core_base_test_machine_page_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)bytes;
    if (physical == 0x5000u) return LIB_STATUS_IO_ERROR;
    if (physical == 0x8000u && access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE)
        return LIB_STATUS_UNSUPPORTED;
    if (physical == 0x4000u && access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE)
        return LIB_STATUS_OK;
    return *(lib_u8 *)owner ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_i32 x86_core_base_test_machine_registration_cpu_pages(lib_bool ram)
{
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(0x10000u,
        (x86_core_base_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    if (map == LIB_NULL) return 1;
    const x86_core_base_region storage = x86_core_base_machine_memory_map_storage(map);
    lib_u8 *data = lib_uptr_to_pointer(storage.backing);
    lib_u32 calls = 0u;
    lib_u8 value = 0u;
    const x86_core_base_machine_memory_watch watch = {0x3001u, 0x3001u, x86_core_base_test_machine_count_write};
    const x86_core_base_machine_memory_device_route window = {0x2000u, 0x7000u,
        {x86_core_base_test_machine_borrowed_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_page_query},
        ram ? X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_RAM_OVERLAY :
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_PAGE_OVERLAY, LIB_NULL};
    const x86_core_base_machine_memory_alias_config alias = {0x6000u, 0x1000u, 4096u};
    const x86_core_base_machine_memory_device_route other = {0x7001u, 1u,
        {x86_core_base_test_machine_overlay_read, x86_core_base_test_machine_overlay_write, x86_core_base_test_machine_overlay_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL};
    lib_i32 failed = x86_core_base_machine_memory_map_install(map, &window, 1u, LIB_NULL,
        LIB_NULL, data) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_install(map, &other, 1u, &watch, LIB_NULL, &calls) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_install_aliases(map, &alias, 1u, LIB_TRUE) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_bind(map, data, LIB_NULL, LIB_NULL, x86_core_base_test_machine_borrow_page) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(map);
    const x86_core_base_region plain = x86_core_base_machine_memory_map_page(map, 0x2000u);
    failed |= plain.backing != storage.backing + 0x2000u || !plain.writable ||
        x86_core_base_machine_memory_map_page(map, 0x3000u).writable ||
        x86_core_base_machine_memory_map_page(map, 0x4000u).writable ||
        x86_core_base_machine_memory_map_page(map, 0x5000u).backing != 0u ||
        x86_core_base_machine_memory_map_page(map, 0x6000u).backing != 0u ||
        x86_core_base_machine_memory_map_page(map, 0x7000u).backing != 0u;
    data[0x2000u] = 23u;
    data[0] = 42u;
    x86_core_base_machine_memory_clear_page_routes(map);
    const x86_core_base_region active = x86_core_base_machine_memory_map_page(map, 0x2000u);
    failed |= active.backing != storage.backing || active.writable != ram ||
        x86_core_base_machine_memory_map_page(map, 0x3000u).writable ||
        x86_core_base_machine_memory_map_page(map, 0x8000u).writable ||
        x86_core_base_machine_memory_read_instruction_physical(map, 0x2000u,
            lib_pointer_to_uptr(&value), 1u) != LIB_STATUS_OK || value != 42u ||
        x86_core_base_machine_memory_read_physical(map, 0x2000u,
            lib_pointer_to_uptr(&value), 1u, LIB_FALSE) != LIB_STATUS_OK || value != 23u;
    if (active.writable) {
        *(lib_u8 *)lib_uptr_to_pointer(active.backing + 1u) = 77u;
        failed |= data[1] != 77u || data[0x2001u] != 0u;
        lib_u32 old;
        lib_size bytes;
        failed |= x86_core_base_machine_memory_map_move(map, data, 0x1000u, 4096u, &old, &bytes)
                != LIB_STATUS_OK || old != 0x2000u || bytes != window.bytes ||
            x86_core_base_machine_memory_map_page(map, 0x1000u).backing != storage.backing ||
            x86_core_base_machine_memory_map_page(map, 0x2000u).backing != plain.backing;
        failed |= x86_core_base_machine_memory_map_move(map, data, 0u, 0u, &old, &bytes)
                != LIB_STATUS_OK || old != 0x1000u || bytes != 4096u ||
            x86_core_base_machine_memory_map_page(map, 0x1000u).backing != storage.backing + 0x1000u;
    }
    data[0] = 0u;
    x86_core_base_machine_memory_clear_page_routes(map);
    failed |= x86_core_base_machine_memory_map_page(map, 0x2000u).backing != plain.backing;
    x86_core_base_machine_memory_map_destroy(map);

    /* A snoop still needs every store. Parity and a masked address
     * disallow this shortcut even when the whole provider declines. */
    map = x86_core_base_machine_memory_map_create(0x10000u,
        (x86_core_base_machine_address_decode){0u, LIB_UINT32_MAX, 0u}, x86_core_base_test_machine_count_write, &calls);
    if (map == LIB_NULL) return 1;
    const x86_core_base_machine_memory_parity_config parity = {0x3000u, x86_core_base_test_machine_registration_fault};
    data = lib_uptr_to_pointer(x86_core_base_machine_memory_map_storage(map).backing);
    failed |= x86_core_base_machine_memory_map_install(map, &window, 1u, LIB_NULL,
        &parity, data) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(map);
    const x86_core_base_region snooped = x86_core_base_machine_memory_map_page(map, 0x3000u);
    failed |= x86_core_base_machine_memory_map_page(map, 0x2000u).backing != 0u ||
        snooped.backing != lib_pointer_to_uptr(data + 0x3000u) || snooped.writable ||
        x86_core_base_machine_memory_write_physical(map, 0x3000u,
            lib_pointer_to_uptr(&value), 1u, LIB_TRUE) != LIB_STATUS_OK || calls != 1u;
    x86_core_base_machine_memory_map_set_mask(map, 0x2000u);
    failed |= x86_core_base_machine_memory_map_page(map, 0x3000u).backing != 0u;
    x86_core_base_machine_memory_map_destroy(map);
    return failed;
}

/* Before the first reset, DMA and either form of loan may have
 * changed initially zero storage. A retained pointer can write again. */
static lib_i32 x86_core_base_test_machine_initial_reset(void)
{
    const x86_core_base_machine_address_decode decode = {0u, LIB_UINT32_MAX, 0u};
    const lib_u8 value = 0x55u;
    lib_i32 failed = 0;

    enum { untouched, cpu_write, dma_write, storage_loan, page_loan };
    for (lib_u32 route = untouched; route <= page_loan; ++route) {
        x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(
            0x1000u, decode, LIB_NULL, LIB_NULL);
        if (map == LIB_NULL) return 1;
        x86_core_base_machine_memory_freeze_mappings(map);
        lib_u8 *data = lib_uptr_to_pointer(map->connect.backing);
        failed |= !map->data.fresh_backing || data[0] != 0u;
        if (route == cpu_write || route == dma_write)
            failed |= x86_core_base_machine_memory_write_physical(map, 0u,
                lib_pointer_to_uptr(&value), 1u, route == cpu_write) != LIB_STATUS_OK;
        if (route >= storage_loan) {
            const x86_core_base_region loan = route == storage_loan ?
                x86_core_base_machine_memory_map_storage(map) :
                x86_core_base_machine_memory_map_page(map, 0u);
            failed |= !loan.writable || loan.backing != map->connect.backing;
            data[0] = value;
        }
        failed |= data[0] != (route == untouched ? 0u : value);
        failed |= map->data.fresh_backing != (route == untouched);
        x86_core_base_machine_memory_reset(map);
        failed |= map->data.fresh_backing || data[0] != 0u;
        data[0] = value;
        x86_core_base_machine_memory_reset(map);
        failed |= data[0] != 0u;
        x86_core_base_machine_memory_map_destroy(map);
    }
    return failed;
}

lib_i32 main(void)
{
    lib_i32 failed = x86_core_base_test_machine_initial_reset() || x86_core_base_test_machine_mapping_runs() ||
        x86_core_base_test_machine_registration_growth_and_priority() ||
        x86_core_base_test_machine_registration_mixed_tiers() || x86_core_base_test_machine_registration_matching_capacity() ||
        x86_core_base_test_machine_registration_standard_transaction() || x86_core_base_test_machine_registration_allocation_failure() ||
        x86_core_base_test_machine_registration_boundaries() || x86_core_base_test_machine_registration_watch() || x86_core_base_test_machine_registration_borrowed_pages() ||
        x86_core_base_test_machine_registration_cpu_pages(LIB_FALSE) || x86_core_base_test_machine_registration_cpu_pages(LIB_TRUE);

    for (lib_u32 mode = 0u; mode < 5u; ++mode)
        failed |= x86_core_base_test_machine_registration_atomicity(mode, LIB_FALSE) || x86_core_base_test_machine_registration_atomicity(mode, LIB_TRUE);
    return failed;
}
