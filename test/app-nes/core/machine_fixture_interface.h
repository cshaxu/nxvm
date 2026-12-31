#ifndef APP_NES_TEST_CORE_MACHINE_FIXTURE_H
#define APP_NES_TEST_CORE_MACHINE_FIXTURE_H

#include "core/machine_interface.h"

void app_nes_test_core_bus_write(app_nes_core_machine *machine, lib_u16 address, lib_u8 value);
lib_u8 app_nes_test_core_bus_read(app_nes_core_machine *machine, lib_u16 address);
lib_u8 app_nes_test_core_live_buttons(const app_nes_core_machine *machine);
lib_u8 app_nes_test_core_latch_buttons(app_nes_core_machine *machine);
lib_u8 app_nes_test_core_read_button(app_nes_core_machine *machine);
app_nes_core_machine *app_nes_test_core_create_video_source(void);
/* Fill the returned frame before the next synchronous copy. */
lib_u16 *app_nes_test_core_begin_frame(app_nes_core_machine *machine);


typedef struct app_nes_test_core_counters {
    lib_u32 frames;
    lib_u32 samples;
    lib_u64 dropped;
    lib_u8 captured;
    lib_bool strobe;
} app_nes_test_core_counters;

app_nes_test_core_counters app_nes_test_core_read_counters(const app_nes_core_machine *machine);
lib_u32 app_nes_test_core_mapper(const app_nes_core_machine *machine);
void app_nes_test_core_check_mmc1(const app_nes_core_machine *machine);
void app_nes_test_core_check_visual_rom(const app_nes_core_machine *machine);

app_nes_core_observation app_nes_test_core_state(const app_nes_core_machine *machine);

#endif
