#ifndef MYOB300_CARD_H
#define MYOB300_CARD_H

#include "app-myob300/ob300_card_image.h"
#include "x86-core-base/machine/firmware_interface.h"

#define MYOB300_CARD_BOOT_OFFSET 0x7f0000u
#define MYOB300_CARD_RESET_OFFSET 0x7f8000u
#define MYOB300_CARD_RESET_BYTES 0x8000u
#define MYOB300_CARD_WINDOW_COUNT 4u
#define MYOB300_CARD_LEGACY_ROUTE_COUNT (MYOB300_CARD_WINDOW_COUNT + 1u)

#define MYOB300_CARD_WINDOW_REGISTER_COUNT 3u

typedef struct myob300_card {
    myob300_card_image common;
    myob300_card_image attribute;
    lib_u8 windows[MYOB300_CARD_WINDOW_COUNT * MYOB300_CARD_WINDOW_REGISTER_COUNT];
    x86_core_base_machine_context *core;
    struct myob300_card *high_route;
    struct myob300_card *legacy_routes[MYOB300_CARD_LEGACY_ROUTE_COUNT];
} myob300_card;

lib_status myob300_card_install(myob300_card *card, x86_core_base_machine_context *core);
void myob300_card_uninstall(myob300_card *card, x86_core_base_machine_context *core);
void myob300_card_reset(myob300_card *card);
lib_status myob300_card_sync_ranges(myob300_card *card);
lib_status myob300_card_map_firmware(const myob300_card_image *image,
    x86_core_base_machine_firmware_context *firmware);
lib_status myob300_card_register_read(const myob300_card *card, lib_u8 index,
    lib_u32 *out_value);
lib_status myob300_card_register_write(myob300_card *card, lib_u8 index, lib_u8 value);

#endif
