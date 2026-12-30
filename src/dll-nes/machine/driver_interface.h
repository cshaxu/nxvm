#ifndef DLL_NES_MACHINE_DRIVER_INTERFACE_H
#define DLL_NES_MACHINE_DRIVER_INTERFACE_H

#include "emulator/machine/machine_interface.h"

typedef struct dll_nes_machine_driver dll_nes_machine_driver;

typedef struct dll_nes_machine_driver_options {
    lib_u8 initial_ram_byte;
    lib_bool text_output;
    lib_bool audio_enabled;
} dll_nes_machine_driver_options;

lib_status dll_nes_machine_driver_create(dll_nes_machine_driver **out_driver,
    const dll_nes_machine_driver_options *options);
lib_status dll_nes_machine_driver_make_driver(dll_nes_machine_driver *driver,
    emulator_machine_driver *out_emulator_driver);
lib_status dll_nes_machine_driver_destroy(dll_nes_machine_driver *driver);
/* Host policy only. Change while stopped or paused, before the next heartbeat. */
lib_bool dll_nes_machine_driver_get_turbo(const void *context);
void dll_nes_machine_driver_set_turbo(void *context, lib_bool enabled);
void dll_nes_machine_driver_request_input_reset(dll_nes_machine_driver *driver);
lib_bool dll_nes_machine_driver_has_cartridge(const dll_nes_machine_driver *driver);
lib_status dll_nes_machine_driver_load_battery_ram(dll_nes_machine_driver *driver, const char *path);
/* Call only at a quiescent boundary or after executor shutdown. No cartridge,
 * no battery or clean RAM is successful no-work. Failure retains dirty RAM. */
lib_status dll_nes_machine_driver_save_battery_ram(dll_nes_machine_driver *driver, const char *path);

#endif
