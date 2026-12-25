#ifndef APP_MYNES_CORE_CONTROLLER_H
#define APP_MYNES_CORE_CONTROLLER_H

#include "lib/types/scalar_interface.h"

typedef struct app_mynes_core_controller {
    lib_u8 live;
    lib_u8 held;
    lib_u8 transient;
    lib_u8 captured;
    lib_u8 index;
    lib_bool strobe;
} app_mynes_core_controller;

void app_mynes_core_controller_reset(app_mynes_core_controller *controller);
void app_mynes_core_controller_set_buttons(app_mynes_core_controller *controller, lib_u8 buttons);
/* Text-only host input has no release transition. It is sampled exactly once
 * by the next falling controller strobe, then removed from live input. */
void app_mynes_core_controller_tap_buttons(app_mynes_core_controller *controller, lib_u8 buttons);
void app_mynes_core_controller_clear_transient_buttons(app_mynes_core_controller *controller);
void app_mynes_core_controller_write_strobe(app_mynes_core_controller *controller, lib_u8 value);
lib_u8 app_mynes_core_controller_read(app_mynes_core_controller *controller);

#endif
