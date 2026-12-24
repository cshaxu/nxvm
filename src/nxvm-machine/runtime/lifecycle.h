/* Copyright 2012-2014 Neko. */

#ifndef NXVM_MACHINE_RUNTIME_LIFECYCLE_H
#define NXVM_MACHINE_RUNTIME_LIFECYCLE_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"



#include "nxvm-machine/runtime/machine_interface.h"
#include "nxvm-machine/runtime/control.h"

lib_status nxvm_machine_runtime_reset(nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_runtime_finish_reset(nxvm_machine_runtime_instance *machine, lib_status status);
void nxvm_machine_runtime_stop(nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_runtime_resume(nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_runtime_request_pause(nxvm_machine_runtime_instance *machine);

lib_status nxvm_machine_runtime_initialize(nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_runtime_finalize(nxvm_machine_runtime_instance *machine);

lib_status nxvm_machine_runtime_bind_execution_provider(nxvm_machine_runtime_instance *machine);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
