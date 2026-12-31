/* Copyright 2012-2026 Neko. */

#include "ibmpc-product/entry_interface.h"

static emulator_session_request ibmpc_product_close(void *context)
{
    (void)context;
    return EMULATOR_SESSION_REQUEST_PAUSE;
}

_Static_assert(lib_offsetof(ibmpc_product_context, monitor) == 0,
    "Entry callbacks share the Monitor address");

static lib_bool ibmpc_product_handle_hotkey(void *opaque,
    emulator_session_machine_state state, const lib_u8 *identifier,
    emulator_session_command_result *out_result)
{
    ibmpc_product_context *product = opaque;
    return ibmpc_product_hotkey_dispatch(&product->hotkey, &product->monitor, state, identifier, out_result);
}

lib_status ibmpc_product_initialize(ibmpc_product_context *product,
    emulator_machine *machine, const ibmpc_product_extensions *extensions,
    emulator_session_command_provider *out_provider)
{
    lib_status status;
    emulator_session_command_provider callbacks = {
        .handle_hotkey = ibmpc_product_handle_hotkey,
        .handle_window_close = ibmpc_product_close
    };

    if (!product || !machine || !out_provider) return LIB_STATUS_INVALID_ARGUMENT;
    *product = (ibmpc_product_context){.command.machine = machine, .hotkey.machine = machine};
    if (extensions) {
        product->command.extensions = extensions->command;
        product->hotkey.extensions = extensions->hotkey;
    }
    product->monitor.context = &product->command;
    callbacks.context = &product->monitor;
    status = ibmpc_product_hotkey_configure(&product->hotkey, &product->monitor);
    if (status == LIB_STATUS_OK)
        status = ibmpc_product_command_initialize(&product->command, &product->monitor, &callbacks);
    if (status == LIB_STATUS_OK) *out_provider = callbacks;
    return status;
}

void ibmpc_product_dispose(ibmpc_product_context *product)
{
    if (product != LIB_NULL) ibmpc_product_command_dispose(&product->command);
}
