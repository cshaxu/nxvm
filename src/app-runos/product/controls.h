#ifndef APP_RUNOS_PRODUCT_CONTROLS_H
#define APP_RUNOS_PRODUCT_CONTROLS_H

#include "emulator/product/composition_interface.h"
#include "ibmpc-product/hotkey_policy_interface.h"

typedef struct app_runos_product_controls {
    emulator_product_monitor_provider monitor;
    ibmpc_product_hotkey_context keys;
    char window_help[EMULATOR_SESSION_TEXT_CAPACITY];
    const char *hotkey_help;
    lib_bool initial_full_screen;
} app_runos_product_controls;

extern const struct app_runos_product_identity {
    const char *banner;
    const char *build_timestamp;
} app_runos_product_info;

lib_status app_runos_product_configure(void *context, emulator_machine *machine,
    emulator_session_options *out);

#endif
