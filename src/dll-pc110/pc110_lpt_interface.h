#ifndef DLL_PC110_LPT_INTERFACE_H
#define DLL_PC110_LPT_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"

typedef struct dll_pc110_lpt {
    lib_u8 control;
} dll_pc110_lpt;

lib_status dll_pc110_lpt_install_routes(x86_core_base_machine_context *machine,
    dll_pc110_lpt *lpt);

#endif
