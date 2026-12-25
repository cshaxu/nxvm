#ifndef APP_MYNES_TEST_MACHINE_ROM_FIXTURE_INTERFACE_H
#define APP_MYNES_TEST_MACHINE_ROM_FIXTURE_INTERFACE_H

#include "machine/driver_interface.h"
#include "machine/execution_interface.h"
#include "../core/machine_fixture_interface.h"

/* Borrow the loaded Core until media replacement or driver teardown. */
app_mynes_core_machine *app_mynes_test_machine_driver_core(app_mynes_machine_driver *driver);
lib_u32 app_mynes_test_machine_driver_audio_queued(const app_mynes_machine_driver *driver);
/* Conversion-only driver borrows the supplied Core and owns no devices. */
app_mynes_machine_driver *app_mynes_test_machine_conversion_create(app_mynes_core_machine *machine, lib_bool text);

#endif
