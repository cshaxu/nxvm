#ifndef X86_CORE_BASE_MACHINE_MEMORY_MAP_INTERFACE_H
#define X86_CORE_BASE_MACHINE_MEMORY_MAP_INTERFACE_H

#include "x86-core-base/machine/memory_interface.h"
#include "x86-core-base/executor_interface.h"

typedef struct x86_core_base_machine_memory_map x86_core_base_machine_memory_map;

#define X86_CORE_BASE_MACHINE_IMMUTABLE_ROM_MAPPING_CAPACITY 8u
#define X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT 64u

/* The map owns its bytes, aliases, ROM copies and provider tables.
 * A borrowed observer context must outlive the map. */
x86_core_base_machine_memory_map *x86_core_base_machine_memory_map_create(lib_size bytes,
    x86_core_base_machine_address_decode decode, x86_core_base_machine_memory_write_observer snoop,
    void *owner);
void x86_core_base_machine_memory_map_destroy(x86_core_base_machine_memory_map *ram);
/* Physical storage only, not a guest address map. The executor owner
 * may lend pages to a VP only after checking decoding and side effects.
 * Withdraw all loans before resize or destruction. */
x86_core_base_region x86_core_base_machine_memory_map_storage(const x86_core_base_machine_memory_map *ram);
/* Borrow one aligned guest page from a frozen map. Zero backing requires
 * device dispatch. Re-evaluate after any decode or routing change. */
x86_core_base_region x86_core_base_machine_memory_map_page(x86_core_base_machine_memory_map *map, lib_u32 start);
/* Enumerate disjoint direct ranges in ascending GPA order, starting at
 * an aligned cursor. Advance to address + bytes. Zero bytes means end.
 * Revision zero means the board has not frozen its registrations yet. */
lib_u64 x86_core_base_machine_memory_map_revision(const x86_core_base_machine_memory_map *map);
x86_core_base_region x86_core_base_machine_memory_map_next(x86_core_base_machine_memory_map *map, lib_u64 cursor);
/* Commit VP stores before exposing memory to a device or the controller. */
void x86_core_base_machine_memory_map_sync_parity(x86_core_base_machine_memory_map *map, lib_u32 offset,
    lib_size bytes);
lib_size x86_core_base_machine_memory_map_rom_count(const x86_core_base_machine_memory_map *ram);
void x86_core_base_machine_memory_map_invalidate(x86_core_base_machine_memory_map *ram);
void x86_core_base_machine_memory_map_set_mask(x86_core_base_machine_memory_map *ram, lib_u32 mask);
lib_u32 x86_core_base_machine_memory_map_mask(const x86_core_base_machine_memory_map *ram);

lib_status x86_core_base_machine_memory_map_install_aliases(x86_core_base_machine_memory_map *memory,
    const x86_core_base_machine_memory_alias_config *aliases, lib_size count,
    lib_bool selected);
lib_status x86_core_base_machine_memory_map_set_alias(x86_core_base_machine_memory_map *memory,
    lib_u32 physical_start, lib_size bytes, lib_bool selected,
    lib_bool writable);
lib_status x86_core_base_machine_memory_map_install(x86_core_base_machine_memory_map *memory,
    const x86_core_base_machine_memory_device_route *routes, lib_size count,
    const x86_core_base_machine_memory_watch *observer,
    const x86_core_base_machine_memory_parity_config *parity, void *owner);
lib_status x86_core_base_machine_memory_map_move(x86_core_base_machine_memory_map *memory,
    const void *owner, lib_u32 physical_start, lib_size bytes, lib_u32 *old_start,
    lib_size *old_bytes);
lib_status x86_core_base_machine_memory_map_bind(x86_core_base_machine_memory_map *memory,
    const void *owner, x86_core_base_machine_memory_device_instruction_read instruction,
    x86_core_base_machine_memory_device_cache_probe probe,
    x86_core_base_machine_memory_device_read_span span);
lib_bool x86_core_base_machine_memory_map_contains_rom(
    const x86_core_base_machine_memory_map *map, lib_u32 physical_start, lib_size bytes);
lib_status x86_core_base_machine_memory_map_install_rom(x86_core_base_machine_memory_map *map,
    lib_u32 physical_start, lib_size bytes, x86_core_base_machine_memory_provider_mode mode,
    const lib_u8 *image, lib_u32 source_start);
void x86_core_base_machine_memory_map_rollback_rom(x86_core_base_machine_memory_map *map,
    lib_size mapping_count);
lib_status x86_core_base_machine_memory_map_reset_window(
    x86_core_base_machine_memory_map *map, lib_u32 source_start,
    lib_u32 physical_start, lib_size bytes);

lib_status x86_core_base_machine_memory_read_physical(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_uptr destination, lib_uptr size, lib_bool cpu_access);

/* CPU instruction fetches select a provider's optional immutable executable
 * source.  Providers without one retain ordinary read behavior. */
lib_status x86_core_base_machine_memory_read_instruction_physical(x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr destination, lib_uptr size);

/* Same physical route and bytes, without device or parity side effects.
 * reset_fetch first selects the architected reset alias, as CPU fetch does. */
lib_status x86_core_base_machine_memory_inspect_physical(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_uptr destination, lib_uptr size, lib_bool reset_fetch);

/* CPU reset-cache fetches are the one architectural access which precedes
 * configured address-line decoding.  This route accepts only an already-registered
 * immutable/device provider at the raw physical address; it never falls back
 * to RAM or changes ordinary memory-access semantics. */
lib_status x86_core_base_machine_memory_read_reset_physical(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes, lib_bool observe_only);

lib_status x86_core_base_machine_memory_write_physical(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_uptr source, lib_uptr size, lib_bool cpu_access);

lib_status x86_core_base_machine_memory_query_physical(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_uptr size,
    x86_core_base_machine_memory_access access, x86_core_base_machine_memory_route *out_route,
    lib_bool cpu_access);

lib_status x86_core_base_machine_memory_query_cpu_cache(const x86_core_base_machine_memory_map *ram,
    lib_u32 physical, lib_bool reset_fetch, lib_bool check_fill,
    lib_u32 *out_address, lib_bool *out_fill_enabled);

void x86_core_base_machine_memory_reset(x86_core_base_machine_memory_map *ram);

lib_status x86_core_base_machine_memory_allocate_for(x86_core_base_machine_memory_map *ram, lib_size bytes);

/* Complete a proven instruction span without omitted side effects, or leave its bytes untouched. */
lib_bool x86_core_base_machine_memory_read_prefetch_span(x86_core_base_machine_memory_map *ram, lib_u32 physical,
    lib_uptr destination, lib_u8 bytes, lib_bool observe_only);

void x86_core_base_machine_memory_freeze_mappings(x86_core_base_machine_memory_map *ram);

/* Exclusive construction/teardown only; remove this owner's device routes and
 * write observers before destroying the callback context. */
void x86_core_base_machine_memory_unregister_owner(x86_core_base_machine_memory_map *ram, const void *owner);

lib_status x86_core_base_machine_memory_read_real_from(x86_core_base_machine_memory_map *ram, lib_u16 segment,
    lib_u16 offset, void *out_data, lib_size size);

lib_status x86_core_base_machine_memory_write_real_to(x86_core_base_machine_memory_map *ram, lib_u16 segment,
    lib_u16 offset, const void *in_data, lib_size size);

#endif
