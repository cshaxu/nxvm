#ifndef APP_RUNOS_PRODUCT_CONTROLS_H
#define APP_RUNOS_PRODUCT_CONTROLS_H

#include "exe-nxvm/nxvm_backend_interface.h"
#include "emulator/product/composition_interface.h"
#include "ibmpc-product/hotkey_policy_interface.h"

typedef struct app_runos_product_controls {
    emulator_product_monitor_provider monitor;
    const nxvm_backend_product *product;
    ibmpc_product_hotkey_context keys;
} app_runos_product_controls;

lib_status app_runos_product_configure(void *context, emulator_machine *machine,
    emulator_session_command_provider *command, kvm_base_hotkey_registry *hotkeys);

#endif
