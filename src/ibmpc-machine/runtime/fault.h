#ifndef IBMPC_MACHINE_RUNTIME_FAULT_H
#define IBMPC_MACHINE_RUNTIME_FAULT_H
#include "lib/types/scalar_interface.h"


#include "x86-core-base/machine/machine_interface.h"

typedef struct ibmpc_machine_runtime_instance ibmpc_machine_runtime_instance;

typedef struct ibmpc_machine_runtime_fault_outcome {
    lib_bool valid;
    x86_core_base_machine_run_result run;
    x86_core_base_cpu_diagnostic diagnostic;
} ibmpc_machine_runtime_fault_outcome;

void ibmpc_machine_runtime_fault_clear(ibmpc_machine_runtime_instance *session);
void ibmpc_machine_runtime_fault_capture(ibmpc_machine_runtime_instance *session,
    const x86_core_base_machine_run_result *run);
lib_i32 ibmpc_machine_runtime_fault_get(const ibmpc_machine_runtime_instance *session,
    ibmpc_machine_runtime_fault_outcome *out_outcome);

#endif
