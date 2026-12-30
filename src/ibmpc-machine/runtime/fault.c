#include "lib/types/memory_interface.h"

#include "ibmpc-machine/runtime/fault.h"
#include "ibmpc-machine/runtime/machine_private.h"

void ibmpc_machine_runtime_fault_clear(ibmpc_machine_runtime_instance *session)
{
    if (session != LIB_NULL) {
        lib_memory_set(&session->fault_outcome, 0, sizeof(session->fault_outcome));
    }
}

void ibmpc_machine_runtime_fault_capture(ibmpc_machine_runtime_instance *session,
    const x86_core_base_machine_run_result *run)
{
    if (session == LIB_NULL || run == LIB_NULL) return;
    ibmpc_machine_runtime_fault_clear(session);
    session->fault_outcome.valid = LIB_TRUE;
    session->fault_outcome.run = *run;
    (void)x86_core_base_machine_get_cpu_diagnostic(session->x86_core_base_machine_context,
        &session->fault_outcome.diagnostic);
}

lib_i32 ibmpc_machine_runtime_fault_get(const ibmpc_machine_runtime_instance *session,
    ibmpc_machine_runtime_fault_outcome *out_outcome)
{
    if (session == LIB_NULL || out_outcome == LIB_NULL) return 1;
    *out_outcome = session->fault_outcome;
    return 0;
}
