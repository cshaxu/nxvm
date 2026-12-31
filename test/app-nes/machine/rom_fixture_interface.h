#ifndef APP_NES_TEST_MACHINE_ROM_FIXTURE_INTERFACE_H
#define APP_NES_TEST_MACHINE_ROM_FIXTURE_INTERFACE_H

#include "machine/driver_interface.h"
#include "machine/execution_interface.h"
#include "../core/machine_fixture_interface.h"

/* Borrow the loaded Core until media replacement or driver teardown. */
app_nes_core_machine *app_nes_test_machine_driver_core(app_nes_machine_driver *driver);
lib_u32 app_nes_test_machine_driver_audio_queued(const app_nes_machine_driver *driver);
/* Conversion-only driver borrows the supplied Core and owns no devices. */
app_nes_machine_driver *app_nes_test_machine_conversion_create(app_nes_core_machine *machine, lib_bool text);

#endif
