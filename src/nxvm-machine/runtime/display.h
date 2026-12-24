#ifndef NXVM_MACHINE_RUNTIME_DISPLAY_H
#define NXVM_MACHINE_RUNTIME_DISPLAY_H
#include "lib/types/scalar_interface.h"



#include "nxvm-hardware/board-base/display_interface.h"
struct nxvm_machine_runtime_instance;
void nxvm_machine_runtime_bind_display(struct nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_runtime_publish_display(struct nxvm_machine_runtime_instance *machine,
    lib_bool force);

#endif
