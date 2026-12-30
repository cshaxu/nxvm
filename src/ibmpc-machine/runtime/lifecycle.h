/* Copyright 2012-2014 Neko. */

#ifndef IBMPC_MACHINE_RUNTIME_LIFECYCLE_H
#define IBMPC_MACHINE_RUNTIME_LIFECYCLE_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"



#include "ibmpc-machine/runtime/machine_interface.h"
#include "ibmpc-machine/runtime/control.h"

lib_status ibmpc_machine_runtime_reset(ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_runtime_finish_reset(ibmpc_machine_runtime_instance *machine, lib_status status);
void ibmpc_machine_runtime_stop(ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_runtime_resume(ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_runtime_request_pause(ibmpc_machine_runtime_instance *machine);

lib_status ibmpc_machine_runtime_initialize(ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_runtime_finalize(ibmpc_machine_runtime_instance *machine);

lib_status ibmpc_machine_runtime_bind_execution_provider(ibmpc_machine_runtime_instance *machine);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
