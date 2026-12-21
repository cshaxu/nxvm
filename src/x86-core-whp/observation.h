#ifndef X86_CORE_WHP_OBSERVATION_H
#define X86_CORE_WHP_OBSERVATION_H

#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/interrupt_interface.h"

void whp_wake_active(x86_core_executor *executor);
void whp_connect_interrupts(x86_core_executor *executor,
    const x86_core_machine_interrupt_source *source);

/* Freeze the native timer between Machine service budgets. */
lib_status whp_partition_time(x86_core_executor *executor, lib_bool running);

/* Stopped observation only. Keep debug traffic off the VP run path. */
lib_status whp_read_ds(const x86_core_executor *executor, lib_u32 *out);

#endif
