#ifndef X86_NXVM_MACHINE_RUNNER_H
#define X86_NXVM_MACHINE_RUNNER_H
#include "lib/types/scalar_interface.h"


struct x86_nxvm_machine;

void x86_nxvm_machine_runner_run(struct x86_nxvm_machine *session);

#endif
