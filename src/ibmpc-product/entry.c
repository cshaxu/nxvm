/* Copyright 2012-2026 Neko. */

#include "ibmpc-product/entry_interface.h"
#include "emulator/product/composition_interface.h"
#include "emulator/product/monitor_interface.h"

#define IBMPC_PRODUCT_WINDOW_TEXT_CAPACITY 256u

typedef struct ibmpc_product_run_context {
    const ibmpc_product_definition *definition;
    emulator_product_machine machine;
    ibmpc_product_context product;
    char running_title[IBMPC_PRODUCT_WINDOW_TEXT_CAPACITY];
    char paused_title[IBMPC_PRODUCT_WINDOW_TEXT_CAPACITY];
    char graphics_status[EMULATOR_SESSION_TEXT_CAPACITY];
} ibmpc_product_run_context;

static emulator_session_machine_state ibmpc_product_map_state(void *context,
    emulator_machine_state state)
{
    static const emulator_session_machine_state states[] = {
        [EMULATOR_MACHINE_STOPPED] = EMULATOR_SESSION_MACHINE_STOPPED,
        [EMULATOR_MACHINE_STARTING] = EMULATOR_SESSION_MACHINE_INIT,
        [EMULATOR_MACHINE_RUNNING] = EMULATOR_SESSION_MACHINE_RUNNING,
        [EMULATOR_MACHINE_PAUSED] = EMULATOR_SESSION_MACHINE_PAUSED,
        [EMULATOR_MACHINE_ERROR] = EMULATOR_SESSION_MACHINE_ERROR,
        [EMULATOR_MACHINE_RESET_COMPLETED] = EMULATOR_SESSION_MACHINE_RESET_COMPLETED
    };
    (void)context;
    return states[state];
}

static emulator_session_request ibmpc_product_close(void *context)
{
    (void)context;
    return EMULATOR_SESSION_REQUEST_PAUSE;
}

_Static_assert(lib_offsetof(ibmpc_product_context, monitor) == 0,
    "Entry callbacks share the Monitor address");

static lib_bool ibmpc_product_handle_hotkey(void *opaque,
    emulator_session_machine_state state, const lib_u8 *identifier,
    emulator_session_command_result *out)
{
    ibmpc_product_context *product = opaque;
    return ibmpc_product_hotkey_dispatch(&product->hotkey, &product->monitor, state, identifier, out);
}

lib_status ibmpc_product_initialize(ibmpc_product_context *product,
    emulator_machine *machine, const ibmpc_product_extensions *extensions,
    emulator_session_command_provider *provider)
{
    lib_status status;
    emulator_session_command_provider callbacks = {
        .handle_hotkey = ibmpc_product_handle_hotkey,
        .handle_window_close = ibmpc_product_close
    };

    if (!product || !machine || !provider) return LIB_STATUS_INVALID_ARGUMENT;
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
    if (status == LIB_STATUS_OK) *provider = callbacks;
    return status;
}

void ibmpc_product_dispose(ibmpc_product_context *product)
{
    if (product != LIB_NULL) ibmpc_product_command_dispose(&product->command);
}

static lib_status ibmpc_product_configure(void *opaque,
    emulator_machine *machine, emulator_session_options *out_options)
{
    ibmpc_product_run_context *context = opaque;
    ibmpc_product_extensions extensions = {0};
    lib_status status;

    if (context->definition->configure_extensions != LIB_NULL) {
        status = context->definition->configure_extensions(&context->machine,
            &extensions);
        if (status != LIB_STATUS_OK) return status;
    }
    status = ibmpc_product_initialize(&context->product,
        machine, &extensions, &out_options->command);
    if (status != LIB_STATUS_OK) return status;
    if (emulator_product_monitor_format_window_titles(context->definition->name,
            context->running_title, sizeof(context->running_title),
            context->paused_title, sizeof(context->paused_title)) != LIB_STATUS_OK ||
        emulator_product_monitor_format_window_status(context->definition->name,
            context->product.monitor.hotkeys, context->graphics_status,
            sizeof(context->graphics_status)) != LIB_STATUS_OK) {
        return LIB_STATUS_LIMIT_EXCEEDED;
    }
    out_options->console_control = context->definition->ui.console_control;
    out_options->presentation.kvm = context->definition->ui.kvm;
    out_options->presentation.kvm.window.component.hotkeys = context->product.hotkey.registry;
    out_options->presentation.kvm.console.hotkeys = context->product.hotkey.registry;
    out_options->presentation.running_window_title = context->running_title;
    out_options->presentation.paused_window_title = context->paused_title;
    out_options->presentation.graphics_console_status_text = context->graphics_status;
    return LIB_STATUS_OK;
}

static void ibmpc_product_unconfigure(void *opaque)
{
    ibmpc_product_run_context *context = opaque;
    ibmpc_product_dispose(&context->product);
}

lib_i32 ibmpc_product_run(const ibmpc_product_definition *definition)
{
    ibmpc_product_run_context context = {0};

    if (definition == LIB_NULL || definition->name == LIB_NULL ||
        definition->banner == LIB_NULL) return 1;
    context.definition = definition;
    context.machine = definition->machine;
    context.machine.map_state = ibmpc_product_map_state;
    context.machine.state_context = LIB_NULL;
    return emulator_product_run(&(emulator_product_definition){
        .banner = definition->banner,
        .build_timestamp = definition->build_timestamp,
        .machine = context.machine,
        .configure = ibmpc_product_configure,
        .unconfigure = ibmpc_product_unconfigure,
        .context = &context});
}
