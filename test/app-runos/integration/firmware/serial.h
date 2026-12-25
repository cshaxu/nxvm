#ifndef RUNOS_TEST_FIRMWARE_SERIAL_H
#define RUNOS_TEST_FIRMWARE_SERIAL_H

#include "x86-core-base/machine/machine_interface.h"

/* Single polled COM1 trace. Reset with the guest, destroy after the Machine. */
lib_status runos_serial_install(x86_core_base_machine_context *core);
void runos_serial_reset(lib_bool acpi);
lib_bool runos_serial_complete(void);
void runos_serial_destroy(void);

#endif
