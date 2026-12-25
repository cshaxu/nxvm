#ifndef APP_MYNES_MACHINE_DRIVER_INTERFACE_H
#define APP_MYNES_MACHINE_DRIVER_INTERFACE_H

#include "emulator/machine/machine_interface.h"

typedef struct app_mynes_machine_driver app_mynes_machine_driver;

typedef struct app_mynes_machine_driver_options {
    lib_u8 initial_ram_byte;
    lib_bool text_output;
    lib_bool audio_enabled;
} app_mynes_machine_driver_options;

lib_status app_mynes_machine_driver_create(app_mynes_machine_driver **out_driver,
    const app_mynes_machine_driver_options *options);
lib_status app_mynes_machine_driver_make_driver(app_mynes_machine_driver *driver,
    emulator_machine_driver *out_emulator_driver);
lib_status app_mynes_machine_driver_destroy(app_mynes_machine_driver *driver);
/* Host policy only. Change while stopped or paused, before the next heartbeat. */
lib_bool app_mynes_machine_driver_get_turbo(const void *context);
void app_mynes_machine_driver_set_turbo(void *context, lib_bool enabled);
void app_mynes_machine_driver_request_input_reset(app_mynes_machine_driver *driver);
lib_bool app_mynes_machine_driver_has_cartridge(const app_mynes_machine_driver *driver);
lib_status app_mynes_machine_driver_load_battery_ram(app_mynes_machine_driver *driver, const char *path);
/* Call only at a quiescent boundary or after executor shutdown. No cartridge,
 * no battery or clean RAM is successful no-work. Failure retains dirty RAM. */
lib_status app_mynes_machine_driver_save_battery_ram(app_mynes_machine_driver *driver, const char *path);

#endif
