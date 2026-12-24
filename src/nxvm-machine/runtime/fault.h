#ifndef NXVM_MACHINE_FAULT_H
#define NXVM_MACHINE_FAULT_H
#include "lib/types/scalar_interface.h"


#include "x86-core-base/machine/machine_interface.h"

typedef struct nxvm_machine nxvm_machine;

typedef struct nxvm_machine_fault_outcome {
    lib_bool valid;
    x86_core_machine_run_result run;
    x86_core_cpu_diagnostic diagnostic;
} nxvm_machine_fault_outcome;

void nxvm_machine_fault_clear(nxvm_machine *session);
void nxvm_machine_fault_capture(nxvm_machine *session,
    const x86_core_machine_run_result *run);
lib_i32 nxvm_machine_fault_get(const nxvm_machine *session,
    nxvm_machine_fault_outcome *out_outcome);

#endif
