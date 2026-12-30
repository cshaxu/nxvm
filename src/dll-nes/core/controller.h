#ifndef DLL_NES_CORE_CONTROLLER_H
#define DLL_NES_CORE_CONTROLLER_H

#include "lib/types/scalar_interface.h"

typedef struct dll_nes_core_controller {
    lib_u8 live;
    lib_u8 held;
    lib_u8 transient;
    lib_u8 captured;
    lib_u8 index;
    lib_bool strobe;
} dll_nes_core_controller;

void dll_nes_core_controller_reset(dll_nes_core_controller *controller);
void dll_nes_core_controller_set_buttons(dll_nes_core_controller *controller, lib_u8 buttons);
/* Text-only host input has no release transition. It is sampled exactly once
 * by the next falling controller strobe, then removed from live input. */
void dll_nes_core_controller_tap_buttons(dll_nes_core_controller *controller, lib_u8 buttons);
void dll_nes_core_controller_clear_transient_buttons(dll_nes_core_controller *controller);
void dll_nes_core_controller_write_strobe(dll_nes_core_controller *controller, lib_u8 value);
lib_u8 dll_nes_core_controller_read(dll_nes_core_controller *controller);

#endif
