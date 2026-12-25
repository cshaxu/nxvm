#ifndef APP_MYPC110_LPT_INTERFACE_H
#define APP_MYPC110_LPT_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"

typedef struct app_mypc110_lpt {
    lib_u8 control;
} app_mypc110_lpt;

lib_status app_mypc110_lpt_install_routes(x86_core_base_machine_context *machine,
    app_mypc110_lpt *lpt);

#endif
