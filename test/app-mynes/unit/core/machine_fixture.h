#ifndef MYNES_TEST_CORE_MACHINE_FIXTURE_H
#define MYNES_TEST_CORE_MACHINE_FIXTURE_H

#include "core/machine_interface.h"

void test_core_bus_write(core_machine *machine, lib_u16 address, lib_u8 value);
lib_u8 test_core_bus_read(core_machine *machine, lib_u16 address);
lib_u8 test_core_live_buttons(const core_machine *machine);
lib_u8 test_core_latch_buttons(core_machine *machine);
lib_u8 test_core_read_button(core_machine *machine);
core_machine *test_core_create_video_source(void);
/* Fill the returned frame before the next synchronous copy. */
lib_u16 *test_core_begin_frame(core_machine *machine);

#endif
