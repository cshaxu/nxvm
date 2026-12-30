#ifndef DLL_NES_PRODUCT_COMMAND_H
#define DLL_NES_PRODUCT_COMMAND_H

#include "emulator/product/monitor_interface.h"
#include "emulator/session/session_interface.h"

#define DLL_NES_PRODUCT_COMMAND_TEXT_CAPACITY EMULATOR_SESSION_TEXT_CAPACITY

typedef enum dll_nes_product_command_snapshot_result {
    DLL_NES_PRODUCT_COMMAND_SNAPSHOT_NONE,
    DLL_NES_PRODUCT_COMMAND_SNAPSHOT_SAVED,
    DLL_NES_PRODUCT_COMMAND_SNAPSHOT_LOADED,
    DLL_NES_PRODUCT_COMMAND_SNAPSHOT_SAVE_FAILED
} dll_nes_product_command_snapshot_result;

typedef struct dll_nes_product_command_context {
    /* Keep first. Session uses the same pointer for Monitor and NES callbacks. */
    emulator_product_monitor_provider monitor;
    emulator_machine *machine;
    lib_bool debug_active;
    lib_bool cartridge_present;
    dll_nes_product_command_snapshot_result pending_snapshot;
    void *speed_context;
    lib_bool (*get_turbo)(const void *context);
    void (*set_turbo)(void *context, lib_bool enabled);
    void *media_context;
    lib_bool (*set_media)(void *context, const char *path);
} dll_nes_product_command_context;

void dll_nes_product_command_initialize(dll_nes_product_command_context *context, emulator_machine *machine,
    lib_bool cartridge_present);
void dll_nes_product_command_submit_line(void *context, emulator_session_machine_state state,
    const char *line, emulator_session_command_result *out_result);
emulator_session_request dll_nes_product_command_handle_window_close(void *context);
lib_bool dll_nes_product_command_handle_hotkey(void *context, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out_result);
void dll_nes_product_command_note_runtime(void *context, emulator_session_machine_state prior,
    emulator_session_machine_state completed, emulator_session_command_result *out_result);

#endif
