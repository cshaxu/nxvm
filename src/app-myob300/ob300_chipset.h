#ifndef APP_MYOB300_CHIPSET_H
#define APP_MYOB300_CHIPSET_H

#include "app-myob300/ob300_card.h"
#include "nxvm-hardware/board-base/board_profile_interface.h"

#define APP_MYOB300_CHIPSET_REGISTER_SPAN 0x49u
#define APP_MYOB300_KEYBOARD_ROWS 8u
#define APP_MYOB300_KEYBOARD_COLUMNS 16u
#define APP_MYOB300_CHIPSET_AB_SHADOW_BYTES 0x20000u
#define APP_MYOB300_CHIPSET_SMM_ENABLED 0x80u
#define APP_MYOB300_CHIPSET_SMM_TRANSLATED 0x20u

typedef struct app_myob300_chipset {
    lib_u8 ab_shadow[APP_MYOB300_CHIPSET_AB_SHADOW_BYTES];
    x86_core_base_machine_context *core;
    nxvm_hardware_board_base_pic_bus *pic_master;
    nxvm_hardware_board_base_pic_bus *pic_slave;
    lib_status (*set_fast_a20)(void *context, lib_bool enabled);
    void *fast_a20_context;
    app_myob300_card card;
    lib_bool fixed_disk_card_installed;
    lib_u8 configuration_index;
    lib_u8 miscellaneous;
    lib_u8 sleep_control;
    lib_u8 management_control;
    lib_u8 startup_registers[APP_MYOB300_CHIPSET_REGISTER_SPAN];
    lib_u8 keyboard_row_select;
    lib_u16 keyboard_columns[APP_MYOB300_KEYBOARD_ROWS];
    lib_u8 ab_access;
    lib_bool configuration_enabled;
    lib_bool management_active;
    lib_bool power_key_pressed;
} app_myob300_chipset;

/* The board retains chip storage until Core releases its routes. */
lib_status app_myob300_chipset_install(app_myob300_chipset *chipset,
    const nxvm_hardware_board_base_profile_services *services);
void app_myob300_chipset_reset(app_myob300_chipset *chipset);

#endif
