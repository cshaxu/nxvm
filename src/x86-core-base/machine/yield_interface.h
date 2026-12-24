#ifndef X86_CORE_BASE_MACHINE_YIELD_INTERFACE_H
#define X86_CORE_BASE_MACHINE_YIELD_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

/* A device or concurrent host caller can shorten the active budget.
 * Yield at a safe boundary (STOP_BUDGET unless another stop wins).
 * Not a join. Does not reset the CPU or carry into the next run.
 * The owner must quiesce callers before destroying the Machine. */
void x86_core_base_machine_yield_budget(x86_core_base_machine_context *machine);

#ifdef __cplusplus
}
#endif
#endif
