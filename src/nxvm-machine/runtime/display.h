#ifndef NXVM_MACHINE_DISPLAY_BRIDGE_H
#define NXVM_MACHINE_DISPLAY_BRIDGE_H
#include "lib/types/scalar_interface.h"



#include "nxvm-hardware/board-base/display_interface.h"
struct nxvm_machine;
void nxvm_machine_bind_display(struct nxvm_machine *machine);
lib_status nxvm_machine_publish_display(struct nxvm_machine *machine,
    lib_bool force);

#endif
