/* Copyright 2012-2014 Neko. */

#ifndef IBMPC_MACHINE_RUNTIME_MACHINE_DEVICES_H
#define IBMPC_MACHINE_RUNTIME_MACHINE_DEVICES_H
#include "lib/types/scalar_interface.h"

#include "x86-core-base/machine/machine_interface.h"

typedef struct ibmpc_machine_runtime_instance ibmpc_machine_runtime_instance;

lib_status ibmpc_machine_runtime_devices_initialize_media(ibmpc_machine_runtime_instance *session);
lib_status ibmpc_machine_runtime_devices_bind_media(ibmpc_machine_runtime_instance *session);
void ibmpc_machine_runtime_devices_reset(ibmpc_machine_runtime_instance *session);
void ibmpc_machine_runtime_devices_finalize(ibmpc_machine_runtime_instance *session);

#endif
