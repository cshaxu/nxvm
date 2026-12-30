#ifndef DLL_NES_TEST_MACHINE_ROM_FIXTURE_INTERFACE_H
#define DLL_NES_TEST_MACHINE_ROM_FIXTURE_INTERFACE_H

#include "machine/driver_interface.h"
#include "machine/execution_interface.h"
#include "../core/machine_fixture_interface.h"

/* Borrow the loaded Core until media replacement or driver teardown. */
dll_nes_core_machine *dll_nes_test_machine_driver_core(dll_nes_machine_driver *driver);
lib_u32 dll_nes_test_machine_driver_audio_queued(const dll_nes_machine_driver *driver);
/* Conversion-only driver borrows the supplied Core and owns no devices. */
dll_nes_machine_driver *dll_nes_test_machine_conversion_create(dll_nes_core_machine *machine, lib_bool text);

#endif
