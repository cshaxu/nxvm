#ifndef X86_CORE_MEMORY_H
#define X86_CORE_MEMORY_H

#include "x86-core-base/machine/memory_map_interface.h"

typedef struct x86_core_machine_memory_test_allocation
    x86_core_machine_memory_test_allocation;

#define X86_CORE_MACHINE_MEMORY_PAGE_SHIFT 12u
#define X86_CORE_MACHINE_MEMORY_PAGE_BYTES (1u << X86_CORE_MACHINE_MEMORY_PAGE_SHIFT)
#define X86_CORE_MACHINE_MEMORY_PAGE_PROOF_CAPACITY 16u

typedef struct {
    lib_u64 mask;
    lib_u32 key;
} x86_core_machine_memory_route_page;

typedef struct {
    lib_u32 address_clear_mask;
    lib_u32 page_route_keys[X86_CORE_MACHINE_MEMORY_PAGE_PROOF_CAPACITY];
    x86_core_machine_memory_route_page route_pages[2];
} t_ram_data;

typedef struct {
    lib_u32 physical_start;
    lib_u32 backing_start;
    lib_uptr bytes;
    lib_u8 selected;
    lib_bool writable;
} x86_core_machine_memory_mapping;

typedef struct {
    x86_core_machine_memory_watch watch;
    void *owner;
} x86_core_machine_memory_write_observer_slot;

#define X86_CORE_MACHINE_MEMORY_MAPPING_CAPACITY 4u
#define X86_CORE_MACHINE_MEMORY_WRITE_OBSERVER_CAPACITY 4u
#define X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_INITIAL_CAPACITY 12u

typedef struct {
    lib_u32 physical_start;
    lib_uptr bytes;
    x86_core_machine_memory_device_read read;
    x86_core_machine_memory_device_instruction_read read_instruction;
    x86_core_machine_memory_device_read_span read_span;
    x86_core_machine_memory_device_cache_probe cache_probe;
    x86_core_machine_memory_device_write write;
    x86_core_machine_memory_device_query query;
    x86_core_machine_memory_device_failure_observer failure;
    void *owner;
    lib_u8 overlay;
    /* Immutable reset-ROM alias decoded at its raw physical address before
     * ordinary address-line decoding. */
    lib_u8 raw_decode;
    lib_bool cpu_only;
    lib_bool page_overlay;
    lib_bool ram_overlay;
    /* A selected board decode that replaces an otherwise valid lower route. */
    lib_u8 replacement;
    lib_bool partial_claim;
    /* An open-bus board window used only when no installed device decodes the
     * access. It is never a reset-ROM source. */
    lib_u8 fallback;
} x86_core_machine_memory_device_provider;

typedef struct {
    void *allocation;
    lib_uptr backing;
    lib_uptr parity;
    lib_uptr installed_bytes;
    lib_uptr parity_bytes;
    x86_core_machine_memory_parity_fault_observer parity_fault;
    void *parity_owner;
    x86_core_machine_memory_mapping mappings[X86_CORE_MACHINE_MEMORY_MAPPING_CAPACITY];
    lib_uptr mapping_count;
    x86_core_machine_memory_write_observer_slot
        write_observers[X86_CORE_MACHINE_MEMORY_WRITE_OBSERVER_CAPACITY];
    lib_uptr write_observer_count;
    x86_core_machine_memory_write_observer cpu_snoop;
    void *cpu_snoop_context;
    x86_core_machine_memory_device_provider *device_providers;
    lib_uptr device_provider_count;
    lib_uptr device_provider_capacity;
    x86_core_machine_memory_test_allocation *device_provider_test_allocation;
    lib_u8 mappings_frozen;
    lib_u32 raw_provider_first;
    lib_u8 decoded_provider_order[X86_CORE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT];
    x86_core_machine_address_decode address_decode;
    lib_u64 raw_provider_mask;
} t_ram_connect;

typedef struct x86_core_machine_immutable_rom_mapping {
    lib_u32 physical_start;
    lib_size bytes;
    lib_u8 *image;
    void *allocation;
} x86_core_machine_immutable_rom_mapping;

struct x86_core_memory_map {
    lib_u64 route_revision;
    t_ram_data data;
    t_ram_connect connect;
    x86_core_machine_immutable_rom_mapping
        immutable_rom_mappings[X86_CORE_MACHINE_IMMUTABLE_ROM_MAPPING_CAPACITY];
    lib_size immutable_rom_mapping_count;
};

static inline void x86_core_machine_memory_clear_page_routes(x86_core_memory_map *ram)
{
    ++ram->route_revision;
    lib_memory_set(ram->data.page_route_keys, 0u, sizeof(ram->data.page_route_keys));
}

/* Private test-only observation for one Core-owned allocation. */
struct x86_core_machine_memory_test_allocation {
    lib_u8 fail;
    lib_size attempts;
};

void x86_core_machine_memory_finalize(x86_core_memory_map *ram);

lib_status x86_core_machine_memory_enable_parity(x86_core_memory_map *ram, lib_size bytes,
    x86_core_machine_memory_parity_fault_observer fault, void *owner);

void x86_core_machine_memory_release_parity(x86_core_memory_map *ram);

lib_status x86_core_machine_memory_register_mapping(x86_core_memory_map *ram,
    lib_u32 physical_start,
    lib_u32 backing_start, lib_size bytes, lib_u8 selected);

lib_status x86_core_machine_memory_register_write_observer(x86_core_memory_map *ram,
    const x86_core_machine_memory_watch *watch, void *owner);

lib_status x86_core_machine_memory_register_device_route(x86_core_memory_map *ram,
    const x86_core_machine_memory_device_route *route, void *owner);

/* For a span already admitted by immutable ROM geometry. */
lib_status x86_core_machine_rom_mapping_read(void *owner,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes, lib_bool observe_only);

lib_bool x86_core_machine_rom_mapping_proves_read_span(
    const x86_core_machine_memory_device_provider *provider, lib_u32 physical, lib_size bytes);

void x86_core_machine_memory_order_devices(x86_core_memory_map *ram);

#endif
