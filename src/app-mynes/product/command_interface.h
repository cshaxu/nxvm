#ifndef APP_MYNES_PRODUCT_COMMAND_H
#define APP_MYNES_PRODUCT_COMMAND_H

#include "emulator/product/monitor_interface.h"
#include "emulator/session/session_interface.h"

#define APP_MYNES_PRODUCT_COMMAND_TEXT_CAPACITY EMULATOR_SESSION_TEXT_CAPACITY

typedef enum app_mynes_product_command_snapshot_result {
    APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_NONE,
    APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_SAVED,
    APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_LOADED,
    APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_SAVE_FAILED
} app_mynes_product_command_snapshot_result;

typedef struct app_mynes_product_command_context {
    /* This is MyNES's one Session-provider adapter. It delegates the primary
     * monitor grammar to Emulator Product and owns only NES extensions/debug. */
    emulator_machine *machine;
    emulator_product_monitor_provider monitor;
    lib_bool debug_active;
    lib_bool cartridge_present;
    app_mynes_product_command_snapshot_result pending_snapshot;
    void *speed_context;
    lib_bool (*get_turbo)(const void *context);
    void (*set_turbo)(void *context, lib_bool enabled);
    void *media_context;
    lib_bool (*set_media)(void *context, const char *path);
} app_mynes_product_command_context;

void app_mynes_product_command_initialize(app_mynes_product_command_context *context, emulator_machine *machine,
    lib_bool cartridge_present);
emulator_product_help_map app_mynes_product_command_hotkey_help(void);
void app_mynes_product_command_open(void *context, emulator_session_command_result *out_result);
void app_mynes_product_command_reject_line(void *context, emulator_session_command_result *out_result);
void app_mynes_product_command_submit_line(void *context, emulator_session_machine_state state,
    const char *line, emulator_session_command_result *out_result);
emulator_session_request app_mynes_product_command_handle_window_close(void *context);
lib_bool app_mynes_product_command_handle_hotkey(void *context, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out_result);
void app_mynes_product_command_note_runtime(void *context, emulator_session_machine_state prior,
    emulator_session_machine_state completed, emulator_session_command_result *out_result);

#endif
