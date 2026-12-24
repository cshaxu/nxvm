#ifndef IBMPC_PRODUCT_HOTKEY_POLICY_H
#define IBMPC_PRODUCT_HOTKEY_POLICY_H

#include "ibmpc-product/extensions_interface.h"

typedef struct ibmpc_product_hotkey_context {
    emulator_machine *machine;
    kvm_base_hotkey_registry registry;
    emulator_product_help_row help[KVM_BASE_HOTKEY_CAPACITY];
    ibmpc_product_hotkey_extensions extensions;
} ibmpc_product_hotkey_context;

lib_status ibmpc_product_hotkey_configure(ibmpc_product_hotkey_context *hotkey,
    emulator_product_monitor_provider *monitor);
lib_bool ibmpc_product_hotkey_dispatch(ibmpc_product_hotkey_context *hotkey,
    emulator_product_monitor_provider *monitor, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out);

#endif
