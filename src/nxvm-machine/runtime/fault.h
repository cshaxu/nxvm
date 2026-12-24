#ifndef NXVM_MACHINE_RUNTIME_FAULT_H
#define NXVM_MACHINE_RUNTIME_FAULT_H
#include "lib/types/scalar_interface.h"


#include "x86-core-base/machine/machine_interface.h"

typedef struct nxvm_machine_runtime_instance nxvm_machine_runtime_instance;

typedef struct nxvm_machine_runtime_fault_outcome {
    lib_bool valid;
    x86_core_base_machine_run_result run;
    x86_core_base_cpu_diagnostic diagnostic;
} nxvm_machine_runtime_fault_outcome;

void nxvm_machine_runtime_fault_clear(nxvm_machine_runtime_instance *session);
void nxvm_machine_runtime_fault_capture(nxvm_machine_runtime_instance *session,
    const x86_core_base_machine_run_result *run);
lib_i32 nxvm_machine_runtime_fault_get(const nxvm_machine_runtime_instance *session,
    nxvm_machine_runtime_fault_outcome *out_outcome);

#endif
