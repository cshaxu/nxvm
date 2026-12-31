#ifndef IBMPC_MACHINE_BACKEND_STARTUP_INTERFACE_H
#define IBMPC_MACHINE_BACKEND_STARTUP_INTERFACE_H
#include "exe-nxvm/nxvm_backend_interface.h"
#include "ibmpc-machine/backend/factory_interface.h"

/* Compose the caller-selected configuration name beside its executable. */
lib_status ibmpc_machine_backend_ini_executable_path(const char *name, lib_u8 *path,
    lib_size capacity);

lib_i32 ibmpc_machine_backend_run(const nxvm_backend_product *product,
    const ibmpc_machine_backend_request *request, const ibmpc_machine_backend_machine_binding *binding);

#endif
