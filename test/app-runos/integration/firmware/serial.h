#ifndef APP_RUNOS_TEST_INTEGRATION_FIRMWARE_SERIAL_H
#define APP_RUNOS_TEST_INTEGRATION_FIRMWARE_SERIAL_H

#include "x86-core-base/machine/machine_interface.h"

/* Single polled COM1 trace. Reset with the guest, destroy after the Machine. */
lib_status app_runos_test_integration_firmware_serial_install(x86_core_base_machine_context *core);
void app_runos_test_integration_firmware_serial_reset(lib_bool acpi, lib_bool high);
lib_bool app_runos_test_integration_firmware_serial_complete(void);
void app_runos_test_integration_firmware_serial_destroy(void);

#endif
