#ifndef NXVM_MACHINE_RUNTIME_RUNNER_H
#define NXVM_MACHINE_RUNTIME_RUNNER_H
#include "lib/types/scalar_interface.h"


struct nxvm_machine_runtime_instance;

void nxvm_machine_runtime_runner_run(struct nxvm_machine_runtime_instance *session);

#endif
