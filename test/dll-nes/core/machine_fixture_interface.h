#ifndef DLL_NES_TEST_CORE_MACHINE_FIXTURE_H
#define DLL_NES_TEST_CORE_MACHINE_FIXTURE_H

#include "core/machine_interface.h"

void dll_nes_test_core_bus_write(dll_nes_core_machine *machine, lib_u16 address, lib_u8 value);
lib_u8 dll_nes_test_core_bus_read(dll_nes_core_machine *machine, lib_u16 address);
lib_u8 dll_nes_test_core_live_buttons(const dll_nes_core_machine *machine);
lib_u8 dll_nes_test_core_latch_buttons(dll_nes_core_machine *machine);
lib_u8 dll_nes_test_core_read_button(dll_nes_core_machine *machine);
dll_nes_core_machine *dll_nes_test_core_create_video_source(void);
/* Fill the returned frame before the next synchronous copy. */
lib_u16 *dll_nes_test_core_begin_frame(dll_nes_core_machine *machine);


typedef struct dll_nes_test_core_counters {
    lib_u32 frames;
    lib_u32 samples;
    lib_u64 dropped;
    lib_u8 captured;
    lib_bool strobe;
} dll_nes_test_core_counters;

dll_nes_test_core_counters dll_nes_test_core_read_counters(const dll_nes_core_machine *machine);
lib_u32 dll_nes_test_core_mapper(const dll_nes_core_machine *machine);
void dll_nes_test_core_check_mmc1(const dll_nes_core_machine *machine);
void dll_nes_test_core_check_visual_rom(const dll_nes_core_machine *machine);

dll_nes_core_observation dll_nes_test_core_state(const dll_nes_core_machine *machine);

#endif
