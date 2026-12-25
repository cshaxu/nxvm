#ifndef APP_MYNES_TEST_CORE_MACHINE_FIXTURE_H
#define APP_MYNES_TEST_CORE_MACHINE_FIXTURE_H

#include "core/machine_interface.h"

void app_mynes_test_core_bus_write(app_mynes_core_machine *machine, lib_u16 address, lib_u8 value);
lib_u8 app_mynes_test_core_bus_read(app_mynes_core_machine *machine, lib_u16 address);
lib_u8 app_mynes_test_core_live_buttons(const app_mynes_core_machine *machine);
lib_u8 app_mynes_test_core_latch_buttons(app_mynes_core_machine *machine);
lib_u8 app_mynes_test_core_read_button(app_mynes_core_machine *machine);
app_mynes_core_machine *app_mynes_test_core_create_video_source(void);
/* Fill the returned frame before the next synchronous copy. */
lib_u16 *app_mynes_test_core_begin_frame(app_mynes_core_machine *machine);


typedef struct app_mynes_test_core_counters {
    lib_u32 frames;
    lib_u32 samples;
    lib_u64 dropped;
    lib_u8 captured;
    lib_bool strobe;
} app_mynes_test_core_counters;

app_mynes_test_core_counters app_mynes_test_core_read_counters(const app_mynes_core_machine *machine);
lib_u32 app_mynes_test_core_mapper(const app_mynes_core_machine *machine);
void app_mynes_test_core_check_mmc1(const app_mynes_core_machine *machine);
void app_mynes_test_core_check_visual_rom(const app_mynes_core_machine *machine);

app_mynes_core_observation app_mynes_test_core_state(const app_mynes_core_machine *machine);

#endif
