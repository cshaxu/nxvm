#ifndef DLL_OB300_CARD_H
#define DLL_OB300_CARD_H

#include "dll-ob300/ob300_card_image.h"
#include "x86-core-base/machine/firmware_interface.h"

#define DLL_OB300_CARD_BOOT_OFFSET 0x7f0000u
#define DLL_OB300_CARD_RESET_OFFSET 0x7f8000u
#define DLL_OB300_CARD_RESET_BYTES 0x8000u
#define DLL_OB300_CARD_WINDOW_COUNT 4u
#define DLL_OB300_CARD_LEGACY_ROUTE_COUNT (DLL_OB300_CARD_WINDOW_COUNT + 1u)

#define DLL_OB300_CARD_WINDOW_REGISTER_COUNT 3u

typedef struct dll_ob300_card {
    dll_ob300_card_image common;
    dll_ob300_card_image attribute;
    lib_u8 windows[DLL_OB300_CARD_WINDOW_COUNT * DLL_OB300_CARD_WINDOW_REGISTER_COUNT];
    x86_core_base_machine_context *core;
    struct dll_ob300_card *high_route;
    struct dll_ob300_card *legacy_routes[DLL_OB300_CARD_LEGACY_ROUTE_COUNT];
} dll_ob300_card;

lib_status dll_ob300_card_install(dll_ob300_card *card, x86_core_base_machine_context *core);
void dll_ob300_card_uninstall(dll_ob300_card *card, x86_core_base_machine_context *core);
void dll_ob300_card_reset(dll_ob300_card *card);
lib_status dll_ob300_card_sync_ranges(dll_ob300_card *card);
lib_status dll_ob300_card_map_firmware(const dll_ob300_card_image *image,
    x86_core_base_machine_firmware_context *firmware);
lib_status dll_ob300_card_register_read(const dll_ob300_card *card, lib_u8 index,
    lib_u32 *out_value);
lib_status dll_ob300_card_register_write(dll_ob300_card *card, lib_u8 index, lib_u8 value);

#endif
