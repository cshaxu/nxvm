#ifndef X86_CORE_BASE_MACHINE_MEMORY_INTERFACE_H
#define X86_CORE_BASE_MACHINE_MEMORY_INTERFACE_H
#include "lib/types/memory_interface.h"




#ifdef __cplusplus
extern "C" {
#endif

typedef struct x86_core_base_machine_context x86_core_base_machine_context;

/* Copied physical decoding into the single installed RAM backing. */
typedef struct x86_core_base_machine_memory_alias_config {
    lib_u32 physical_start;
    lib_u32 backing_start;
    lib_size bytes;
} x86_core_base_machine_memory_alias_config;

/* Construction-only, owning executor thread. Publish the entire batch or none;
 * selected aliases take precedence over unselected fallback decoding. */
lib_status x86_core_base_machine_install_memory_aliases(x86_core_base_machine_context *machine,
    const x86_core_base_machine_memory_alias_config *aliases, lib_size count,
    lib_bool selected);
/* Reconfigure one already-installed board alias.  This is for a board-owned
 * runtime decode register; it neither adds storage nor changes the backing. */
lib_status x86_core_base_machine_set_memory_alias_decode(x86_core_base_machine_context *machine,
    lib_u32 physical_start, lib_size bytes, lib_bool selected,
    lib_bool writable);

typedef void (*x86_core_base_machine_memory_parity_fault_observer)(void *owner,
    lib_u32 physical);

typedef void (*x86_core_base_machine_memory_write_observer)(void *owner,
    lib_u32 physical, lib_uptr bytes);

/* Copied at registration. Watch original physical addresses, inclusive.
 * Notify once per overlapping backing write with its full address and size. */
typedef struct x86_core_base_machine_memory_watch {
    lib_u32 first;
    lib_u32 last;
    x86_core_base_machine_memory_write_observer callback;
} x86_core_base_machine_memory_watch;

/* Inclusive physical window and its reset-selected suppressed address lines.
 * Zero clear bits give identity decoding. Board composition supplies any
 * hardware-specific window; raw reset overlays are resolved before this. */
typedef struct x86_core_base_machine_address_decode {
    lib_u32 first;
    lib_u32 last;
    lib_u32 reset_clear_mask;
} x86_core_base_machine_address_decode;
typedef enum x86_core_base_machine_memory_access {
    X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ = 0,
    X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE
} x86_core_base_machine_memory_access;

/* Called only after this route has claimed an access and its query, read or
 * write callback returns a terminal status. UNSUPPORTED is a normal decline
 * and never reaches this observer. */
typedef void (*x86_core_base_machine_memory_device_failure_observer)(void *owner,
    lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access, lib_status status);

typedef enum x86_core_base_machine_memory_route {
    X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM = 0,
    X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER
} x86_core_base_machine_memory_route;

/* A composition-owned device may claim a configured physical range.  Returning
 * LIB_STATUS_UNSUPPORTED from query leaves the range available to the next
 * registered device or ordinary RAM. The same applies to an ordinary read or
 * write declining after a successful query. Do not replay the declined
 * operation on split bytes. Other failures are terminal. Read callbacks
 * with observe_only return the same bytes without changing device state. Query
 * is always observational; inspection never falls back to an operational read. */
typedef lib_status (*x86_core_base_machine_memory_device_read)(void *owner,
    lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only);
/* Optional instruction-fetch source for a decoded memory provider.  When it
 * is absent, instruction fetches use read.  It exists for hardware whose ROM
 * remains executable while the same physical window exposes writable shadow
 * RAM to data accesses. */
typedef lib_status (*x86_core_base_machine_memory_device_instruction_read)(void *owner,
    lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only);
/* UNSUPPORTED declines without effects. Other write errors may retain an
 * accepted prefix; Core cancellation cannot undo device publication. */
typedef lib_status (*x86_core_base_machine_memory_device_write)(void *owner,
    lib_u32 physical, lib_uptr source,
    lib_uptr bytes);
typedef lib_status (*x86_core_base_machine_memory_device_query)(void *owner,
    lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access);

/* An opt-in probe must be observational and accept only whole lines whose
 * operational read succeeds with the same bytes as byte reads, whose fetch
 * and data views agree, and whose reads have no side effects. */
typedef lib_bool (*x86_core_base_machine_memory_device_cache_probe)(void *owner,
    lib_u32 physical, lib_size bytes);

/* Borrow a stable read-only view shared by ordinary reads and instruction fetch.
 * A null result declines the complete span. Before the next CPU entry,
 * signal a decode change on bank switches even if the extent is unchanged.
 * Storage remains live through Machine destruction. */
typedef const lib_u8 *(*x86_core_base_machine_memory_device_read_span)(void *owner,
    lib_u32 physical, lib_size bytes);

/* For direct guest mapping. Release the original allocation with lib_release. */
lib_u8 *x86_core_base_machine_memory_allocate_pages(lib_size bytes, void **allocation);

typedef struct x86_core_base_machine_memory_device_callbacks {
    x86_core_base_machine_memory_device_read read;
    x86_core_base_machine_memory_device_write write;
    x86_core_base_machine_memory_device_query query;
} x86_core_base_machine_memory_device_callbacks;

typedef enum x86_core_base_machine_memory_provider_mode {
    X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD = 0,
    X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY,
    X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY,
    X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT,
    X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_FALLBACK,
    /* CPU physical overlay before ordinary aliases/address-line decoding.
     * DMA never sees this provider; its ordinary RAM/device route is retained. */
    X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_OVERLAY,
    /* A replacement whose partial windows may split a lower wide route. */
    X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT_PARTIAL,
    /* CPU overlay with uniform, page-aligned decode. A full-page query
     * returning UNSUPPORTED certifies that every subaccess in that
     * direction passes through. Publish decode changes before re-entry.
     * An active read span may lend a live read-only CPU view. */
    X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_PAGE_OVERLAY,
    /* CPU page overlay backed by mutable private RAM. When both page
     * queries succeed, the owner guarantees the lent span is also the
     * entire write view. Stores cannot fail or have other effects.
     * Revoke before changing that guarantee. DMA keeps its own route. */
    X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_RAM_OVERLAY,
    /* Same private RAM contract, with optional direct CPU write tracking.
     * The owner observes callback writes and every non-CPU writer itself. */
    X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_TRACKED_RAM_OVERLAY
} x86_core_base_machine_memory_provider_mode;

typedef struct x86_core_base_machine_memory_device_route {
    lib_u32 physical_start;
    lib_size bytes;
    x86_core_base_machine_memory_device_callbacks callbacks;
    x86_core_base_machine_memory_provider_mode mode;
    x86_core_base_machine_memory_device_failure_observer failure;
} x86_core_base_machine_memory_device_route;

typedef struct x86_core_base_machine_memory_parity_config {
    lib_size bytes;
    x86_core_base_machine_memory_parity_fault_observer fault;
} x86_core_base_machine_memory_parity_config;

typedef void (*x86_core_base_machine_dma_device_effect)(void *owner,
    lib_u8 channel, lib_u16 *value);

/* Publish routes, optional parity and optional write observer as one owner
 * transaction. Replacement routes override lower ROM/RAM only when queried
 * as present; reset overlays decode before ordinary address-line decoding. An
 * observer-only registration has zero routes. */
lib_status x86_core_base_machine_install_memory_device_routes(x86_core_base_machine_context *machine,
    const x86_core_base_machine_memory_device_route *routes, lib_size count,
    const x86_core_base_machine_memory_watch *observer,
    const x86_core_base_machine_memory_parity_config *parity, void *owner);
/* Owning execution thread: move or disable an owner's single decoded
 * overlay or CPU RAM overlay. Both RAM variants stay page aligned. Zero
 * bytes disables it. Both old and new CPU memory views are invalidated. */
lib_status x86_core_base_machine_set_memory_device_range(x86_core_base_machine_context *machine,
    const void *owner, lib_u32 physical_start, lib_size bytes);
/* Owning execution thread: reindex the extent of one existing decoded overlay
 * whose device already implements the live mapping. Zero bytes disables it.
 * Invalidates routing and plain-memory proofs. Use the notifying move when
 * prefetched bytes or CPU-model cache state must also be invalidated. */
lib_status x86_core_base_machine_reindex_memory_device_range(x86_core_base_machine_context *machine,
    const void *owner, lib_u32 physical_start, lib_size bytes);

lib_status x86_core_base_machine_remove_memory_device_routes(x86_core_base_machine_context *machine,
    const void *owner);
/* Select an optional immutable executable source for all routes owned by this
 * composition.  Returning UNSUPPORTED falls back to the route's ordinary
 * read callback.  The setter is construction-only. */
lib_status x86_core_base_machine_set_memory_instruction_read(x86_core_base_machine_context *machine,
    const void *owner, x86_core_base_machine_memory_device_instruction_read read);
/* Construction-only: providers without a probe remain non-cacheable. */
lib_status x86_core_base_machine_set_memory_cache_probe(x86_core_base_machine_context *machine,
    const void *owner, x86_core_base_machine_memory_device_cache_probe probe);
/* Construction-only. Ordinary memory callbacks remain authoritative on decline. */
lib_status x86_core_base_machine_set_memory_read_span(x86_core_base_machine_context *machine,
    const void *owner, x86_core_base_machine_memory_device_read_span read);
/* Copy bytes through the observational route without changing guest state. */
lib_status x86_core_base_machine_memory_inspect(const x86_core_base_machine_context *machine,
    lib_u32 physical, void *out_data, lib_size byte_count);
lib_status x86_core_base_machine_memory_read(
    const x86_core_base_machine_context *machine,
    lib_u32 physical,
    void *out_data,
    lib_size byte_count);

lib_status x86_core_base_machine_memory_write(
    x86_core_base_machine_context *machine,
    lib_u32 physical,
    const void *data,
    lib_size size);

/* Queries one complete physical range without exposing storage or invoking a
 * provider data callback. A split reports PROVIDER if any byte selects a
 * device. An operation can still decline after the query. Valid only at a
 * stopped or paused boundary. */
lib_status x86_core_base_machine_memory_query(
    const x86_core_base_machine_context *machine,
    lib_u32 physical,
    lib_size size,
    x86_core_base_machine_memory_access access,
    x86_core_base_machine_memory_route *out_route);

lib_status x86_core_base_machine_set_address_clear_mask(
    x86_core_base_machine_context *machine,
    lib_u32 clear_mask);

/* Board signals may change address lines while the guest runs. The paused setter
 * above keeps its separate lifecycle restriction. */
lib_status x86_core_base_machine_signal_address_clear_mask(x86_core_base_machine_context *machine,
    lib_u32 clear_mask);
lib_status x86_core_base_machine_observe_address_clear_mask(const x86_core_base_machine_context *machine,
    lib_u32 *out_clear_mask);

/* Owning execution thread, including a board output callback. Invalidate old
 * CPU cache/prefetch bytes when a provider changes its physical memory view.
 * This is not a guest write or a DMA snoop and does not advance guest time. */
void x86_core_base_machine_signal_memory_decode_change(x86_core_base_machine_context *machine,
    lib_u32 physical, lib_size bytes);

/* One Core-owned DMA memory transaction. Device effects occur only between
 * begin and memory, or between memory and commit, respectively. */
lib_status x86_core_base_machine_dma_memory_cycle(x86_core_base_machine_context *machine,
    lib_u32 physical, lib_u8 bytes, lib_u8 channel,
    x86_core_base_machine_memory_access access, lib_u16 *value,
    x86_core_base_machine_dma_device_effect before_memory,
    x86_core_base_machine_dma_device_effect after_memory, void *device_owner);

#ifdef __cplusplus
}
#endif

#endif
