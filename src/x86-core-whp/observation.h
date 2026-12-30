#ifndef X86_CORE_WHP_OBSERVATION_H
#define X86_CORE_WHP_OBSERVATION_H

#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/interrupt_interface.h"

/* Only native VP entry needs a host timer. Machine retains ownership of
 * the device deadline and caller's remaining ticks. */
struct x86_core_base_machine_context;
typedef lib_u32 (*x86_core_whp_interval)(const struct x86_core_base_machine_context *, lib_u64);
lib_status x86_core_whp_run_scheduled(x86_core_base_executor *executor, const struct x86_core_base_machine_context *machine,
    lib_u64 remaining, x86_core_whp_interval interval, x86_core_base_run_result *out);

void x86_core_whp_wake_active(x86_core_base_executor *executor);
void x86_core_whp_connect_interrupts(x86_core_base_executor *executor,
    const x86_core_base_machine_interrupt_source *source);

/* Freeze the native timer between Machine service budgets. */
lib_status x86_core_whp_partition_time(x86_core_base_executor *executor, lib_bool running);

/* Stopped observation only. Keep debug traffic off the VP run path. */
lib_bool x86_core_whp_take_clean(x86_core_base_executor *executor,
    lib_u32 address, lib_uptr backing, lib_size bytes);
lib_status x86_core_whp_read_ds(const x86_core_base_executor *executor, lib_u32 *out);

#endif
