#ifndef DLL_RUNOS_PRODUCT_CONTROLS_H
#define DLL_RUNOS_PRODUCT_CONTROLS_H

#include "nxvm_backend_interface.h"
#include "emulator/product/composition_interface.h"
#include "ibmpc-product/hotkey_policy_interface.h"

typedef struct dll_runos_product_controls {
    emulator_product_monitor_provider monitor;
    const nxvm_backend_product *product;
    ibmpc_product_hotkey_context keys;
    char window_help[EMULATOR_SESSION_TEXT_CAPACITY];
    char running_title[128];
    char paused_title[128];
    lib_bool initial_full_screen, console_control;
    kvm_types_session_selection display;
} dll_runos_product_controls;

lib_status dll_runos_product_configure(void *context, emulator_machine *machine,
    emulator_session_options *out);

#endif
