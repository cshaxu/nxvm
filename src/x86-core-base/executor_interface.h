#ifndef X86_CORE_BASE_EXECUTOR_INTERFACE_H
#define X86_CORE_BASE_EXECUTOR_INTERFACE_H

#include "x86-core-base/port_interface.h"

typedef struct x86_core_executor x86_core_executor;

/* The owner lends sorted, disjoint, page-aligned physical ranges through successful
 * destruction. A read-only range must not accept guest writes. */
typedef struct x86_core_region {
    lib_u32 address;
    lib_u64 bytes;
    lib_uptr backing;
    lib_bool writable;
    /* Only direct, checked parity pages may borrow this owner. Keep the
     * backing and parity configuration fixed while the VP owns them. */
    struct x86_core_memory_map *parity_map;
} x86_core_region;

typedef struct x86_core_devices {
    lib_status (*memory)(void *owner, lib_u32 address, lib_u8 bytes,
        lib_bool write, lib_u8 *data);
    lib_bool (*interrupt_pending)(void *owner);
    lib_status (*acknowledge_interrupt)(void *owner, lib_u8 *vector);
} x86_core_devices;

typedef struct x86_core_plan {
    const x86_core_region *regions;
    lib_size count;
    lib_u16 cs;
    lib_u16 ip;
    void *owner;
    x86_core_port_bus ports;
    x86_core_devices devices;
} x86_core_plan;

typedef enum x86_core_exit {
    X86_CORE_EXIT_HALT,
    X86_CORE_EXIT_CANCELLED,
    X86_CORE_EXIT_TRANSFER,
    X86_CORE_EXIT_INTERRUPT_WINDOW,
    /* IF is clear. A pending maskable interrupt cannot wake this VP. */
    X86_CORE_EXIT_HALT_MASKED
} x86_core_exit;

/* Updates accept a device hole (zero backing, not writable). Initial
 * plans contain only backed ranges, with holes omitted. */
lib_bool x86_core_region_valid(const x86_core_region *region);
lib_bool x86_core_plan_valid(const x86_core_plan *plan);

/* One link-selected implementation. Creation includes initial reset.
 * The plan array is only borrowed during creation. The device owner lives
 * as long as its backing. Reset does not clear memory or reset devices.
 * A non-null output after failed creation retains ownership solely for
 * retrying destroy. The backing must stay live until that succeeds. */
lib_status x86_core_executor_create(const x86_core_plan *plan,
    x86_core_executor **out);
lib_status x86_core_executor_reset(x86_core_executor *executor);
/* Replace pages while outside run. The same backing lifetime applies
 * as at creation. A device hole withdraws an existing mapping and sends
 * subsequent accesses through the device path. A failed native update
 * requires reset and remapping. */
lib_status x86_core_executor_map(x86_core_executor *executor,
    const x86_core_region *region);
/* Return after each serviced instruction so the owner can advance devices.
 * An interrupt window permits a fresh pending check at the next entry.
 * Do not resume HLT until a wake source exists. Errors require reset.
 * Only cancel may overlap run. A kick does not
 * prove that the worker has stopped. Join the caller before destruction. */
lib_status x86_core_executor_run(x86_core_executor *executor,
    x86_core_exit *out);
lib_status x86_core_executor_cancel(x86_core_executor *executor);
/* Failure retains ownership. No operation except destroy may follow it. */
lib_status x86_core_executor_destroy(x86_core_executor *executor);

#endif
