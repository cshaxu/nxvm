#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/memory.h"

#define X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_BITS 8u
#define X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_MASK 0xffu
#define X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_RAM 1u
#define X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_ROM 2u
#define X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE 128u

static const x86_core_base_machine_memory_route_page *
x86_core_base_machine_memory_cached_route_page(const x86_core_base_machine_ram_data *cache, lib_u32 key)
{
    if (cache->route_pages[0].key == key) return &cache->route_pages[0];
    return cache->route_pages[1].key == key ? &cache->route_pages[1] : LIB_NULL;
}

/* Index only registration geometry. Live acceptance stays with the provider. */
static lib_u64 x86_core_base_machine_memory_index_page(const x86_core_base_machine_memory_map *ram,
    x86_core_base_machine_ram_data *cache, lib_u32 key)
{
    const lib_u64 first = (lib_u64)(key - 1u) << X86_CORE_BASE_MACHINE_MEMORY_PAGE_SHIFT;
    const lib_u64 last = first + X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES;
    lib_u64 mask = 0u;
    for (lib_uptr i = 0u; i < ram->connect.device_provider_count; ++i) {
        const x86_core_base_machine_memory_device_provider *provider =
            &ram->connect.device_providers[ram->connect.decoded_provider_order[i]];
        if (provider->bytes != 0u && provider->physical_start < last &&
            (lib_u64)provider->physical_start + provider->bytes > first)
            mask |= (lib_u64)1u << i;
    }
    cache->route_pages[1] = cache->route_pages[0];
    cache->route_pages[0] = (x86_core_base_machine_memory_route_page){.mask = mask, .key = key};
    return mask;
}

/* Only registration geometry is indexed. Cross-page spans and unfrozen
 * registrations still admit the complete ordered set. */
static lib_u64 x86_core_base_machine_memory_route_candidates(const x86_core_base_machine_memory_map *ram,
    x86_core_base_machine_ram_data *cache, lib_u32 physical, lib_uptr bytes)
{
    if (ram->connect.mappings_frozen &&
        bytes <= X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES -
            (physical & (X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES - 1u))) {
        const lib_u32 key = (physical >> X86_CORE_BASE_MACHINE_MEMORY_PAGE_SHIFT) + 1u;
        const x86_core_base_machine_memory_route_page *cached =
            x86_core_base_machine_memory_cached_route_page(&ram->data, key);
        if (cached != LIB_NULL) return cached->mask;
        if (cache != LIB_NULL) return x86_core_base_machine_memory_index_page(ram, cache, key);
    }
    const lib_uptr count = ram->connect.device_provider_count;
    return count == 64u ? LIB_UINT64_MAX : ((lib_u64)1u << count) - 1u;
}

static lib_uptr x86_core_base_machine_memory_first_candidate(lib_u64 candidates)
{
#if defined(__GNUC__) || defined(__clang__)
    return (lib_uptr)__builtin_ctzll(candidates);
#else
    lib_uptr index = 0u;
    while ((candidates & 1u) == 0u) {
        ++index;
        candidates >>= 1u;
    }
    return index;
#endif
}

static lib_u32 x86_core_base_machine_memory_decode_address(const x86_core_base_machine_memory_map *ram,
    lib_u32 offset)
{
    if (ram->data.address_clear_mask == 0u ||
        offset < ram->connect.address_decode.first ||
        offset > ram->connect.address_decode.last) return offset;
    return offset & ~ram->data.address_clear_mask;
}

/* A contiguous host copy is valid only while every guest address decodes to
 * the next backing byte. In particular, A20 can wrap inside one access. */
static lib_bool x86_core_base_machine_memory_crosses_decode(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr bytes)
{
    const lib_u32 mask = ram->data.address_clear_mask;
    const lib_u64 last = (lib_u64)physical + bytes - 1u;
    lib_u32 step;

    if (bytes <= 1u || mask == 0u || last > LIB_UINT32_MAX ||
        last < ram->connect.address_decode.first ||
        physical > ram->connect.address_decode.last) return LIB_FALSE;
    step = mask & (~mask + 1u);
    /* Inside one block the cleared bits are constant. Only entering or
     * leaving the decode range can change the address displacement. */
    return (physical ^ (lib_u32)last) >= step ||
        ((physical & mask) != 0u && (physical < ram->connect.address_decode.first ||
            last > ram->connect.address_decode.last));
}

static lib_status x86_core_base_machine_memory_offset(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_u32 decoded, lib_size size, lib_size *out_offset)
{
    lib_size offset;
    lib_uptr index;

    if (ram == LIB_NULL || out_offset == LIB_NULL || ram->connect.backing == 0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    offset = (lib_size)decoded;
    for (index = 0u; index < ram->connect.mapping_count; ++index) {
        const x86_core_base_machine_memory_mapping *mapping = &ram->connect.mappings[index];
        if (physical >= mapping->physical_start &&
            (lib_u64)physical - mapping->physical_start + size <= mapping->bytes) {
            offset = (lib_size)mapping->backing_start +
                (lib_size)((lib_u64)physical - mapping->physical_start);
            break;
        }
    }
    if (offset > ram->connect.installed_bytes ||
        size > ram->connect.installed_bytes - offset) {
        return LIB_STATUS_INTERNAL_ERROR;
    }
    *out_offset = offset;
    return LIB_STATUS_OK;
}

static lib_i32 x86_core_base_machine_memory_access_is_valid(x86_core_base_machine_memory_access access)
{
    return access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ ||
        access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE;
}

static void x86_core_base_machine_memory_note_provider_failure(
    const x86_core_base_machine_memory_device_provider *provider,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access,
    lib_status status)
{
    if (provider == LIB_NULL || provider->failure == LIB_NULL ||
        status == LIB_STATUS_OK || status == LIB_STATUS_UNSUPPORTED) return;
    provider->failure(provider->owner, physical, bytes, access, status);
}

typedef struct {
    lib_bool partial_candidate;
    lib_bool split;
} x86_core_base_machine_memory_span;

static inline lib_status x86_core_base_machine_memory_query_route(
    const x86_core_base_machine_memory_device_provider *provider,
    lib_u32 address, lib_uptr bytes, x86_core_base_machine_memory_access access,
    lib_bool notify_failure,
    const x86_core_base_machine_memory_device_provider **out_provider,
    lib_u32 *out_provider_physical)
{
    const lib_status status = provider->query(provider->owner, address, bytes, access);
    if (status == LIB_STATUS_UNSUPPORTED) return status;
    *out_provider = provider;
    *out_provider_physical = address;
    if (status != LIB_STATUS_OK && notify_failure)
        x86_core_base_machine_memory_note_provider_failure(provider, address, bytes, access, status);
    return status;
}

/* Resolve one frozen physical route.  A provider may decline a range with
 * LIB_STATUS_UNSUPPORTED so a lower registered provider or ordinary RAM owns
 * it; any other query result is terminal. */
static lib_status x86_core_base_machine_memory_route_resolve(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access, lib_bool notify_failure,
    const x86_core_base_machine_memory_device_provider **out_provider,
    lib_u32 *out_provider_physical,
    lib_size *out_offset, lib_bool cpu_access, x86_core_base_machine_ram_data *cache,
    lib_u64 declined, x86_core_base_machine_memory_span *span,
    const x86_core_base_machine_memory_device_provider *known_provider)
{
    lib_uptr index;
    lib_u64 candidates = 0u;
    const x86_core_base_machine_memory_device_provider *provider;
    lib_u32 wrapped;
    lib_status status;
    lib_u64 physical_end, wrapped_end;
    lib_bool partial_alias = LIB_FALSE;

    if (ram == LIB_NULL || out_provider == LIB_NULL ||
        out_provider_physical == LIB_NULL || out_offset == LIB_NULL ||
        bytes == 0u || !x86_core_base_machine_memory_access_is_valid(access) ||
        (notify_failure != LIB_FALSE && notify_failure != LIB_TRUE) ||
        (cpu_access != LIB_FALSE && cpu_access != LIB_TRUE)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (bytes > (lib_u64)LIB_UINT32_MAX + 1u - physical)
        return LIB_STATUS_INTERNAL_ERROR;
    physical_end = (lib_u64)physical + bytes;
    /* The page hint proves identity decode and one whole-page candidate.
     * Its live query still runs in the common candidate loop. */
    if (known_provider != LIB_NULL) {
        wrapped = physical;
        wrapped_end = physical_end;
        provider = known_provider;
        goto query_proved_span;
    }
    /* Raw ranges are immutable between registration-order rebuilds. */
    if (physical >= ram->connect.raw_provider_first)
        candidates = ram->connect.raw_provider_mask & ~declined;
    while (candidates != 0u) {
        index = x86_core_base_machine_memory_first_candidate(candidates);
        candidates &= candidates - 1u;
        provider = &ram->connect.device_providers[index];

        if ((!cpu_access && provider->cpu_only) ||
            physical < provider->physical_start ||
            physical_end - provider->physical_start >
                provider->bytes) continue;
        status = x86_core_base_machine_memory_query_route(provider, physical, bytes, access,
            notify_failure, out_provider, out_provider_physical);
        if (status != LIB_STATUS_UNSUPPORTED) return status;
    }
    /* Only a raw provider may take a word across a decode discontinuity. */
    if (span != LIB_NULL && x86_core_base_machine_memory_crosses_decode(ram, physical, bytes)) {
        span->split = LIB_TRUE;
        return LIB_STATUS_OK;
    }
    wrapped = x86_core_base_machine_memory_decode_address(ram, physical);
    wrapped_end = (lib_u64)wrapped + bytes;
    /* A frozen board RAM alias is a selected physical decode, not an ordinary
     * backing fallback.  It therefore wins over any lower ordinary device
     * route while preserving the raw reset route above. */
    for (index = 0u; index < ram->connect.mapping_count; ++index) {
        const x86_core_base_machine_memory_mapping *mapping = &ram->connect.mappings[index];

        if (physical_end <= mapping->physical_start ||
            physical >= (lib_u64)mapping->physical_start + mapping->bytes) continue;
        if (physical < mapping->physical_start ||
            physical_end - mapping->physical_start > mapping->bytes) {
            if (span == LIB_NULL) continue;
            if (!mapping->selected) {
                partial_alias = LIB_TRUE;
                continue;
            }
            span->split = LIB_TRUE;
            return LIB_STATUS_OK;
        }
        if (!mapping->selected) continue;
        *out_offset = (lib_size)mapping->backing_start +
            (lib_size)((lib_u64)physical - mapping->physical_start);
        *out_provider = LIB_NULL;
        *out_provider_physical = wrapped;
        return LIB_STATUS_OK;
    }
    candidates = x86_core_base_machine_memory_route_candidates(ram, cache,
        wrapped, bytes);
    while (candidates != 0u) {
        index = x86_core_base_machine_memory_first_candidate(candidates);
        candidates &= candidates - 1u;
        const lib_u8 slot = ram->connect.decoded_provider_order[index];
        if ((declined & ((lib_u64)1u << slot)) != 0u) continue;
        provider = &ram->connect.device_providers[slot];
        if (wrapped < provider->physical_start && span == LIB_NULL) continue;
        if (!cpu_access && provider->cpu_only) continue;
        if (wrapped >= provider->physical_start &&
            wrapped_end - provider->physical_start <= provider->bytes) {
query_proved_span:
            status = x86_core_base_machine_memory_query_route(provider, wrapped, bytes, access,
                notify_failure, out_provider, out_provider_physical);
            if (status != LIB_STATUS_UNSUPPORTED) return status;
        }
        /* A preceding replacement that did not take the whole span may still
         * own a byte. The decoded provider order already encodes its rank. */
        if (span != LIB_NULL && !span->partial_candidate &&
            provider->replacement && provider->partial_claim && provider->bytes != 0u &&
            provider->physical_start < wrapped_end &&
            wrapped < (lib_u64)provider->physical_start + provider->bytes)
            span->partial_candidate = LIB_TRUE;
    }
    if (partial_alias) {
        span->split = LIB_TRUE;
        return LIB_STATUS_OK;
    }
    status = x86_core_base_machine_memory_offset(ram, physical, wrapped, bytes, out_offset);
    if (status != LIB_STATUS_OK) {
        /* A narrow device may own the part beyond installed RAM. */
        if (status != LIB_STATUS_INTERNAL_ERROR || span == LIB_NULL ||
            ram->connect.device_provider_count == 0u) return status;
        span->split = LIB_TRUE;
        return LIB_STATUS_OK;
    }
    *out_provider = LIB_NULL;
    *out_provider_physical = wrapped;
    return LIB_STATUS_OK;
}

static lib_bool x86_core_base_machine_memory_has_alias_overlap(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_u64 end, lib_bool selected_only)
{
    for (lib_uptr index = 0u; index < ram->connect.mapping_count; ++index) {
        const x86_core_base_machine_memory_mapping *mapping = &ram->connect.mappings[index];

        if (selected_only && !mapping->selected) continue;
        if ((lib_u64)physical < (lib_u64)mapping->physical_start + mapping->bytes &&
            mapping->physical_start < end) return LIB_TRUE;
    }
    return LIB_FALSE;
}

/* A contiguous ordinary backing range must exclude aliases and device
 * windows, and must preserve the physical addresses of all bytes. */
static lib_bool x86_core_base_machine_memory_is_plain_span(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr bytes, lib_bool check_aliases)
{
    const lib_u64 end = (lib_u64)physical + bytes;
    const lib_u32 mask = ram->data.address_clear_mask;

    if (bytes > (lib_u64)LIB_UINT32_MAX + 1u - physical) return LIB_FALSE;
    if (mask != 0u && end > (mask & (~mask + 1u)) &&
        (lib_u64)physical <= ram->connect.address_decode.last &&
        end > ram->connect.address_decode.first) return LIB_FALSE;
    if (check_aliases && x86_core_base_machine_memory_has_alias_overlap(ram, physical, end, LIB_FALSE))
        return LIB_FALSE;
    /* One overlapping raw window disproves ordinary backing. Acceptance
     * and precedence still belong to the live route resolver. */
    if (physical >= ram->connect.raw_provider_first && ram->connect.raw_provider_mask != 0u) {
        const x86_core_base_machine_memory_device_provider *raw = &ram->connect.device_providers[
            x86_core_base_machine_memory_first_candidate(ram->connect.raw_provider_mask)];
        if (physical >= raw->physical_start && physical - raw->physical_start < raw->bytes)
            return LIB_FALSE;
    }
    /* An empty cached physical page has no registered device window. */
    if (ram->connect.mappings_frozen &&
        bytes <= X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES -
            (physical & (X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES - 1u))) {
        const x86_core_base_machine_memory_route_page *cached =
            x86_core_base_machine_memory_cached_route_page(&ram->data,
                (physical >> X86_CORE_BASE_MACHINE_MEMORY_PAGE_SHIFT) + 1u);
        if (cached != LIB_NULL && cached->mask == 0u) return LIB_TRUE;
    }
    for (lib_uptr index = 0u; index < ram->connect.device_provider_count; ++index) {
        const x86_core_base_machine_memory_device_provider *provider =
            &ram->connect.device_providers[index];
        if ((lib_u64)physical < (lib_u64)provider->physical_start + provider->bytes &&
            (lib_u64)provider->physical_start < (lib_u64)physical + bytes)
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

/* Lower-priority byte routes must not split an accepted device word access. */
static lib_bool x86_core_base_machine_memory_higher_provider(
    const x86_core_base_machine_memory_device_provider *candidate,
    const x86_core_base_machine_memory_device_provider *selected)
{
    lib_u8 candidate_tier, selected_tier;
    if (candidate == LIB_NULL || candidate == selected) return LIB_FALSE;
    if (selected == LIB_NULL) return LIB_TRUE;
    candidate_tier = candidate->raw_decode ? 0u : candidate->replacement ? 1u :
        candidate->fallback ? 3u : 2u;
    selected_tier = selected->raw_decode ? 0u : selected->replacement ? 1u :
        selected->fallback ? 3u : 2u;
    return candidate_tier < selected_tier ||
        (candidate_tier == selected_tier && candidate < selected);
}

/* Without aliases or devices, clearing address bits can only lower
 * installed offsets. Still publish each split byte through the backing owner. */
static lib_bool x86_core_base_machine_memory_only_ram(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr bytes)
{
    return ram->connect.device_provider_count == 0u && ram->connect.mapping_count == 0u &&
        ram->connect.backing != 0u && (lib_u64)physical + bytes <= ram->connect.installed_bytes;
}

/* Compare byte routes only when registered geometry could split a span.
 * Keep the selected span's provider until a higher partial claim is proven. */
static lib_status x86_core_base_machine_memory_resolve_span(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access,
    const x86_core_base_machine_memory_device_provider **provider_route, lib_u32 *out_provider_physical,
    lib_size *out_offset, lib_bool cpu_access, x86_core_base_machine_ram_data *cache, lib_u64 declined,
    lib_bool *out_split)
{
    const x86_core_base_machine_memory_device_provider *known_provider = *provider_route;
    x86_core_base_machine_memory_span span = {0};

    /* Consume the page hint and leave the result empty until resolution
     * identifies an owner. */
    *provider_route = LIB_NULL;
    lib_status status = x86_core_base_machine_memory_route_resolve(ram, physical, bytes,
        access, LIB_TRUE, provider_route, out_provider_physical, out_offset, cpu_access, cache, declined,
        bytes > 1u ? &span : LIB_NULL, known_provider);
    const x86_core_base_machine_memory_device_provider *provider = *provider_route;

    if (status != LIB_STATUS_OK) return status;
    *out_split = span.split;
    if (span.split && x86_core_base_machine_memory_only_ram(ram, physical, bytes))
        return LIB_STATUS_OK;
    if (bytes == 1u || (!span.split && (provider == LIB_NULL ?
            x86_core_base_machine_memory_is_plain_span(ram, physical, bytes, LIB_TRUE) :
            provider->raw_decode || !span.partial_candidate))) return LIB_STATUS_OK;

    /* Validate the complete split before the first backing write or DMA
     * effect. Keep a whole device access unless a partial claim wins. */
    for (lib_uptr index = 0u; index < bytes; ++index) {
        const x86_core_base_machine_memory_device_provider *single_provider = LIB_NULL;
        lib_size single_offset;
        lib_u32 single_physical;
        const lib_bool required = *out_split || provider == LIB_NULL;
        status = x86_core_base_machine_memory_route_resolve(ram,
            physical + (lib_u32)index, 1u, access, required,
            &single_provider, &single_physical, &single_offset, cpu_access, cache,
            declined, LIB_NULL, LIB_NULL);
        if (!required && (single_provider == LIB_NULL || !single_provider->partial_claim ||
            !x86_core_base_machine_memory_higher_provider(single_provider, provider))) continue;
        if (status != LIB_STATUS_OK) {
            if (!required) x86_core_base_machine_memory_note_provider_failure(single_provider,
                single_physical, 1u, access, status);
            return status;
        }
        if (single_provider != LIB_NULL) {
            *out_split = LIB_TRUE;
            *provider_route = single_provider;
        } else if (!*out_split && single_offset != *out_offset + index) {
            *out_split = LIB_TRUE;
        }
    }
    return LIB_STATUS_OK;
}

/* Page placement is shared by RAM and original ROM images. Aliases
 * borrow a slice and never acquire the owning allocation. */
lib_u8 *x86_core_base_machine_memory_allocate_pages(lib_size bytes, void **allocation)
{
    const lib_uptr mask = X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES - 1u;

    if (bytes > LIB_SIZE_MAX - mask) return LIB_NULL;
    *allocation = lib_allocate_zero(1u, bytes + mask);
    if (*allocation == LIB_NULL) return LIB_NULL;
    return (lib_u8 *)((lib_pointer_to_uptr(*allocation) + mask) & ~mask);
}

static lib_u8 x86_core_base_machine_memory_odd_parity(lib_u8 value)
{
    value ^= value >> 4u;
    value ^= value >> 2u;
    value ^= value >> 1u;
    return value & 1u;
}

lib_status x86_core_base_machine_memory_allocate_for(x86_core_base_machine_memory_map *ram, lib_size bytes)
{
    void *allocation;
    lib_u8 *backing;

    if (ram == LIB_NULL || bytes == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_size index = 0u; index < ram->connect.mapping_count; ++index) {
        const x86_core_base_machine_memory_mapping *mapping = &ram->connect.mappings[index];
        if (mapping->backing_start > bytes || mapping->bytes > bytes - mapping->backing_start)
            return LIB_STATUS_INVALID_ARGUMENT;
    }
    backing = x86_core_base_machine_memory_allocate_pages(bytes, &allocation);
    if (backing == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    lib_release(ram->connect.allocation);
    ram->connect.allocation = allocation;
    ram->connect.backing = lib_pointer_to_uptr(backing);
    ram->connect.installed_bytes = bytes;
    ram->data.fresh_backing = LIB_TRUE;
    x86_core_base_machine_memory_clear_page_routes(ram);
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_memory_enable_parity(x86_core_base_machine_memory_map *ram, lib_size bytes,
    x86_core_base_machine_memory_parity_fault_observer fault, void *owner)
{
    lib_u8 *parity;

    if (ram == LIB_NULL || fault == LIB_NULL || owner == LIB_NULL || bytes == 0u ||
        bytes > ram->connect.installed_bytes || ram->connect.mappings_frozen ||
        ram->connect.parity != 0u) return LIB_STATUS_INVALID_ARGUMENT;
    parity = (lib_u8 *)lib_allocate_zero(bytes, sizeof(*parity));
    if (parity == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    ram->connect.parity = (lib_uptr)parity;
    ram->connect.parity_bytes = bytes;
    ram->connect.parity_fault = fault;
    ram->connect.parity_owner = owner;
    return LIB_STATUS_OK;
}

void x86_core_base_machine_memory_release_parity(x86_core_base_machine_memory_map *ram)
{
    if (ram == LIB_NULL) return;
    if (ram->connect.parity != 0u) lib_release((void *)ram->connect.parity);
    ram->connect.parity = 0u;
    ram->connect.parity_bytes = 0u;
    ram->connect.parity_fault = LIB_NULL;
    ram->connect.parity_owner = LIB_NULL;
}

void x86_core_base_machine_memory_order_devices(x86_core_base_machine_memory_map *ram)
{
    lib_uptr position = 0u;
    ram->data.route_pages[0].key = ram->data.route_pages[1].key = 0u;
    ram->connect.raw_provider_mask = 0u;
    ram->connect.raw_provider_first = LIB_UINT32_MAX;
    for (lib_u8 tier = 0u; tier < 3u; ++tier) {
        for (lib_uptr index = 0u; index < ram->connect.device_provider_count; ++index) {
            const x86_core_base_machine_memory_device_provider *provider =
                &ram->connect.device_providers[index];
            if (tier == 0u && provider->raw_decode && provider->bytes != 0u) {
                ram->connect.raw_provider_mask |= (lib_u64)1u << index;
                if (provider->physical_start < ram->connect.raw_provider_first)
                    ram->connect.raw_provider_first = provider->physical_start;
            }
            const lib_u8 provider_tier = provider->replacement ? 0u :
                provider->fallback ? 2u : 1u;
            if (provider_tier == tier)
                ram->connect.decoded_provider_order[position++] = (lib_u8)index;
        }
    }
}

lib_status x86_core_base_machine_memory_register_write_observer(x86_core_base_machine_memory_map *ram,
    const x86_core_base_machine_memory_watch *watch, void *owner)
{
    if (ram == LIB_NULL || watch == LIB_NULL || watch->callback == LIB_NULL ||
        watch->first > watch->last || owner == LIB_NULL || ram->connect.mappings_frozen)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (ram->connect.write_observer_count >= X86_CORE_BASE_MACHINE_MEMORY_WRITE_OBSERVER_CAPACITY)
        return LIB_STATUS_NO_MEMORY;
    ram->connect.write_observers[ram->connect.write_observer_count++] =
        (x86_core_base_machine_memory_write_observer_slot){*watch, owner};
    return LIB_STATUS_OK;
}

void x86_core_base_machine_memory_freeze_mappings(x86_core_base_machine_memory_map *ram)
{
    if (ram != LIB_NULL && !ram->connect.mappings_frozen) {
        ram->connect.mappings_frozen = LIB_TRUE;
        ++ram->route_revision;
    }
}
void x86_core_base_machine_memory_unregister_owner(x86_core_base_machine_memory_map *ram, const void *owner)
{
    lib_size retained = 0u;

    if (ram == LIB_NULL || owner == LIB_NULL) return;
    for (lib_size index = 0u; index < ram->connect.device_provider_count; ++index) {
        if (ram->connect.device_providers[index].owner != owner)
            ram->connect.device_providers[retained++] = ram->connect.device_providers[index];
    }
    ram->connect.device_provider_count = retained;
    x86_core_base_machine_memory_order_devices(ram);
    x86_core_base_machine_memory_clear_page_routes(ram);
    retained = 0u;
    for (lib_size index = 0u; index < ram->connect.write_observer_count; ++index) {
        if (ram->connect.write_observers[index].owner != owner)
            ram->connect.write_observers[retained++] = ram->connect.write_observers[index];
    }
    ram->connect.write_observer_count = retained;
    if (ram->connect.parity_owner == owner)
        x86_core_base_machine_memory_release_parity(ram);
}
/* Keep page-miss classification outside the routed-read stack frame. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((noinline))
#endif
static lib_u8 x86_core_base_machine_memory_classify_page(x86_core_base_machine_memory_map *ram, lib_u32 start, lib_bool read)
{
    const lib_u64 end = (lib_u64)start + X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES;

    if (end <= ram->connect.installed_bytes &&
        x86_core_base_machine_memory_is_plain_span(ram, start, X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES, LIB_TRUE)) {
        return X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_RAM;
    }
    /* Only selected aliases precede decoded devices. Inactive aliases
     * still participate in backing lookup if a live provider declines. */
    if (read && end <= ram->connect.raw_provider_first &&
        x86_core_base_machine_memory_decode_address(ram, start) == start &&
        !x86_core_base_machine_memory_crosses_decode(ram, start, X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES) &&
        !x86_core_base_machine_memory_has_alias_overlap(ram, start, end, LIB_TRUE)) {
        const lib_u64 mask = x86_core_base_machine_memory_route_candidates(ram,
            &ram->data, start, X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES);

        if (mask != 0u && (mask & (mask - 1u)) == 0u) {
            const lib_u8 index = ram->connect.decoded_provider_order[
                x86_core_base_machine_memory_first_candidate(mask)];
            const x86_core_base_machine_memory_device_provider *provider = &ram->connect.device_providers[index];

            if (start >= provider->physical_start && end - provider->physical_start <= provider->bytes) {
                if (x86_core_base_machine_rom_mapping_proves_read_span(provider, start,
                        X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES))
                    return X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_ROM + index;
                if (!provider->raw_decode && !provider->cpu_only)
                    return (lib_u8)(X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE + index);
            }
        }
    }
    return 0u;
}

/* A physical page entry proves a plain RAM span or one device route.
 * It stores neither data nor a dynamic provider's acceptance. */
static lib_u8 x86_core_base_machine_memory_page_route(x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr bytes, lib_bool read, lib_bool classify)
{
    const lib_u32 page = physical >> X86_CORE_BASE_MACHINE_MEMORY_PAGE_SHIFT;
    const lib_u32 key = (page + 1u) << X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_BITS;
    const lib_u32 slot = page & (X86_CORE_BASE_MACHINE_MEMORY_PAGE_PROOF_CAPACITY - 1u);
    const lib_u32 current = ram->data.page_route_keys[slot];

    if (bytes > X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES -
        (physical & (X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES - 1u))) return 0u;
    if ((current ^ key) <= X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_MASK)
        return (lib_u8)current;
    if (!classify || !ram->connect.mappings_frozen || ram->connect.backing == 0u) return 0u;
    /* Writes can publish RAM without replacing cached device geometry. */
    if (!read && (lib_u8)current >= X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_ROM) return 0u;
    const lib_u8 route = x86_core_base_machine_memory_classify_page(ram,
        page << X86_CORE_BASE_MACHINE_MEMORY_PAGE_SHIFT, read);
    if (!read && route != X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_RAM) return 0u;
    ram->data.page_route_keys[slot] = key | route;
    return route;
}

static lib_bool x86_core_base_machine_memory_page_is_rom(lib_u8 route)
{
    return route >= X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_ROM &&
        route < X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE;
}

void x86_core_base_machine_memory_map_sync_parity(x86_core_base_machine_memory_map *map, lib_u32 offset,
    lib_size bytes)
{
    if (offset >= map->connect.parity_bytes) return;
    const lib_u8 *data = lib_uptr_to_pointer(map->connect.backing + offset);
    lib_u8 *parity = lib_uptr_to_pointer(map->connect.parity + offset);
    if (bytes > map->connect.parity_bytes - offset)
        bytes = map->connect.parity_bytes - offset;
    for (lib_size i = 0u; i < bytes; ++i)
        parity[i] = x86_core_base_machine_memory_odd_parity(data[i]);
}

static const lib_u8 *x86_core_base_machine_live_span(const x86_core_base_machine_memory_map *map,
    lib_u8 route, lib_u32 physical, lib_size bytes)
{
    if (route < X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE) return LIB_NULL;
    const x86_core_base_machine_memory_device_provider *provider =
        &map->connect.device_providers[route - X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE];
    if (provider->read_instruction != LIB_NULL || provider->read_span == LIB_NULL)
        return LIB_NULL;
    return provider->read_span(provider->owner, physical, bytes);
}

static x86_core_base_region x86_core_base_machine_rom_page(
    const x86_core_base_machine_memory_device_provider *provider, lib_u32 start)
{
    const x86_core_base_machine_immutable_rom_mapping *rom = provider->owner;
    const lib_uptr backing = lib_pointer_to_uptr(rom->image) + (start - rom->physical_start);
    const lib_size bytes = X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES;
    return (x86_core_base_region){start, bytes, backing % bytes == 0u ? backing : 0u,
        LIB_FALSE, LIB_NULL};
}

static lib_bool x86_core_base_machine_memory_watch_overlaps(const x86_core_base_machine_memory_watch *watch,
    lib_u32 start, lib_size bytes)
{
    return start <= watch->last && (lib_u64)start + bytes > watch->first;
}

static lib_bool x86_core_base_machine_memory_direct_write(const x86_core_base_machine_memory_map *map,
    lib_u32 start, lib_size bytes)
{
    if (map->connect.cpu_snoop != LIB_NULL) return LIB_FALSE;
    for (lib_size i = 0u; i < map->connect.write_observer_count; ++i)
        if (x86_core_base_machine_memory_watch_overlaps(&map->connect.write_observers[i].watch,
                start, bytes)) return LIB_FALSE;
    return LIB_TRUE;
}

static x86_core_base_region x86_core_base_machine_memory_borrow_page(
    const x86_core_base_machine_memory_device_provider *provider, lib_u32 start)
{
    const lib_size bytes = X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES;
    x86_core_base_region page = {start, bytes, 0u, LIB_FALSE, LIB_NULL};
    if (provider->read_span == LIB_NULL ||
        provider->read_instruction != LIB_NULL || start < provider->physical_start ||
        (lib_u64)start + bytes - provider->physical_start > provider->bytes) return page;
    const lib_u8 *source = provider->read_span(provider->owner, start, bytes);
    const lib_uptr address = lib_pointer_to_uptr(source);
    if (address % bytes == 0u) page.backing = address;
    return page;
}

/* The CPU view is separate from DMA. Only the explicit page contract
 * proves pass-through. A declined read span alone never exposes RAM. */
static x86_core_base_region x86_core_base_machine_memory_overlay_page(const x86_core_base_machine_memory_map *map,
    const x86_core_base_machine_memory_device_provider *provider, lib_u32 start)
{
    const lib_size bytes = X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES;
    const lib_u64 end = (lib_u64)start + bytes;
    const x86_core_base_region hole = {start, bytes, 0u, LIB_FALSE, LIB_NULL};
    if (!provider->page_overlay || provider->read_instruction != LIB_NULL ||
        start < provider->physical_start || end - provider->physical_start > provider->bytes)
        return hole;
    const lib_status read = provider->query(provider->owner, start, bytes,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ);
    if (read == LIB_STATUS_OK) {
        x86_core_base_region page = x86_core_base_machine_memory_borrow_page(provider, start);
        /* Only a RAM owner can authorize stores to its active span.
         * This raw CPU view never lends the underlying DMA page. */
        page.writable = provider->ram_overlay && page.backing != 0u &&
            x86_core_base_machine_memory_direct_write(map, start, bytes) &&
            provider->query(provider->owner, start, bytes,
                X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) == LIB_STATUS_OK;
        return page;
    }
    if (read != LIB_STATUS_UNSUPPORTED || start < map->connect.parity_bytes ||
        end > map->connect.installed_bytes ||
        x86_core_base_machine_memory_decode_address(map, start) != start ||
        x86_core_base_machine_memory_crosses_decode(map, start, bytes) ||
        x86_core_base_machine_memory_has_alias_overlap(map, start, end, LIB_FALSE))
        return hole;
    for (lib_size i = 0u; i < map->connect.device_provider_count; ++i) {
        const x86_core_base_machine_memory_device_provider *other = &map->connect.device_providers[i];
        if (other != provider && other->physical_start < end &&
            start < (lib_u64)other->physical_start + other->bytes) return hole;
    }
    const lib_bool writable = x86_core_base_machine_memory_direct_write(map, start, bytes) &&
        provider->query(provider->owner, start, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) == LIB_STATUS_UNSUPPORTED;
    return (x86_core_base_region){start, bytes, map->connect.backing + start, writable, LIB_NULL};
}

x86_core_base_region x86_core_base_machine_memory_map_page(x86_core_base_machine_memory_map *map, lib_u32 start)
{
    const lib_size bytes = X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES;
    const lib_u64 end = (lib_u64)start + bytes;
    const x86_core_base_region hole = {start, bytes, 0u, LIB_FALSE, LIB_NULL};

    /* Raw windows and RAM aliases inspect the original address before
     * normal device selection. Only translate a contiguous whole page. */
    if (!map->connect.mappings_frozen || start % bytes != 0u) return hole;
    map->data.fresh_backing = LIB_FALSE;
    if (map->connect.raw_provider_mask != 0u && end > map->connect.raw_provider_first) {
        /* Raw reset windows win before A20. A dynamic or partial claim
         * must still go through device dispatch. */
        lib_u64 candidates = map->connect.raw_provider_mask;
        while (candidates != 0u) {
            const lib_u8 index = x86_core_base_machine_memory_first_candidate(candidates);
            const x86_core_base_machine_memory_device_provider *provider =
                &map->connect.device_providers[index];
            candidates &= candidates - 1u;
            if (end <= provider->physical_start ||
                start >= (lib_u64)provider->physical_start + provider->bytes) continue;
            if (provider->cpu_only) return x86_core_base_machine_memory_overlay_page(map, provider, start);
            if (!x86_core_base_machine_rom_mapping_proves_read_span(provider, start, bytes))
                return x86_core_base_machine_memory_borrow_page(provider, start);
            return x86_core_base_machine_rom_page(provider, start);
        }
    }
    if (x86_core_base_machine_memory_crosses_decode(map, start, bytes) ||
        x86_core_base_machine_memory_has_alias_overlap(map, start, end, LIB_FALSE))
        return hole;

    const lib_u32 decoded = x86_core_base_machine_memory_decode_address(map, start);
    const lib_u8 route = x86_core_base_machine_memory_classify_page(map, decoded, LIB_TRUE);
    if (route == X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_RAM) {
        const lib_bool writable = x86_core_base_machine_memory_direct_write(map, start, bytes);
        x86_core_base_region region = {start, bytes, map->connect.backing + decoded,
            writable, LIB_NULL};
        if (decoded >= map->connect.parity_bytes) return region;
        if (!writable || decoded != start || end > map->connect.parity_bytes)
            return hole;
        /* Never hide a pre-existing fault by recomputing a whole dirty page. */
        const lib_u8 *data = lib_uptr_to_pointer(region.backing);
        const lib_u8 *parity = lib_uptr_to_pointer(map->connect.parity);
        for (lib_size i = 0u; i < bytes; ++i)
            if (parity[start + i] != x86_core_base_machine_memory_odd_parity(data[i]))
                return hole;
        region.parity_map = map;
        return region;
    }
    if (x86_core_base_machine_memory_page_is_rom(route)) {
        x86_core_base_region region = x86_core_base_machine_rom_page(&map->connect.device_providers[
            route - X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_ROM], decoded);
        region.address = start;
        return region;
    }
    /* A lower raw window can prevent the generic page hint. Raw overlap
     * and aliases were excluded above. Only the first decoded replacement
     * can now prove a whole page, even if lower devices overlap. */
    if (route == 0u && decoded == start) {
        const lib_u64 mask = x86_core_base_machine_memory_route_candidates(map, &map->data,
            start, bytes);
        if (mask == 0u) return hole;
        const lib_u8 index = map->connect.decoded_provider_order[
            x86_core_base_machine_memory_first_candidate(mask)];
        const x86_core_base_machine_memory_device_provider *provider =
            &map->connect.device_providers[index];
        if (!provider->replacement || provider->partial_claim) return hole;
        return x86_core_base_machine_memory_borrow_page(provider, start);
    }
    if (route < X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE) return hole;
    x86_core_base_region region = x86_core_base_machine_memory_borrow_page(&map->connect.device_providers[
        route - X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE], decoded);
    region.address = start;
    return region;
}

lib_u64 x86_core_base_machine_memory_map_revision(const x86_core_base_machine_memory_map *map)
{
    return map->connect.mappings_frozen ? map->route_revision : 0u;
}

static lib_u64 x86_core_base_machine_memory_next_candidate(const x86_core_base_machine_memory_map *map, lib_u64 cursor)
{
    lib_u64 next = (lib_u64)LIB_UINT32_MAX + 1u;
    if (cursor < map->connect.installed_bytes) return cursor;
    /* Skip the gap between installed memory and high firmware windows. */
    for (lib_size i = 0u; i < map->connect.device_provider_count; ++i) {
        const x86_core_base_machine_memory_device_provider *provider = &map->connect.device_providers[i];
        if (provider->read != x86_core_base_machine_rom_mapping_read &&
            provider->read_span == LIB_NULL) continue;
        if (cursor >= (lib_u64)provider->physical_start + provider->bytes) continue;
        const lib_u64 start = provider->physical_start &
            ~(lib_u32)(X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES - 1u);
        if (start <= cursor) return cursor;
        if (start < next) next = start;
    }
    return next;
}

x86_core_base_region x86_core_base_machine_memory_map_next(x86_core_base_machine_memory_map *map, lib_u64 cursor)
{
    x86_core_base_region run = {0};
    if (!map->connect.mappings_frozen || cursor % X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES != 0u)
        return run;
    while ((cursor = x86_core_base_machine_memory_next_candidate(map, cursor)) <= LIB_UINT32_MAX) {
        x86_core_base_region page = x86_core_base_machine_memory_map_page(map, (lib_u32)cursor);
        /* Keep the page loan and run boundaries unchanged. Prove an aligned
         * group once, falling back to individual pages around any exception. */
        const lib_u32 group = 64u * X86_CORE_BASE_MACHINE_MEMORY_PAGE_BYTES;
        if (cursor % group == 0u && cursor + group <= map->connect.installed_bytes &&
            cursor >= map->connect.parity_bytes &&
            x86_core_base_machine_memory_is_plain_span(map, page.address, group, LIB_TRUE) &&
            x86_core_base_machine_memory_direct_write(map, page.address, group))
            page.bytes = group;
        if (run.bytes == 0u) {
            if (page.backing != 0u) run = page;
        } else {
            if (run.address + run.bytes != cursor || run.backing + run.bytes != page.backing ||
                run.writable != page.writable || run.parity_map != page.parity_map) break;
            run.bytes += page.bytes;
        }
        cursor += page.bytes;
    }
    return run;
}

static lib_status x86_core_base_machine_memory_read_rom_page(x86_core_base_machine_memory_map *ram, lib_u8 route,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    return x86_core_base_machine_rom_mapping_read(ram->connect.device_providers[
        route - X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_ROM].owner,
        physical, destination, bytes, observe_only);
}

lib_bool x86_core_base_machine_memory_read_prefetch_span(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_uptr destination, lib_u8 bytes, lib_bool observe_only)
{
    const lib_u8 route = x86_core_base_machine_memory_page_route(ram, physical, bytes, LIB_TRUE, LIB_FALSE);

    if (route == X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_RAM &&
        (observe_only || ram->connect.parity == 0u)) {
        lib_memory_copy((void *)destination, (const void *)(ram->connect.backing + physical), bytes);
        return LIB_TRUE;
    }
    if (x86_core_base_machine_memory_page_is_rom(route))
        return x86_core_base_machine_memory_read_rom_page(ram, route, physical,
            destination, bytes, observe_only) == LIB_STATUS_OK;
    if (observe_only) return LIB_FALSE;
    const lib_u8 *source = x86_core_base_machine_live_span(ram, route, physical, bytes);
    if (source == LIB_NULL) return LIB_FALSE;
    lib_memory_copy((void *)destination, source, bytes);
    return LIB_TRUE;
}

static void x86_core_base_machine_memory_snoop_written(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_u32 decoded, lib_size bytes)
{
    if (ram->connect.cpu_snoop == LIB_NULL) return;
    ram->connect.cpu_snoop(ram->connect.cpu_snoop_context, physical, bytes);
    if (decoded != physical)
        ram->connect.cpu_snoop(ram->connect.cpu_snoop_context, decoded, bytes);
}

static inline lib_status x86_core_base_machine_memory_read_backing(x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_size offset, lib_uptr destination, lib_uptr byte, lib_bool observe_only)
{
    lib_memory_copy((void *)destination,
        (void *)(ram->connect.backing + offset), byte);
    if (!observe_only && ram->connect.parity != 0u &&
        offset < ram->connect.parity_bytes) {
        lib_uptr index;
        lib_uptr checked = byte;
        if (checked > ram->connect.parity_bytes - offset) checked =
            ram->connect.parity_bytes - offset;
        for (index = 0u; index < checked; ++index) {
            if (((lib_u8 *)ram->connect.parity)[offset + index] !=
                x86_core_base_machine_memory_odd_parity(((lib_u8 *)destination)[index])) {
                ram->connect.parity_fault(ram->connect.parity_owner,
                    physical + (lib_u32)index);
                break;
            }
        }
    }
    return LIB_STATUS_OK;
}

static lib_bool x86_core_base_machine_memory_write_protected(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_size byte)
{
    for (lib_uptr index = 0u; index < ram->connect.mapping_count; ++index) {
        const x86_core_base_machine_memory_mapping *mapping = &ram->connect.mappings[index];

        if (mapping->selected && !mapping->writable &&
            physical >= mapping->physical_start &&
            (lib_u64)physical - mapping->physical_start + byte <= mapping->bytes) {
            return LIB_TRUE;
        }
    }
    return LIB_FALSE;
}

static inline lib_status x86_core_base_machine_memory_write_backing(x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_size offset, lib_uptr source, lib_uptr byte)
{
    lib_uptr index;
    ram->data.fresh_backing = LIB_FALSE;
    lib_memory_copy((void *)(ram->connect.backing + offset),
        (void *)source, byte);
    x86_core_base_machine_memory_snoop_written(ram, physical, (lib_u32)offset, byte);
    if (offset < ram->connect.parity_bytes)
        x86_core_base_machine_memory_map_sync_parity(ram, (lib_u32)offset, byte);
    for (index = 0u; index < ram->connect.write_observer_count; ++index) {
        x86_core_base_machine_memory_write_observer_slot *slot =
            &ram->connect.write_observers[index];
        if (x86_core_base_machine_memory_watch_overlaps(&slot->watch, physical, byte))
            slot->watch.callback(slot->owner, physical, byte);
    }
    return LIB_STATUS_OK;
}

/* A declined operation has no effects. Exclude its registration from both
 * raw and decoded searches for this transfer, including any split bytes.
 * A terminal error may already have published a prefix. Never replay it. */
static lib_status x86_core_base_machine_memory_transfer(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_uptr buffer, lib_uptr bytes, x86_core_base_machine_memory_access access,
    lib_bool observe_only, lib_bool instruction_fetch, lib_bool cpu_access,
    const x86_core_base_machine_memory_device_provider *provider, lib_u64 declined)
{
    for (;;) {
        lib_size offset = 0u;
        lib_u32 address = physical;
        lib_bool split;
        lib_status status = x86_core_base_machine_memory_resolve_span(ram, physical, bytes,
            access, &provider, &address, &offset, cpu_access, &ram->data, declined, &split);
        if (status != LIB_STATUS_OK) return status;
        if (split) {
            const lib_bool ram_only = x86_core_base_machine_memory_only_ram(ram, physical, bytes);
            for (lib_uptr index = 0u; index < bytes; ++index) {
                const lib_u32 current = physical + (lib_u32)index;
                if (ram_only) {
                    const lib_u32 decoded = x86_core_base_machine_memory_decode_address(ram, current);
                    status = access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE ?
                        x86_core_base_machine_memory_write_backing(ram, current, decoded, buffer + index, 1u) :
                        x86_core_base_machine_memory_read_backing(ram, current, decoded, buffer + index, 1u, observe_only);
                } else {
                    status = x86_core_base_machine_memory_transfer(ram, current, buffer + index, 1u,
                        access, observe_only, instruction_fetch, cpu_access, LIB_NULL, declined);
                }
                if (status != LIB_STATUS_OK) return status;
            }
            return LIB_STATUS_OK;
        }
        if (provider == LIB_NULL) {
            if (access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) {
                if (x86_core_base_machine_memory_write_protected(ram, physical, bytes)) {
                    x86_core_base_machine_memory_snoop_written(ram, physical, (lib_u32)offset, bytes);
                    return LIB_STATUS_OK;
                }
                return x86_core_base_machine_memory_write_backing(ram, physical, offset, buffer, bytes);
            }
            return x86_core_base_machine_memory_read_backing(ram, physical, offset, buffer, bytes, observe_only);
        }
        if (access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) {
            status = provider->write(provider->owner, address, buffer, bytes);
            if (status != LIB_STATUS_UNSUPPORTED)
                x86_core_base_machine_memory_snoop_written(ram, physical, address, bytes);
        } else {
            x86_core_base_machine_memory_device_read read = instruction_fetch &&
                provider->read_instruction != LIB_NULL ? provider->read_instruction : provider->read;
            status = read(provider->owner, address, buffer, bytes, observe_only);
            if (status == LIB_STATUS_UNSUPPORTED && read != provider->read)
                status = provider->read(provider->owner, address, buffer, bytes, observe_only);
        }
        if (status != LIB_STATUS_UNSUPPORTED) {
            x86_core_base_machine_memory_note_provider_failure(provider, address, bytes, access, status);
            return status;
        }
        declined |= (lib_u64)1u << (provider - ram->connect.device_providers);
        provider = LIB_NULL;
    }
}

static lib_status x86_core_base_machine_memory_read_routed(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_uptr destination, lib_uptr byte, lib_bool observe_only,
    lib_bool instruction_fetch, lib_bool cpu_access)
{
    const x86_core_base_machine_memory_device_provider *provider = LIB_NULL;

    if (ram == LIB_NULL || destination == 0u || byte == 0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    const lib_u8 page_route = x86_core_base_machine_memory_page_route(ram,
        physical, byte, LIB_TRUE, LIB_TRUE);
    if (page_route == X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_RAM)
        return x86_core_base_machine_memory_read_backing(ram, physical, physical, destination, byte, observe_only);
    if (x86_core_base_machine_memory_page_is_rom(page_route)) {
        return x86_core_base_machine_memory_read_rom_page(ram, page_route, physical,
            destination, byte, observe_only);
    }
    if (page_route >= X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE)
        provider = &ram->connect.device_providers[page_route - X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE];
    return x86_core_base_machine_memory_transfer(ram, physical, destination, byte,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, observe_only, instruction_fetch, cpu_access, provider, 0u);
}

lib_status x86_core_base_machine_memory_read_physical(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool cpu_access)
{
    if (cpu_access != LIB_FALSE && cpu_access != LIB_TRUE) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_base_machine_memory_read_routed(ram, physical, destination, bytes,
        LIB_FALSE, LIB_FALSE, cpu_access);
}

lib_status x86_core_base_machine_memory_read_instruction_physical(x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes)
{
    return x86_core_base_machine_memory_read_routed(ram, physical, destination, bytes,
        LIB_FALSE, LIB_TRUE, LIB_TRUE);
}

/* Reset bypasses ordinary address decoding. Test overlays before ordinary
 * devices, preserving registration order in both groups. Only a declined
 * query can move to another provider. */
lib_status x86_core_base_machine_memory_read_reset_physical(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    if (ram == LIB_NULL || destination == 0u || bytes == 0u)
        return LIB_STATUS_INVALID_ARGUMENT;

    for (lib_u8 pass = 0u; pass < 2u; ++pass) {
        const lib_bool overlay = pass == 0u;

        for (lib_size index = 0u; index < ram->connect.device_provider_count; ++index) {
            const x86_core_base_machine_memory_device_provider *provider =
                &ram->connect.device_providers[index];

            if (provider->fallback || provider->overlay != overlay ||
                physical < provider->physical_start) continue;
            const lib_size offset = physical - provider->physical_start;
            if (offset > provider->bytes || bytes > provider->bytes - offset) continue;

            lib_status status = provider->query(provider->owner, physical, bytes,
                X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ);
            if (status == LIB_STATUS_UNSUPPORTED) continue;
            if (status == LIB_STATUS_OK)
                status = provider->read(provider->owner, physical, destination, bytes,
                    observe_only);
            x86_core_base_machine_memory_note_provider_failure(provider, physical, bytes,
                X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, status);
            return status;
        }
    }
    return LIB_STATUS_UNSUPPORTED;
}

lib_status x86_core_base_machine_memory_inspect_physical(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool reset_fetch)
{
    if (reset_fetch) {
        lib_status status = x86_core_base_machine_memory_read_reset_physical(ram,
            physical, destination, bytes, LIB_TRUE);
        if (status != LIB_STATUS_UNSUPPORTED) return status;
    }
    return x86_core_base_machine_memory_read_routed(ram, physical, destination, bytes,
        LIB_TRUE, LIB_FALSE, LIB_TRUE);
}

lib_status x86_core_base_machine_memory_write_physical(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_uptr source, lib_uptr byte, lib_bool cpu_access)
{
    const x86_core_base_machine_memory_device_provider *provider = LIB_NULL;

    if (ram == LIB_NULL || source == 0u || byte == 0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    const lib_u8 page_route = (cpu_access == LIB_FALSE || cpu_access == LIB_TRUE) ?
        x86_core_base_machine_memory_page_route(ram, physical, byte, LIB_FALSE, LIB_TRUE) : 0u;
    if (page_route == X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_RAM)
        return x86_core_base_machine_memory_write_backing(ram, physical, physical, source, byte);
    if (page_route >= X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE)
        provider = &ram->connect.device_providers[page_route - X86_CORE_BASE_MACHINE_MEMORY_PAGE_ROUTE_LIVE];
    return x86_core_base_machine_memory_transfer(ram, physical, source, byte,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, LIB_FALSE, LIB_FALSE, cpu_access, provider, 0u);
}

lib_status x86_core_base_machine_memory_query_physical(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access, x86_core_base_machine_memory_route *out_route,
    lib_bool cpu_access)
{
    const x86_core_base_machine_memory_device_provider *provider = LIB_NULL;
    lib_bool split;
    lib_u32 provider_physical;
    lib_size offset;
    lib_status status;

    if (out_route == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = x86_core_base_machine_memory_resolve_span(ram, physical, bytes, access,
        &provider, &provider_physical, &offset, cpu_access, LIB_NULL, 0u, &split);
    if (status != LIB_STATUS_OK) return status;
    *out_route = provider == LIB_NULL ? X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM :
        X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER;
    return LIB_STATUS_OK;
}

/* Core cache-enable policy: direct RAM only. Prove the whole span is plain
 * or resolve each byte so a narrow provider cannot disappear into RAM. */
lib_status x86_core_base_machine_memory_query_cpu_cache(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_bool reset_fetch, lib_bool check_fill,
    lib_u32 *out_address, lib_bool *out_fill_enabled)
{
    lib_u32 first;
    lib_size first_offset = 0u;
    const x86_core_base_machine_memory_device_provider *first_provider = LIB_NULL;
    lib_u32 first_provider_address = 0u;

    if (ram == LIB_NULL || out_address == LIB_NULL || out_fill_enabled == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_address = reset_fetch ? physical : x86_core_base_machine_memory_decode_address(ram, physical);
    *out_fill_enabled = LIB_FALSE;
    if (reset_fetch || !check_fill) return LIB_STATUS_OK;
    first = *out_address & ~15u;
    if (x86_core_base_machine_memory_has_alias_overlap(ram, first, (lib_u64)first + 16u, LIB_FALSE))
        return LIB_STATUS_OK;
    if (x86_core_base_machine_memory_is_plain_span(ram, first, 16u, LIB_FALSE)) {
        *out_fill_enabled = ram->connect.backing != 0u && first <= ram->connect.installed_bytes &&
            16u <= ram->connect.installed_bytes - first;
        return LIB_STATUS_OK;
    }
    for (lib_u32 byte = 0u; byte < 16u; ++byte) {
        const x86_core_base_machine_memory_device_provider *provider;
        lib_u32 provider_physical;
        lib_size offset;
        lib_status status = x86_core_base_machine_memory_route_resolve(ram, first + byte,
            1u, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, LIB_FALSE, &provider,
            &provider_physical, &offset, LIB_TRUE, LIB_NULL, 0u, LIB_NULL, LIB_NULL);

        /* A failed speculative line query disables fills. The requested data
         * access still reports its own route failure through the normal bus. */
        if (status != LIB_STATUS_OK) return LIB_STATUS_OK;
        if (byte == 0u) {
            first_provider = provider;
            first_provider_address = provider_physical;
            if (provider == LIB_NULL) first_offset = offset;
            if (provider != LIB_NULL && (provider->cache_probe == LIB_NULL ||
                provider->read_instruction != LIB_NULL ||
                !provider->cache_probe(provider->owner, provider_physical, 16u)))
                return LIB_STATUS_OK;
        }
        if (provider != first_provider) return LIB_STATUS_OK;
        if (provider != LIB_NULL) {
            if (provider_physical != first_provider_address + byte) return LIB_STATUS_OK;
        } else if (offset != first_offset + byte || offset !=
                x86_core_base_machine_memory_decode_address(ram, first + byte)) {
            return LIB_STATUS_OK;
        }
    }
    if (first_provider != LIB_NULL) {
        const x86_core_base_machine_memory_device_provider *line_provider;
        lib_u32 line_physical;
        lib_size line_offset;
        const lib_status status = x86_core_base_machine_memory_route_resolve(ram,
            first, 16u, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, LIB_FALSE,
            &line_provider, &line_physical, &line_offset, LIB_TRUE, LIB_NULL, 0u, LIB_NULL, LIB_NULL);

        /* The actual fill is a whole-line access; it must not select a
         * different provider from the bytewise route proof. */
        if (status != LIB_STATUS_OK || line_provider != first_provider ||
            line_physical != first_provider_address) return LIB_STATUS_OK;
    }
    *out_fill_enabled = LIB_TRUE;
    return LIB_STATUS_OK;
}

void x86_core_base_machine_memory_reset(x86_core_base_machine_memory_map *ram)
{
    if (ram == LIB_NULL || ram->connect.backing == 0u) return;
    if (!ram->data.fresh_backing)
        lib_memory_set((void *)ram->connect.backing, 0u, ram->connect.installed_bytes);
    ++ram->route_revision;
    lib_memory_set((void *)&ram->data, 0u, sizeof(ram->data));
    ram->data.address_clear_mask = ram->connect.address_decode.reset_clear_mask;
    if (ram->connect.parity != 0u) lib_memory_set((void *)ram->connect.parity,
        0u, ram->connect.parity_bytes);
}

void x86_core_base_machine_memory_finalize(x86_core_base_machine_memory_map *ram)
{
    if (ram == LIB_NULL) return;
    lib_release(ram->connect.allocation);
    x86_core_base_machine_memory_release_parity(ram);
    lib_release(ram->connect.device_providers);
    lib_memory_set(ram, 0u, sizeof(*ram));
}

lib_status x86_core_base_machine_memory_read_real_from(x86_core_base_machine_memory_map *ram, lib_u16 segment,
    lib_u16 offset, void *out_data, lib_size size)
{
    lib_u32 physical;

    if (ram == LIB_NULL || out_data == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    physical = x86_core_base_machine_memory_decode_address(ram,
        (((lib_u16)(segment)) << 4) + ((lib_u16)(offset)));
    return x86_core_base_machine_memory_read_physical(ram, physical,
        (lib_uptr)out_data, size, LIB_TRUE);
}

lib_status x86_core_base_machine_memory_write_real_to(x86_core_base_machine_memory_map *ram, lib_u16 segment,
    lib_u16 offset, const void *in_data, lib_size size)
{
    lib_u32 physical;

    if (ram == LIB_NULL || in_data == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    physical = x86_core_base_machine_memory_decode_address(ram,
        (((lib_u16)(segment)) << 4) + ((lib_u16)(offset)));
    return x86_core_base_machine_memory_write_physical(ram, physical,
        (lib_uptr)in_data, size, LIB_TRUE);
}

x86_core_base_machine_memory_map *x86_core_base_machine_memory_map_create(lib_size bytes,
    x86_core_base_machine_address_decode decode, x86_core_base_machine_memory_write_observer snoop,
    void *owner)
{
    x86_core_base_machine_memory_map *ram = lib_allocate_zero(1u, sizeof(*ram));

    if (ram == LIB_NULL) return LIB_NULL;
    if (x86_core_base_machine_memory_allocate_for(ram, bytes) != LIB_STATUS_OK) {
        lib_release(ram);
        return LIB_NULL;
    }
    ram->connect.address_decode = decode;
    ram->data.address_clear_mask = decode.reset_clear_mask;
    ram->connect.cpu_snoop = snoop;
    ram->connect.cpu_snoop_context = owner;
    return ram;
}

void x86_core_base_machine_memory_map_destroy(x86_core_base_machine_memory_map *ram)
{
    if (ram == LIB_NULL) return;
    x86_core_base_machine_memory_map_rollback_rom(ram, 0u);
    x86_core_base_machine_memory_finalize(ram);
    lib_release(ram);
}

x86_core_base_region x86_core_base_machine_memory_map_storage(x86_core_base_machine_memory_map *ram)
{
    ram->data.fresh_backing = LIB_FALSE;
    return (x86_core_base_region){0u, ram->connect.installed_bytes,
        ram->connect.backing, LIB_TRUE, LIB_NULL};
}

lib_size x86_core_base_machine_memory_map_rom_count(const x86_core_base_machine_memory_map *ram)
{
    return ram->immutable_rom_mapping_count;
}

void x86_core_base_machine_memory_map_invalidate(x86_core_base_machine_memory_map *ram)
{
    x86_core_base_machine_memory_clear_page_routes(ram);
}

void x86_core_base_machine_memory_map_set_mask(x86_core_base_machine_memory_map *ram, lib_u32 mask)
{
    if (ram->data.address_clear_mask == mask) return;
    ram->data.address_clear_mask = mask;
    x86_core_base_machine_memory_clear_page_routes(ram);
}

lib_u32 x86_core_base_machine_memory_map_mask(const x86_core_base_machine_memory_map *ram)
{
    return ram->data.address_clear_mask;
}
