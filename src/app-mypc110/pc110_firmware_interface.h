#ifndef APP_MYPC110_FIRMWARE_INTERFACE_H
#define APP_MYPC110_FIRMWARE_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "nxvm-hardware/chips/vl82c420/vl82c420_interface.h"
#include "x86-core-base/machine/firmware_interface.h"
#include "nxvm-hardware/board-base/board_profile_interface.h"

#define APP_MYPC110_FIRMWARE_BYTES (256u * 1024u)
#define APP_MYPC110_FIRMWARE_BANK_BYTES (64u * 1024u)
#define APP_MYPC110_VIDEO_PHYSICAL_START 0x000c0000u
#define APP_MYPC110_RESET_ROMSET 0x29u
#define APP_MYPC110_SMRAM_PHYSICAL_START 0x00030000u
#define APP_MYPC110_SMRAM_BYTES (64u * 1024u)

typedef struct app_mypc110_inking app_mypc110_inking;

/* One App-owned PC110 firmware map and its SL-compatible decode controls.
 * CPU configuration lock/mode is distinct from the chip's Block 2 unlock.
 * Flash is immutable. One cold-zero shadow holds C--F; chipset access fields
 * select reads/writes independently. Guest firmware performs all shadow copies. */
typedef struct app_mypc110_firmware {
    lib_u8 *bios;
    void *bios_allocation;
    lib_u8 *shadow;
    void *shadow_allocation;
    nxvm_hardware_chips_vl82c420_device *configuration_chip;
    app_mypc110_inking *inking;
    x86_core_base_machine_context *machine;
    lib_u8 cpu_unlock_step;
    lib_u8 planar_control;
    lib_u16 cpu_power_mode;
    lib_u16 memory_control;
    lib_bool smram_active;
} app_mypc110_firmware;

lib_status app_mypc110_firmware_create(const lib_u8 *bios, lib_size bytes,
    app_mypc110_firmware *out_firmware);
void app_mypc110_firmware_destroy(app_mypc110_firmware *firmware);
const x86_core_base_machine_firmware_provider *app_mypc110_firmware_provider(void);
lib_status app_mypc110_firmware_install_routes(x86_core_base_machine_context *machine,
    app_mypc110_firmware *firmware);
void app_mypc110_firmware_system_management_active(void *context, lib_bool active);
/* Physical button input, not monitor resume. Call only on the owning executor
 * while the binding is live; a qualified edge requests retained CPU RESET. */
lib_status app_mypc110_firmware_set_resume_button(app_mypc110_firmware *firmware,
    lib_bool asserted);
lib_status app_mypc110_firmware_profile_create(const nxvm_hardware_board_base_profile_services *services,
    void *context, nxvm_hardware_board_base_profile_binding *out_binding);

#endif
