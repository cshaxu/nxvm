#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/port_map_words_interface.h"
/* Copyright 2012-2014 Neko. */

#include "x86-core-base/machine/port_map.h"

struct x86_core_base_machine_port_map_entry {
    lib_u16 port_id;
    lib_bool write;
    lib_bool wired_or;
    lib_u16 byte_lane_end;
    /* Only the current bucket head publishes whether any link is wired-OR. */
    lib_bool bucket_has_wired_or;
    x86_core_base_machine_port_read_provider read_provider;
    x86_core_base_machine_port_write_provider write_provider;
    x86_core_base_machine_read_words read_words;
    void *owner;
    x86_core_base_machine_port_map_entry *next;
};

static x86_core_base_machine_port_map_entry *x86_core_base_machine_port_map_find_provider(
    const x86_core_base_machine_port_map *port, lib_u16 port_id, lib_bool write)
{
    x86_core_base_machine_port_map_entry *entry;

    for (entry = port->buckets[port_id % X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT];
         entry != LIB_NULL; entry = entry->next) {
        if (entry->port_id == port_id && entry->write == write && !entry->wired_or) return entry;
    }
    return LIB_NULL;
}

/* Only cache a primary route, never its result. Installation cannot replace
 * an existing primary. Contributions are still read from the live bucket. */
static x86_core_base_machine_port_map_entry *x86_core_base_machine_transfer_route(x86_core_base_machine_port_map *map,
    lib_u16 port, lib_bool write)
{
    x86_core_base_machine_port_map_entry **slot = &map->last[write ? 1 : 0][port % X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT];
    if (!*slot || (*slot)->port_id != port)
        *slot = x86_core_base_machine_port_map_find_provider(map, port, write);
    return *slot;
}

static lib_status x86_core_base_machine_port_map_add_provider(x86_core_base_machine_port_map *port,
    lib_u16 port_id, lib_bool write,
    x86_core_base_machine_port_read_provider read_provider,
    x86_core_base_machine_port_write_provider write_provider, void *owner,
    lib_bool wired_or, lib_u16 byte_lane_end)
{
    x86_core_base_machine_port_map_entry *entry;

    entry = x86_core_base_machine_port_map_find_provider(port, port_id, write);
    /* Contributors need an existing reader. Ordinary routes require a free slot. */
    if (wired_or ? entry == LIB_NULL : entry != LIB_NULL) {
        return LIB_STATUS_INVALID_STATE;
    }
    entry = (x86_core_base_machine_port_map_entry *)lib_allocate_zero(1u, sizeof(*entry));
    if (entry == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    entry->port_id = port_id;
    entry->write = write;
    entry->wired_or = wired_or;
    entry->byte_lane_end = byte_lane_end;
    entry->read_provider = read_provider;
    entry->write_provider = write_provider;
    entry->owner = owner;
    entry->next = port->buckets[port_id % X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT];
    entry->bucket_has_wired_or = wired_or ||
        (entry->next != LIB_NULL && entry->next->bucket_has_wired_or);
    port->buckets[port_id % X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT] = entry;
    return LIB_STATUS_OK;
}

static lib_bool x86_core_base_machine_port_map_access_valid(const x86_core_base_machine_port_map *map,
    lib_u16 address, lib_u8 bytes)
{
    return map != LIB_NULL && (bytes == 1u || bytes == 2u || bytes == 4u) &&
        (lib_u32)address + bytes <= X86_CORE_BASE_MACHINE_PORT_COUNT;
}

lib_status x86_core_base_machine_port_map_bind_words(x86_core_base_machine_port_map *map, lib_u16 port,
    void *owner, x86_core_base_machine_read_words read)
{
    x86_core_base_machine_port_map_entry *entry = x86_core_base_machine_port_map_find_provider(map, port, LIB_FALSE);
    if (!entry || entry->owner != owner || entry->byte_lane_end || entry->read_words)
        return LIB_STATUS_INVALID_STATE;
    entry->read_words = read;
    return LIB_STATUS_OK;
}

lib_bool x86_core_base_machine_port_map_read_words(x86_core_base_machine_port_map *map, lib_u16 port,
    lib_u8 *destination, lib_u32 count)
{
    const x86_core_base_machine_port_map_entry *head = map->buckets[port % X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT];
    if (!head || head->bucket_has_wired_or) return LIB_FALSE;
    const x86_core_base_machine_port_map_entry *entry = x86_core_base_machine_transfer_route(map, port, LIB_FALSE);
    return entry && entry->read_words && entry->read_words(entry->owner, destination, count);
}

lib_status x86_core_base_machine_port_map_read(x86_core_base_machine_port_map *port,
    lib_u16 port_id, lib_u8 bytes, lib_u64 tick, lib_u32 *latch)
{
    x86_core_base_machine_port_map_entry *provider;
    lib_u32 value = 0u;

    if (latch == LIB_NULL || !x86_core_base_machine_port_map_access_valid(port, port_id, bytes))
        return LIB_STATUS_INVALID_ARGUMENT;
    provider = x86_core_base_machine_transfer_route(port, port_id, LIB_FALSE);
    if (provider != LIB_NULL) {
        if (bytes > 1u && (lib_u32)port_id + bytes <= provider->byte_lane_end) {
            for (lib_u8 lane = 0u; lane < bytes; ++lane) {
                lib_u32 byte = 0u;
                lib_status status = provider->read_provider(provider->owner,
                    (lib_u16)(port_id + lane), tick, &byte);
                if (status != LIB_STATUS_OK) return status;
                value |= (byte & 0xffu) << (lane * 8u);
            }
        } else {
            value = *latch;
            lib_status status = provider->read_provider(provider->owner,
                port_id, tick, &value);
            if (status != LIB_STATUS_OK) return status;
        }
    }
    provider = port->buckets[port_id % X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT];
    if (provider != LIB_NULL && !provider->bucket_has_wired_or) provider = LIB_NULL;
    for (; provider != LIB_NULL; provider = provider->next) {
        lib_u32 contribution = 0u;
        lib_status status;

        if (provider->port_id != port_id || !provider->wired_or) continue;
        status = provider->read_provider(provider->owner, port_id, tick, &contribution);
        if (status != LIB_STATUS_OK) return status;
        value |= contribution;
    }
    *latch = value;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_port_map_write(x86_core_base_machine_port_map *port,
    lib_u16 port_id, lib_u8 bytes, lib_u32 value)
{
    x86_core_base_machine_port_map_entry *provider;

    if (!x86_core_base_machine_port_map_access_valid(port, port_id, bytes))
        return LIB_STATUS_INVALID_ARGUMENT;
    provider = x86_core_base_machine_transfer_route(port, port_id, LIB_TRUE);
    if (provider == LIB_NULL) return LIB_STATUS_OK;
    if (bytes == 1u || (lib_u32)port_id + bytes > provider->byte_lane_end)
        return provider->write_provider(provider->owner, port_id, bytes, value);

    for (lib_u8 lane = 0u; lane < bytes; ++lane) {
        lib_status status = provider->write_provider(provider->owner,
            (lib_u16)(port_id + lane), 1u, (value >> (lane * 8u)) & 0xffu);
        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}

static lib_status x86_core_base_machine_port_map_add_route(x86_core_base_machine_port_map *port,
    const x86_core_base_machine_port_route *route)
{
    lib_status status = LIB_STATUS_OK;

    if (route->read != LIB_NULL) {
        status = x86_core_base_machine_port_map_add_provider(port, route->address, LIB_FALSE,
            route->read, LIB_NULL, route->owner,
            route->wired_or_read, route->byte_lane_end);
    }
    if (status == LIB_STATUS_OK && route->write != LIB_NULL) {
        status = x86_core_base_machine_port_map_add_provider(port, route->address, LIB_TRUE,
            LIB_NULL, route->write, route->owner, LIB_FALSE,
            route->byte_lane_end);
    }
    return status;
}

lib_bool x86_core_base_machine_port_map_has_read(const x86_core_base_machine_port_map *port, lib_u16 port_id)
{
    return port != LIB_NULL && x86_core_base_machine_port_map_find_provider(port, port_id, LIB_FALSE) != LIB_NULL;
}

lib_bool x86_core_base_machine_port_map_has_write(const x86_core_base_machine_port_map *port, lib_u16 port_id)
{
    return port != LIB_NULL && x86_core_base_machine_port_map_find_provider(port, port_id, LIB_TRUE) != LIB_NULL;
}

static void x86_core_base_machine_port_map_release(x86_core_base_machine_port_map *map,
    x86_core_base_machine_port_map_entry *const *saved)
{
    for (lib_size i = 0u; i < X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT; ++i) {
        x86_core_base_machine_port_map_entry *stop = saved == LIB_NULL ? LIB_NULL : saved[i];

        while (map->buckets[i] != stop) {
            x86_core_base_machine_port_map_entry *entry = map->buckets[i];
            map->buckets[i] = entry->next;
            lib_release(entry);
        }
    }
}

void x86_core_base_machine_port_map_finalize(x86_core_base_machine_port_map *map)
{
    if (map == LIB_NULL) return;
    x86_core_base_machine_port_map_release(map, LIB_NULL);
    lib_memory_set(map->last, 0, sizeof(map->last));
}

void x86_core_base_machine_port_map_remove(x86_core_base_machine_port_map *port, const void *owner)
{
    lib_u32 bucket;

    if (port == LIB_NULL || owner == LIB_NULL) return;
    lib_memory_set(port->last, 0, sizeof(port->last));
    for (bucket = 0u; bucket < X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT; ++bucket) {
        x86_core_base_machine_port_map_entry **link = &port->buckets[bucket];
        lib_bool has_wired_or = LIB_FALSE;

        while (*link != LIB_NULL) {
            x86_core_base_machine_port_map_entry *entry = *link;

            if (entry->owner == owner) {
                *link = entry->next;
                lib_release(entry);
            } else {
                has_wired_or |= entry->wired_or;
                link = &entry->next;
            }
        }
        if (port->buckets[bucket] != LIB_NULL)
            port->buckets[bucket]->bucket_has_wired_or = has_wired_or;
    }
}

x86_core_base_machine_port_map *x86_core_base_machine_port_map_create(void)
{
    return lib_allocate_zero(1u, sizeof(x86_core_base_machine_port_map));
}

void x86_core_base_machine_port_map_destroy(x86_core_base_machine_port_map *map)
{
    x86_core_base_machine_port_map_finalize(map);
    lib_release(map);
}

/* Registration only pushes bucket heads. On failure pop exactly this
 * batch, leaving previous owners and wired-OR summaries intact. */
static lib_status x86_core_base_machine_port_map_commit(x86_core_base_machine_port_map *map,
    const x86_core_base_machine_port_route *routes, lib_size count, lib_bool consecutive)
{
    x86_core_base_machine_port_map_entry *saved[X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT];
    x86_core_base_machine_port_route next = routes[0];

    lib_memory_copy(saved, map->buckets, sizeof(saved));
    for (lib_size i = 0u; i < count; ++i) {
        if (consecutive) next.address = (lib_u16)(routes->address + i);
        lib_status status = x86_core_base_machine_port_map_add_route(map,
            consecutive ? &next : &routes[i]);

        if (status != LIB_STATUS_OK) {
            x86_core_base_machine_port_map_release(map, saved);
            return status;
        }
    }
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_port_map_install(x86_core_base_machine_port_map *map,
    const x86_core_base_machine_port_route *routes, lib_size count)
{
    if (map == LIB_NULL || routes == LIB_NULL || count == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_size index = 0u; index < count; ++index) {
        if ((routes[index].read == LIB_NULL && routes[index].write == LIB_NULL) ||
            (routes[index].wired_or_read && routes[index].read == LIB_NULL) ||
            (routes[index].byte_lane_end != 0u &&
                ((lib_u32)routes[index].address + 1u >
                    routes[index].byte_lane_end || routes[index].wired_or_read))) {
            return LIB_STATUS_INVALID_ARGUMENT;
        }
    }
    return x86_core_base_machine_port_map_commit(map, routes, count, LIB_FALSE);
}

lib_status x86_core_base_machine_port_map_register_range(x86_core_base_machine_port_map *map,
    lib_u16 first, lib_u16 last, const x86_core_base_machine_port_provider *provider,
    void *owner)
{
    lib_u32 port;

    if (map == LIB_NULL || provider == LIB_NULL || first > last ||
        (provider->read == LIB_NULL && provider->write == LIB_NULL)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    for (port = first; port <= last; ++port) {
        if ((provider->read != LIB_NULL && x86_core_base_machine_port_map_has_read(
                map, (lib_u16)port)) ||
            (provider->write != LIB_NULL && x86_core_base_machine_port_map_has_write(
                map, (lib_u16)port))) {
            return LIB_STATUS_INVALID_STATE;
        }
    }

    const x86_core_base_machine_port_route range = {
        .address = first, .read = provider->read, .write = provider->write, .owner = owner
    };
    return x86_core_base_machine_port_map_commit(map, &range, (lib_size)last - first + 1u, LIB_TRUE);
}
