#ifndef APP_OB300_MACHINE_INTERFACE_H
#define APP_OB300_MACHINE_INTERFACE_H

#include "ibmpc-machine/runtime/input_interface.h"

/* Product checks image identity after this size-checked load. The
 * construction owns the loaded bytes until Machine releases the profile. */
lib_status app_ob300_machine_prepare(const ibmpc_machine_runtime_config *config,
    const char *system_card_path, ibmpc_machine_runtime_construction *out);

#endif
