#ifndef APP_MYOB300_MACHINE_INTERFACE_H
#define APP_MYOB300_MACHINE_INTERFACE_H

#include "nxvm-machine/runtime/input_interface.h"

/* Product checks image identity after this size-checked load. The
 * construction owns the loaded bytes until Machine releases the profile. */
lib_status app_myob300_machine_prepare(const nxvm_machine_runtime_config *config,
    const char *system_card_path, nxvm_machine_runtime_construction *out);

#endif
