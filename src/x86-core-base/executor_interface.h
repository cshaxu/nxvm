#ifndef X86_CORE_BASE_EXECUTOR_INTERFACE_H
#define X86_CORE_BASE_EXECUTOR_INTERFACE_H

#include "lib/types/types_interface.h"

typedef struct x86_core_executor x86_core_executor;

/* The owner lends sorted, disjoint, page-aligned physical ranges through successful
 * destruction. A read-only range must not accept guest writes. */
typedef struct x86_core_region {
    lib_u32 address;
    lib_u64 bytes;
    lib_uptr backing;
    lib_bool writable;
} x86_core_region;

/* Width is in bytes. A failed operation terminates execution until reset.
 * The backend must not replay an accepted device operation. */
typedef lib_status (*x86_core_io_read)(void *owner, lib_u16 port,
    lib_u8 width, lib_u32 *out_value);
typedef lib_status (*x86_core_io_write)(void *owner, lib_u16 port,
    lib_u8 width, lib_u32 value);

typedef struct x86_core_plan {
    const x86_core_region *regions;
    lib_size count;
    lib_u16 cs;
    lib_u16 ip;
    void *owner;
    x86_core_io_read read;
    x86_core_io_write write;
} x86_core_plan;

typedef enum x86_core_exit {
    X86_CORE_EXIT_HALT,
    X86_CORE_EXIT_CANCELLED
} x86_core_exit;

lib_bool x86_core_plan_valid(const x86_core_plan *plan);

/* One link-selected implementation. Creation includes initial reset.
 * The plan array is only borrowed during creation. The device owner lives
 * as long as its backing. Reset does not clear memory or reset devices.
 * A non-null output after failed creation retains ownership solely for
 * retrying destroy. The backing must stay live until that succeeds. */
lib_status x86_core_executor_create(const x86_core_plan *plan,
    x86_core_executor **out);
lib_status x86_core_executor_reset(x86_core_executor *executor);
/* Run until exit or failure. Only cancel may overlap run. A kick does not
 * prove that the worker has stopped. Join the caller before destruction. */
lib_status x86_core_executor_run(x86_core_executor *executor,
    x86_core_exit *out);
lib_status x86_core_executor_cancel(x86_core_executor *executor);
/* Failure retains ownership. No operation except destroy may follow it. */
lib_status x86_core_executor_destroy(x86_core_executor *executor);

#endif
