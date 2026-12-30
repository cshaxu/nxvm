#ifndef X86_CORE_BASE_EXECUTOR_INTERFACE_H
#define X86_CORE_BASE_EXECUTOR_INTERFACE_H

#include "x86-core-base/port_interface.h"
#include "x86-core-base/processor_interface.h"

typedef struct x86_core_base_executor x86_core_base_executor;

/* The owner lends sorted, disjoint, page-aligned physical ranges through successful
 * destruction. A read-only range must not accept guest writes. */
typedef struct x86_core_base_region {
    lib_u32 address;
    lib_u64 bytes;
    lib_uptr backing;
    lib_bool writable;
    /* Only direct, checked parity pages may borrow this owner. Keep the
     * backing and parity configuration fixed while the VP owns them. */
    struct x86_core_base_machine_memory_map *parity_map;
    lib_bool track_dirty;
} x86_core_base_region;

typedef struct x86_core_base_devices {
    lib_status (*memory)(void *owner, lib_u32 address, lib_u8 bytes,
        lib_bool write, lib_u8 *data);
    lib_bool (*interrupt_pending)(void *owner);
    lib_status (*acknowledge_interrupt)(void *owner, lib_u8 *vector);
} x86_core_base_devices;

/* Owned by the serialized Machine caller, valid until executor release.
 * Keep a short pulse pending independently of the electrical level. */
typedef struct x86_core_base_smi_input x86_core_base_smi_input;

typedef struct x86_core_base_plan {
    struct x86_core_base_machine_memory_map *memory;
    lib_u16 cs;
    lib_u16 ip;
    /* Reset CS can have a hidden base different from selector << 4. */
    lib_u32 cs_base;
    void *owner;
    x86_core_base_port_bus ports;
    lib_bool (*input_words)(void *owner, lib_u16 port, lib_u32 address, lib_u32 count);
    x86_core_base_devices devices;
    /* Machine supplies the nominal service rate. No instruction timing claim. */
    lib_u32 ticks_per_second;
    x86_core_base_smi_input *smi;
    lib_bool observe_input_repeats;
    lib_bool local_apic;
} x86_core_base_plan;

typedef enum x86_core_base_exit {
    X86_CORE_BASE_EXIT_HALT,
    X86_CORE_BASE_EXIT_CANCELLED,
    X86_CORE_BASE_EXIT_TRANSFER,
    X86_CORE_BASE_EXIT_INTERRUPT_WINDOW,
    /* IF is clear. A pending maskable interrupt cannot wake this VP. */
    X86_CORE_BASE_EXIT_HALT_MASKED
} x86_core_base_exit;

/* Service in Machine ticks, including exit completion and excluding gaps
 * between calls. Only Machine advances devices, and only for nonzero ticks.
 * A fractional interval carries into the next entry. */
typedef struct x86_core_base_run_result {
    x86_core_base_exit reason;
    lib_u64 service_ticks;
    /* Same scalar IN site, port and width on adjacent VP exits. */
    lib_bool repeated_input;
} x86_core_base_run_result;

lib_bool x86_core_base_region_valid(const x86_core_base_region *region);
lib_bool x86_core_base_plan_valid(const x86_core_base_plan *plan);

/* One link-selected implementation. Creation includes initial reset.
 * The frozen map and device owner are borrowed until destruction.
 * Change routes only between VP entries, never free loaned backing.
 * Reset does not clear memory or reset devices.
 * A non-null output after failed creation retains ownership solely for
 * retrying destroy. The backing must stay live until that succeeds. */
lib_status x86_core_base_executor_create(const x86_core_base_plan *plan,
    x86_core_base_executor **out);
lib_status x86_core_base_executor_reset(x86_core_base_executor *executor);
/* Copy the architectural position between successful entries or after reset. */
lib_status x86_core_base_executor_capture_state(const x86_core_base_executor *executor,
    x86_core_base_cpu_state *out);
/* Latch one edge between runs. The VP owns NMI masking and IRET. */
lib_status x86_core_base_executor_signal_nmi(x86_core_base_executor *executor);
/* Return after each serviced instruction so the owner can advance devices.
 * An interrupt window permits a fresh pending check at the next entry.
 * Without a deliverable wake a halted VP reports the same halt and
 * zero elapsed time. Execution errors require reset.
 * budget_us is a positive host service interval, not a guest time source.
 * Expiration requests the same exit as cancel. Dispatch and host scheduling
 * can delay it. Only cancel may overlap run. A kick does not
 * prove that the worker has stopped. Join the caller before destruction. */
lib_status x86_core_base_executor_run(x86_core_base_executor *executor,
    lib_u32 budget_us, x86_core_base_run_result *out);
lib_status x86_core_base_executor_cancel(x86_core_base_executor *executor);
/* Failure retains ownership. No operation except destroy may follow it. */
lib_status x86_core_base_executor_destroy(x86_core_base_executor *executor);

#endif
