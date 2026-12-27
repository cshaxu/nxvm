#ifndef IBMPC_PRODUCT_HOTKEY_POLICY_H
#define IBMPC_PRODUCT_HOTKEY_POLICY_H

#include "ibmpc-product/hotkey_interface.h"
#include "emulator/product/monitor_interface.h"
#include "kvm/base/hotkey_interface.h"

typedef struct ibmpc_product_hotkey {
    emulator_product_help_row help;
    /* A zero key describes an existing App-owned input path. */
    kvm_base_hotkey_registration registration;
} ibmpc_product_hotkey;

typedef lib_bool (*ibmpc_product_hotkey_submit)(void *context,
    emulator_machine *machine, emulator_session_machine_state state,
    const char *identifier, emulator_session_command_result *out_result);

typedef struct ibmpc_product_hotkey_extensions {
    /* Borrowed until the Product run finishes. */
    const ibmpc_product_hotkey *hotkeys;
    lib_size hotkey_count;
    ibmpc_product_hotkey_submit submit_hotkey;
    void *context;
} ibmpc_product_hotkey_extensions;

typedef struct ibmpc_product_hotkey_context {
    emulator_machine *machine;
    kvm_base_hotkey_registry registry;
    emulator_product_help_row help[KVM_BASE_HOTKEY_CAPACITY];
    ibmpc_product_hotkey_extensions extensions;
} ibmpc_product_hotkey_context;

/* Use the registry and Monitor help map only on success. A failure may
 * leave a prefix of registrations and help rows in the context. */
lib_status ibmpc_product_hotkey_configure(ibmpc_product_hotkey_context *hotkey,
    emulator_product_monitor_provider *monitor);
lib_bool ibmpc_product_hotkey_dispatch(ibmpc_product_hotkey_context *hotkey,
    emulator_product_monitor_provider *monitor, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out_result);

#endif
