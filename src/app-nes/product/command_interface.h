#ifndef APP_NES_PRODUCT_COMMAND_H
#define APP_NES_PRODUCT_COMMAND_H

#include "emulator/product/monitor_interface.h"
#include "emulator/session/session_interface.h"

#define APP_NES_PRODUCT_COMMAND_TEXT_CAPACITY EMULATOR_SESSION_TEXT_CAPACITY

typedef enum app_nes_product_command_snapshot_result {
    APP_NES_PRODUCT_COMMAND_SNAPSHOT_NONE,
    APP_NES_PRODUCT_COMMAND_SNAPSHOT_SAVED,
    APP_NES_PRODUCT_COMMAND_SNAPSHOT_LOADED,
    APP_NES_PRODUCT_COMMAND_SNAPSHOT_SAVE_FAILED
} app_nes_product_command_snapshot_result;

typedef struct app_nes_product_command_context {
    /* Keep first. Session uses the same pointer for Monitor and NES callbacks. */
    emulator_product_monitor_provider monitor;
    emulator_machine *machine;
    lib_bool debug_active;
    lib_bool cartridge_present;
    app_nes_product_command_snapshot_result pending_snapshot;
    void *speed_context;
    lib_bool (*get_turbo)(const void *context);
    void (*set_turbo)(void *context, lib_bool enabled);
    void *media_context;
    lib_bool (*set_media)(void *context, const char *path);
} app_nes_product_command_context;

void app_nes_product_command_initialize(app_nes_product_command_context *context, emulator_machine *machine,
    lib_bool cartridge_present);
void app_nes_product_command_submit_line(void *context, emulator_session_machine_state state,
    const char *line, emulator_session_command_result *out_result);
emulator_session_request app_nes_product_command_handle_window_close(void *context);
void app_nes_product_command_note_runtime(void *context, emulator_session_machine_state prior,
    emulator_session_machine_state completed, emulator_session_command_result *out_result);

#endif
