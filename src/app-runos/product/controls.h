#ifndef APP_RUNOS_PRODUCT_CONTROLS_H
#define APP_RUNOS_PRODUCT_CONTROLS_H

#include "emulator/product/composition_interface.h"
#include "ibmpc-product/hotkey_policy_interface.h"

typedef struct app_runos_product_controls {
    emulator_product_monitor_provider monitor;
    ibmpc_product_hotkey_context keys;
    char window_help[EMULATOR_SESSION_TEXT_CAPACITY];
    char running_title[32];
    char paused_title[32];
    lib_bool initial_full_screen, console_control;
    kvm_types_session_selection display;
} app_runos_product_controls;

lib_status app_runos_product_configure(void *context, emulator_machine *machine,
    emulator_session_options *out);

#endif
