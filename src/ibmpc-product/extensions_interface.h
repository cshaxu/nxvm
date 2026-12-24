#ifndef IBMPC_PRODUCT_EXTENSIONS_H
#define IBMPC_PRODUCT_EXTENSIONS_H

#include "emulator/machine/machine_interface.h"
#include "emulator/session/result_interface.h"
#include "emulator/product/monitor_interface.h"
#include "kvm/base/hotkey_interface.h"

/* Emulator lexes Monitor commands once; Apps own their parameter meanings.
 * Session owns monitor admission, prompt timing and lifecycle dispatch; an
 * App extension can only recognize and complete its own command through the
 * copied Emulator result. */
typedef lib_bool (*ibmpc_product_command_extension_submit)(void *context,
    emulator_machine *machine, emulator_session_machine_state state,
    const char *name, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out);

/* Emulator Product recognizes the shared snapshot grammar. The selected App
 * owns the machine image and supplies its already-parsed SAVE/LOAD operation. */
typedef lib_bool (*ibmpc_product_command_snapshot_submit)(void *context,
    emulator_machine *machine, emulator_product_monitor_command command,
    emulator_session_machine_state state, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out);

typedef struct ibmpc_product_command_extensions {
    ibmpc_product_command_extension_submit submit;
    ibmpc_product_command_snapshot_submit submit_snapshot;
    /* Command rows only. The monitor supplies the surrounding help sections. */
    emulator_product_help_map help;
    void *context;
} ibmpc_product_command_extensions;

typedef struct ibmpc_product_hotkey {
    emulator_product_help_row help;
    /* A zero key describes an existing App-owned input path. */
    kvm_base_hotkey_registration registration;
} ibmpc_product_hotkey;

typedef lib_bool (*ibmpc_product_hotkey_submit)(void *context,
    emulator_machine *machine, emulator_session_machine_state state,
    const char *identifier, emulator_session_command_result *out);

typedef struct ibmpc_product_hotkey_extensions {
    /* Borrowed until the Product run finishes. */
    const ibmpc_product_hotkey *hotkeys;
    lib_size hotkey_count;
    ibmpc_product_hotkey_submit submit_hotkey;
    void *context;
} ibmpc_product_hotkey_extensions;

typedef struct ibmpc_product_extensions {
    ibmpc_product_command_extensions command;
    ibmpc_product_hotkey_extensions hotkey;
} ibmpc_product_extensions;

#endif
