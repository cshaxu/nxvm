#ifndef IBMPC_PRODUCT_COMMAND_EXTENSIONS_H
#define IBMPC_PRODUCT_COMMAND_EXTENSIONS_H

#include "emulator/machine/machine_interface.h"
#include "emulator/session/result_interface.h"
#include "emulator/product/monitor_interface.h"

/* Emulator lexes Monitor commands once; Apps own their parameter meanings.
 * Session owns monitor admission, prompt timing and lifecycle dispatch; an
 * App extension can only recognize and complete its own command through the
 * copied Emulator result. */
typedef lib_bool (*ibmpc_product_command_extension_submit)(void *context,
    emulator_machine *machine, emulator_session_machine_state state,
    const char *name, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result);

/* Emulator Product recognizes the shared snapshot grammar. The selected App
 * owns the machine image and supplies its already-parsed SAVE/LOAD operation. */
typedef lib_bool (*ibmpc_product_command_snapshot_submit)(void *context,
    emulator_machine *machine, emulator_product_monitor_command command,
    emulator_session_machine_state state, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result);

typedef struct ibmpc_product_command_extensions {
    ibmpc_product_command_extension_submit submit;
    ibmpc_product_command_snapshot_submit submit_snapshot;
    /* Command rows only. The monitor supplies the surrounding help sections. */
    emulator_product_help_map help;
    void *context;
} ibmpc_product_command_extensions;

#endif
