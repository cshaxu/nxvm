#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/port_map_words_interface.h"
#include "lib/types/file_interface.h"
#include "x86-core-base/machine/port_map.h"
#include "route_allocation.h"

#define lib_allocate_zero x86_core_base_test_machine_route_allocate_zero
#include "x86-core-base/machine/port_map.c"
#undef lib_allocate_zero

typedef struct x86_core_base_test_machine_port_probe {
    lib_u32 value;
    lib_u64 read_tick;
    lib_u32 reads;
    lib_bool inconsistent_tick;
    lib_u8 write_bytes;
    lib_u32 writes;
} x86_core_base_test_machine_port_probe;

static lib_status x86_core_base_test_machine_port_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    x86_core_base_test_machine_port_probe *state = (x86_core_base_test_machine_port_probe *)owner;

    (void)port;
    if (state == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (state->reads != 0u && state->read_tick != tick)
        state->inconsistent_tick = LIB_TRUE;
    state->read_tick = tick;
    ++state->reads;
    *out_value = state->value;
    return LIB_STATUS_OK;
}

static lib_status x86_core_base_test_machine_port_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_base_test_machine_port_probe *state = (x86_core_base_test_machine_port_probe *)owner;

    (void)port;
    if (state == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    state->value = value;
    state->write_bytes = access_bytes;
    ++state->writes;
    return LIB_STATUS_OK;
}

static lib_bool x86_core_base_test_machine_probe_words(void *owner, lib_u8 *destination, lib_u32 count)
{
    destination[0] = (lib_u8)((x86_core_base_test_machine_port_probe *)owner)->value;
    destination[1] = (lib_u8)count;
    return LIB_TRUE;
}

static lib_i32 x86_core_base_test_machine_port_read_time(void)
{
    lib_u32 read_value = 0u;
    x86_core_base_machine_port_map ports = {0};
    x86_core_base_test_machine_port_probe lane = {.value = 0x5au};
    x86_core_base_test_machine_port_probe contributor = {.value = 0x80u};
    const x86_core_base_machine_port_route bank = {
        .address = 0x100u, .read = x86_core_base_test_machine_port_read,
        .write = x86_core_base_test_machine_port_write, .owner = &lane,
        .byte_lane_end = 0x104u
    };
    const x86_core_base_machine_port_route wired_or = {
        .address = 0x100u, .read = x86_core_base_test_machine_port_read, .owner = &contributor,
        .wired_or_read = LIB_TRUE
    };
    const x86_core_base_machine_port_route unsplit = {
        .address = 0x200u, .write = x86_core_base_test_machine_port_write, .owner = &contributor
    };
    const lib_u64 tick = 0x100000003ull;
    lib_i32 failed;

    failed = x86_core_base_machine_port_map_install(&ports, &bank, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_port_map_install(&ports, &wired_or, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_port_map_install(&ports, &unsplit, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_port_map_read(&ports, 0x100u, 4u, tick, &read_value) !=
            LIB_STATUS_OK || read_value != 0x5a5a5adau ||
        lane.reads != 4u || contributor.reads != 1u ||
        lane.read_tick != tick || contributor.read_tick != tick ||
        lane.inconsistent_tick || contributor.inconsistent_tick;
    lib_u8 data[2] = {0};
    x86_core_base_machine_port_route plain = {.address = 0x101u, .read = x86_core_base_test_machine_port_read, .owner = &lane};
    failed |= x86_core_base_machine_port_map_install(&ports, &plain, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_port_map_bind_words(&ports, plain.address, &lane, x86_core_base_test_machine_probe_words) != LIB_STATUS_OK ||
        !x86_core_base_machine_port_map_read_words(&ports, plain.address, data, 1u) ||
        data[0] != lane.value || data[1] != 1u;
    plain.owner = &contributor;
    plain.wired_or_read = LIB_TRUE;
    failed |= x86_core_base_machine_port_map_install(&ports, &plain, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_port_map_read_words(&ports, plain.address, data, 1u);
    lane.reads = contributor.reads = 0u;
    failed |= x86_core_base_machine_port_map_read(&ports, 0x100u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
        read_value != 0xdau ||
        lane.read_tick != 0u || contributor.read_tick != 0u;
    for (lib_u8 bytes = 1u; bytes <= 4u; bytes *= 2u) {
        const lib_u32 prior_writes = contributor.writes;

        read_value = 0x44332211u;
        failed |= x86_core_base_machine_port_map_write(&ports,
            0x200u, bytes, read_value) != LIB_STATUS_OK ||
            contributor.write_bytes != bytes ||
            contributor.writes != prior_writes + 1u ||
            contributor.value != 0x44332211u;
    }
    read_value = 0x44332211u;
    failed |= x86_core_base_machine_port_map_write(&ports, 0x100u,
        4u, read_value) != LIB_STATUS_OK || lane.write_bytes != 1u ||
        lane.writes != 4u || lane.value != 0x44u;
    x86_core_base_machine_port_map_finalize(&ports);
    return failed;
}

static lib_i32 x86_core_base_test_machine_port_allocation_prefixes(void)
{
    lib_u32 read_value = 0u;
    static const lib_size counts[] = {2u, 3u, 7u, 8u, 15u, 18u, 19u, 27u, 22u,
        113u, 120u, 61u};
    x86_core_base_machine_port_route routes[120];
    x86_core_base_test_machine_port_probe sentinel = {.value = 0x5au};
    x86_core_base_test_machine_port_probe candidate = {.value = 0xa5u};
    const x86_core_base_machine_port_route existing = {
        .address = 0x80u, .read = x86_core_base_test_machine_port_read, .owner = &sentinel
    };
    lib_i32 failed = 0;

    for (lib_size index = 0u; index < sizeof(routes) / sizeof(routes[0]); ++index) {
        /* Mix collisions with distinct buckets in the same rollback. */
        const lib_size group = index / 2u;
        const lib_size offset = (index % 2u) != 0u ? group + 1u : 0u;

        routes[index] = (x86_core_base_machine_port_route){
            .address = (lib_u16)(0x100u + group * 256u + offset),
            .write = x86_core_base_test_machine_port_write, .owner = &candidate
        };
    }
    for (lib_size variant = 0u; variant < sizeof(counts) / sizeof(counts[0]); ++variant) {
        const lib_size count = counts[variant];

        for (lib_size fail_at = 1u; fail_at <= count; ++fail_at) {
            x86_core_base_machine_port_map storage = {0};
            x86_core_base_machine_port_map *port = &storage;

            failed |= x86_core_base_machine_port_map_install(port, &existing, 1u) != LIB_STATUS_OK;
            x86_core_base_test_machine_route_fail_on(fail_at);
            failed |= x86_core_base_machine_port_map_install(port, routes, count) != LIB_STATUS_NO_MEMORY ||
                x86_core_base_test_machine_route_attempts != fail_at ||
                x86_core_base_machine_port_map_read(port, 0x80u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
                read_value != 0x5au;
            for (lib_size index = 0u; index < count; ++index)
                failed |= x86_core_base_machine_port_map_has_write(port, routes[index].address);
            x86_core_base_test_machine_route_fail_on(count + 1u);
            failed |= x86_core_base_machine_port_map_install(port, routes, count) != LIB_STATUS_OK ||
                x86_core_base_test_machine_route_attempts != count;
            x86_core_base_test_machine_route_fail_on(0u);
            for (lib_size index = 0u; index < count; ++index)
                failed |= !x86_core_base_machine_port_map_has_write(port, routes[index].address);
            x86_core_base_machine_port_map_remove(port, &candidate);
            failed |= x86_core_base_machine_port_map_read(port, 0x80u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
                read_value != 0x5au;
            for (lib_size index = 0u; index < count; ++index)
                failed |= x86_core_base_machine_port_map_has_write(port, routes[index].address);
            x86_core_base_machine_port_map_finalize(port);
        }
    }
    return failed;
}

static lib_i32 x86_core_base_test_machine_port_independent(void)
{
    lib_u32 read_value = 0u;
    x86_core_base_machine_port_map first = {0}, second = {0};
    x86_core_base_test_machine_port_probe first_state = {.value = 0x12u};
    x86_core_base_test_machine_port_probe second_state = {.value = 0x34u};
    const x86_core_base_machine_port_route first_route = {
        .address = 0x61u, .read = x86_core_base_test_machine_port_read, .owner = &first_state
    };
    const x86_core_base_machine_port_route second_route = {
        .address = 0x61u, .read = x86_core_base_test_machine_port_read, .owner = &second_state
    };
    lib_i32 failed;

    failed = x86_core_base_machine_port_map_install(&first, &first_route, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_port_map_install(&second, &second_route, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_port_map_read(&first, 0x61u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
        read_value != 0x12u ||
        x86_core_base_machine_port_map_read(&second, 0x61u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
        read_value != 0x34u;
    x86_core_base_machine_port_map_finalize(&first);
    failed |= x86_core_base_machine_port_map_read(&second, 0x61u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
        read_value != 0x34u;
    x86_core_base_machine_port_map_finalize(&second);
    return failed;
}

static lib_i32 x86_core_base_test_machine_port_wired_bucket_rollback(void)
{
    lib_u32 read_value = 0u;
    x86_core_base_machine_port_map storage = {0};
    x86_core_base_test_machine_port_probe base = {.value = 1u}, wired = {.value = 2u}, collision = {.value = 4u};
    x86_core_base_test_machine_port_probe rejected = {.value = 8u};
    const x86_core_base_machine_port_route routes[] = {
        {.address = 0x61u, .read = x86_core_base_test_machine_port_read, .owner = &base},
        {.address = 0x61u, .read = x86_core_base_test_machine_port_read, .owner = &wired,
            .wired_or_read = LIB_TRUE},
        {.address = 0x161u, .read = x86_core_base_test_machine_port_read, .owner = &collision}
    };
    const x86_core_base_machine_port_route failed_batch[] = {
        {.address = 0x161u, .read = x86_core_base_test_machine_port_read, .owner = &rejected,
            .wired_or_read = LIB_TRUE},
        {.address = 0x61u, .write = x86_core_base_test_machine_port_write, .owner = &rejected}
    };
    x86_core_base_machine_port_map *port = &storage;

    lib_i32 failed = x86_core_base_machine_port_map_install(port, routes, 3u) != LIB_STATUS_OK;
    x86_core_base_test_machine_route_fail_on(2u);
    failed |= x86_core_base_machine_port_map_install(port, failed_batch, 2u) != LIB_STATUS_NO_MEMORY ||
        x86_core_base_machine_port_map_read(port, 0x61u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
        read_value != 3u ||
        x86_core_base_machine_port_map_read(port, 0x161u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
        read_value != 4u || rejected.reads != 0u;
    x86_core_base_test_machine_route_fail_on(0u);
    x86_core_base_machine_port_map_remove(port, &base);
    failed |= x86_core_base_machine_port_map_read(port, 0x61u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
        read_value != 2u ||
        x86_core_base_machine_port_map_read(port, 0x161u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
        read_value != 4u;
    x86_core_base_machine_port_map_remove(port, &wired);
    failed |= x86_core_base_machine_port_map_read(port, 0x61u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
        read_value != 0u ||
        x86_core_base_machine_port_map_read(port, 0x161u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
        read_value != 4u;
    x86_core_base_machine_port_map_finalize(port);
    return failed;
}

static lib_status x86_core_base_test_machine_registration_read(void *owner, lib_u16 address, lib_u64 tick,
    lib_u32 *value)
{
    (void)address;
    (void)tick;
    *value = *(lib_u8 *)owner;
    return LIB_STATUS_OK;
}

static lib_status x86_core_base_test_machine_registration_write(void *owner, lib_u16 address,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    (void)address;
    *(lib_u8 *)owner = (lib_u8)value;
    return LIB_STATUS_OK;
}

static lib_i32 x86_core_base_test_machine_port_registration_atomicity(void)
{
    lib_u32 read_value = 0u;
    lib_i32 failed = 0;

    for (lib_size fail_at = 1u; fail_at <= 9u; ++fail_at) {
        x86_core_base_machine_port_map storage = {0};
        x86_core_base_machine_port_map *port = &storage;
        lib_u8 sentinel = 0x5au;
        lib_u8 owner = 0x3cu;
        const x86_core_base_machine_port_route saved = {
            0x80u, x86_core_base_test_machine_registration_read, x86_core_base_test_machine_registration_write, &sentinel, LIB_FALSE, 0u
        };
        const x86_core_base_machine_port_route routes[] = {
            {0x100u, x86_core_base_test_machine_registration_read, x86_core_base_test_machine_registration_write, &owner, LIB_FALSE, 0u},
            {0x101u, x86_core_base_test_machine_registration_read, x86_core_base_test_machine_registration_write, &owner, LIB_FALSE, 0u},
            {0x102u, x86_core_base_test_machine_registration_read, x86_core_base_test_machine_registration_write, &owner, LIB_FALSE, 0u},
            {0x103u, x86_core_base_test_machine_registration_read, x86_core_base_test_machine_registration_write, &owner, LIB_FALSE, 0u}
        };
        const lib_bool exhausted = fail_at <= 8u;

        failed |= x86_core_base_machine_port_map_install(port, &saved, 1u) != LIB_STATUS_OK;
        x86_core_base_test_machine_route_fail_on(fail_at);
        failed |= x86_core_base_machine_port_map_install(port, routes, 4u) !=
                (exhausted ? LIB_STATUS_NO_MEMORY : LIB_STATUS_OK) ||
            x86_core_base_test_machine_route_attempts != (exhausted ? fail_at : 8u) ||
            x86_core_base_machine_port_map_read(port, 0x80u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
            read_value != sentinel;
        for (lib_size index = 0u; index < 4u; ++index)
            failed |= x86_core_base_machine_port_map_has_read(port, routes[index].address) != !exhausted ||
                x86_core_base_machine_port_map_has_write(port, routes[index].address) != !exhausted;
        x86_core_base_test_machine_route_fail_on(0u);
        if (exhausted)
            failed |= x86_core_base_machine_port_map_install(port, routes, 4u) != LIB_STATUS_OK;
        x86_core_base_machine_port_map_remove(port, &owner);
        for (lib_size index = 0u; index < 4u; ++index)
            failed |= x86_core_base_machine_port_map_has_read(port, routes[index].address) ||
                x86_core_base_machine_port_map_has_write(port, routes[index].address);
        /* A conflicting route must not poison later registrations. */
        const x86_core_base_machine_port_route conflict = {
            .address = 0x80u, .write = x86_core_base_test_machine_registration_write, .owner = &owner
        };
        failed |= x86_core_base_machine_port_map_install(port, &conflict, 1u) != LIB_STATUS_INVALID_STATE ||
            x86_core_base_machine_port_map_install(port, routes, 4u) != LIB_STATUS_OK ||
            x86_core_base_machine_port_map_read(port, 0x80u, 1u, 0u, &read_value) != LIB_STATUS_OK ||
            read_value != sentinel;
        x86_core_base_machine_port_map_finalize(port);
    }
    return failed;
}


static const x86_core_base_machine_port_provider x86_core_base_test_machine_port_pair = {
    x86_core_base_test_machine_port_read, x86_core_base_test_machine_port_write
};

static lib_i32 x86_core_base_test_machine_port_range_failure(void)
{
    x86_core_base_machine_port_map map = {0};
    x86_core_base_test_machine_port_probe probe = {0};

    x86_core_base_test_machine_route_fail_on(3u);
    lib_i32 failed = x86_core_base_machine_port_map_register_range(&map, 0xe0u, 0xe1u,
        &x86_core_base_test_machine_port_pair, &probe) != LIB_STATUS_NO_MEMORY ||
        x86_core_base_machine_port_map_has_read(&map, 0xe0u) || x86_core_base_machine_port_map_has_write(&map, 0xe0u) ||
        x86_core_base_machine_port_map_has_read(&map, 0xe1u) || x86_core_base_machine_port_map_has_write(&map, 0xe1u);
    x86_core_base_test_machine_route_fail_on(0u);
    failed |= x86_core_base_machine_port_map_register_range(&map, 0xe0u, 0xe1u,
        &x86_core_base_test_machine_port_pair, &probe) != LIB_STATUS_OK;
    x86_core_base_machine_port_map_finalize(&map);
    return failed;
}

static lib_i32 x86_core_base_test_machine_port_rebind(void)
{
    x86_core_base_machine_port_map map = {0};
    x86_core_base_test_machine_port_probe a = {0}, b = {.value = 4u};
    const x86_core_base_machine_port_route extra = {
        .address = 0x1f7u, .read = x86_core_base_test_machine_port_read, .owner = &b, .wired_or_read = LIB_TRUE
    };
    lib_u32 v = 0u;
    lib_i32 failed = x86_core_base_machine_port_map_register_range(&map, 0x1f7u, 0x1f7u, &x86_core_base_test_machine_port_pair, &a) ||
        x86_core_base_machine_port_map_write(&map, 0x1f7u, 1u, 2u) ||
        x86_core_base_machine_port_map_read(&map, 0x1f7u, 1u, 0u, &v) || v != 2u ||
        x86_core_base_machine_port_map_install(&map, &extra, 1u) ||
        x86_core_base_machine_port_map_read(&map, 0x1f7u, 1u, 0u, &v) || v != 6u ||
        x86_core_base_machine_port_map_read(&map, 0xc0f7u, 1u, 0u, &v) || v != 0u ||
        x86_core_base_machine_port_map_read(&map, 0x1f7u, 1u, 0u, &v) || v != 6u;
    x86_core_base_machine_port_map_remove(&map, &a);
    failed |= x86_core_base_machine_port_map_register_range(&map, 0x1f7u, 0x1f7u, &x86_core_base_test_machine_port_pair, &b) ||
        x86_core_base_machine_port_map_write(&map, 0x1f7u, 1u, 8u) ||
        x86_core_base_machine_port_map_read(&map, 0x1f7u, 1u, 0u, &v) || v != 8u ||
        a.reads != 3u || a.writes != 1u || b.writes != 1u || b.reads != 4u;
    x86_core_base_machine_port_map_finalize(&map);
    return failed;
}

lib_i32 main(void)
{
    if (x86_core_base_test_machine_port_read_time() || x86_core_base_test_machine_port_allocation_prefixes() ||
        x86_core_base_test_machine_port_wired_bucket_rollback() || x86_core_base_test_machine_port_independent() ||
        x86_core_base_test_machine_port_rebind() || x86_core_base_test_machine_port_range_failure() || x86_core_base_test_machine_port_registration_atomicity()) return 1;
    lib_c_printf("PORT-READ-TIMESTAMP:OK\n");
    lib_c_printf("PORT-WRITE-WIDTH:OK\n");
    return 0;
}
