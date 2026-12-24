/* Copyright 2012-2014 Neko. */

#ifndef NXVM_MACHINE_LIFECYCLE_H
#define NXVM_MACHINE_LIFECYCLE_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"



#include "nxvm-machine/runtime/machine_interface.h"
#include "nxvm-machine/runtime/control.h"

lib_status nxvm_machine_reset(nxvm_machine *machine);
lib_status nxvm_machine_finish_reset(nxvm_machine *machine, lib_status status);
void nxvm_machine_stop(nxvm_machine *machine);
lib_status nxvm_machine_resume(nxvm_machine *machine);
lib_status nxvm_machine_request_pause(nxvm_machine *machine);

lib_status nxvm_machine_initialize(nxvm_machine *machine);
lib_status nxvm_machine_finalize(nxvm_machine *machine);

lib_status nxvm_machine_bind_execution_provider(nxvm_machine *machine);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
