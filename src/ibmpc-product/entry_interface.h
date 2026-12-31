#ifndef IBMPC_PRODUCT_ENTRY_INTERFACE_H
#define IBMPC_PRODUCT_ENTRY_INTERFACE_H

#include "ibmpc-product/command_interface.h"
#include "ibmpc-product/extensions_interface.h"
#include "emulator/session/session_interface.h"

/* Stable caller storage. Monitor is first because the Session callbacks
 * share its address and Entry also dispatches the sibling Hotkey policy. */
typedef struct ibmpc_product_context {
    emulator_product_monitor_provider monitor;
    ibmpc_product_command_context command;
    ibmpc_product_hotkey_context hotkey;
} ibmpc_product_context;

lib_status ibmpc_product_initialize(ibmpc_product_context *product,
    emulator_machine *machine, const ibmpc_product_extensions *extensions,
    emulator_session_command_provider *out_provider);
void ibmpc_product_dispose(ibmpc_product_context *product);

#endif
