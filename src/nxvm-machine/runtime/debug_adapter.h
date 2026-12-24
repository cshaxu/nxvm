#ifndef NXVM_MACHINE_RUNTIME_DEBUG_ADAPTER_H
#define NXVM_MACHINE_RUNTIME_DEBUG_ADAPTER_H
#include "lib/types/scalar_interface.h"


#include "emulator/machine/machine_interface.h"
#include "x86-debug/product/protocol_interface.h"

#include "nxvm-machine/runtime/machine_interface.h"

lib_status nxvm_machine_runtime_debug_execute(void *context,
    const void *request, lib_size request_size,
    void *response, lib_size response_capacity, lib_size *response_size);

#endif
