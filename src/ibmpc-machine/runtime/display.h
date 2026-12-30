#ifndef IBMPC_MACHINE_RUNTIME_DISPLAY_H
#define IBMPC_MACHINE_RUNTIME_DISPLAY_H
#include "lib/types/scalar_interface.h"



#include "ibmpc-hardware/board-base/display_interface.h"
struct ibmpc_machine_runtime_instance;
void ibmpc_machine_runtime_bind_display(struct ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_runtime_publish_display(struct ibmpc_machine_runtime_instance *machine,
    lib_bool force);

#endif
