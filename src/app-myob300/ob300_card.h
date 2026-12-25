#ifndef APP_MYOB300_CARD_H
#define APP_MYOB300_CARD_H

#include "app-myob300/ob300_card_image.h"
#include "x86-core-base/machine/firmware_interface.h"

#define APP_MYOB300_CARD_BOOT_OFFSET 0x7f0000u
#define APP_MYOB300_CARD_RESET_OFFSET 0x7f8000u
#define APP_MYOB300_CARD_RESET_BYTES 0x8000u
#define APP_MYOB300_CARD_WINDOW_COUNT 4u
#define APP_MYOB300_CARD_LEGACY_ROUTE_COUNT (APP_MYOB300_CARD_WINDOW_COUNT + 1u)

#define APP_MYOB300_CARD_WINDOW_REGISTER_COUNT 3u

typedef struct app_myob300_card {
    app_myob300_card_image common;
    app_myob300_card_image attribute;
    lib_u8 windows[APP_MYOB300_CARD_WINDOW_COUNT * APP_MYOB300_CARD_WINDOW_REGISTER_COUNT];
    x86_core_base_machine_context *core;
    struct app_myob300_card *high_route;
    struct app_myob300_card *legacy_routes[APP_MYOB300_CARD_LEGACY_ROUTE_COUNT];
} app_myob300_card;

lib_status app_myob300_card_install(app_myob300_card *card, x86_core_base_machine_context *core);
void app_myob300_card_uninstall(app_myob300_card *card, x86_core_base_machine_context *core);
void app_myob300_card_reset(app_myob300_card *card);
lib_status app_myob300_card_sync_ranges(app_myob300_card *card);
lib_status app_myob300_card_map_firmware(const app_myob300_card_image *image,
    x86_core_base_machine_firmware_context *firmware);
lib_status app_myob300_card_register_read(const app_myob300_card *card, lib_u8 index,
    lib_u32 *out_value);
lib_status app_myob300_card_register_write(app_myob300_card *card, lib_u8 index, lib_u8 value);

#endif
