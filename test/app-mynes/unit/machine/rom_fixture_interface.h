#ifndef MYNES_ROM_FIXTURE_INTERFACE_H
#define MYNES_ROM_FIXTURE_INTERFACE_H

#include "machine/driver_interface.h"
#include "machine/execution_interface.h"
#include "../core/machine_fixture_interface.h"

/* Borrow the loaded Core until media replacement or driver teardown. */
core_machine *test_driver_core(machine_driver *driver);
lib_u32 test_driver_audio_queued(const machine_driver *driver);
/* Conversion-only driver borrows the supplied Core and owns no devices. */
machine_driver *test_conversion_create(core_machine *machine, lib_bool text);

#endif
