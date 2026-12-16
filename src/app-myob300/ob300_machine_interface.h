#ifndef MYOB300_MACHINE_INTERFACE_H
#define MYOB300_MACHINE_INTERFACE_H

#include "x86-nxvm/machine/input_interface.h"

/* Product checks image identity after this size-checked load. The
 * construction owns the loaded bytes until Machine releases the profile. */
lib_status myob300_machine_prepare(const x86_nxvm_machine_config *config,
    const char *system_card_path, x86_nxvm_machine_construction *out);

#endif
