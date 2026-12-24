#ifndef IBMPC_PRODUCT_ENTRY_INTERFACE_H
#define IBMPC_PRODUCT_ENTRY_INTERFACE_H

#include "ibmpc-product/command_interface.h"
#include "ibmpc-product/hotkey_policy_interface.h"
#include "ibmpc-product/ui_interface.h"
#include "emulator/product/machine_interface.h"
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
    emulator_session_command_provider *provider);
void ibmpc_product_dispose(ibmpc_product_context *product);

typedef lib_status (*ibmpc_product_extensions_configure)(
    emulator_product_machine *machine,
    ibmpc_product_extensions *out_extensions);

/* Both App-composed values are transferred to Product. It does not receive an
 * App configuration object, loader callback, or machine-construction API. */
typedef struct ibmpc_product_definition {
    const char *name;
    const char *banner;
    const char *build_timestamp;
    /* PC Product supplies map_state and state_context on its own copy. */
    emulator_product_machine machine;
    ibmpc_product_ui_options ui;
    ibmpc_product_extensions_configure configure_extensions;
} ibmpc_product_definition;

/* Sole PC process body. Returns the existing process success/failure code. */
lib_i32 ibmpc_product_run(const ibmpc_product_definition *definition);

#endif
