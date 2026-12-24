/* Copyright 2012-2014 Neko. */

#ifndef NXVM_MACHINE_RUNTIME_MACHINE_DEVICES_H
#define NXVM_MACHINE_RUNTIME_MACHINE_DEVICES_H
#include "lib/types/scalar_interface.h"

#include "x86-core-base/machine/machine_interface.h"

typedef struct nxvm_machine_runtime_instance nxvm_machine_runtime_instance;

lib_status nxvm_machine_runtime_devices_initialize_media(nxvm_machine_runtime_instance *session);
lib_status nxvm_machine_runtime_devices_bind_media(nxvm_machine_runtime_instance *session);
void nxvm_machine_runtime_devices_reset(nxvm_machine_runtime_instance *session);
void nxvm_machine_runtime_devices_finalize(nxvm_machine_runtime_instance *session);

#endif
