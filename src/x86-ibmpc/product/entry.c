/* Copyright 2012-2026 Neko. */
#include "lib/types/file_interface.h"

#include "x86-ibmpc/product/entry_interface.h"
#include "x86-ibmpc/product/command_provider_interface.h"
#include "emulator/product/composition_interface.h"
#include "emulator/product/monitor_interface.h"

#define X86_IBMPC_PRODUCT_WINDOW_TEXT_CAPACITY 256u

typedef struct x86_ibmpc_product_run_context {
    const x86_ibmpc_product_definition *definition;
    emulator_product_machine machine;
    x86_ibmpc_product_command_context command;
    x86_ibmpc_product_command_extensions extensions;
    char running_title[X86_IBMPC_PRODUCT_WINDOW_TEXT_CAPACITY];
    char paused_title[X86_IBMPC_PRODUCT_WINDOW_TEXT_CAPACITY];
    char graphics_status[EMULATOR_SESSION_TEXT_CAPACITY];
} x86_ibmpc_product_run_context;

static emulator_session_machine_state x86_ibmpc_product_map_state(void *context,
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

static lib_status x86_ibmpc_product_configure(void *opaque,
    emulator_machine *machine, emulator_session_options *out_options)
{
    x86_ibmpc_product_run_context *context = opaque;
    lib_status status;

    if (context->definition->configure_extensions != LIB_NULL) {
        status = context->definition->configure_extensions(&context->machine,
            &context->extensions);
        if (status != LIB_STATUS_OK) return status;
    }
    status = x86_ibmpc_product_command_provider_initialize(&context->command,
        machine,
        &context->extensions, &out_options->command);
    if (status != LIB_STATUS_OK) return status;
    if (emulator_product_monitor_format_window_titles(context->definition->name,
            context->running_title, sizeof(context->running_title),
            context->paused_title, sizeof(context->paused_title)) != LIB_STATUS_OK ||
        emulator_product_monitor_format_window_status(context->definition->name,
            context->command.monitor.hotkeys, context->graphics_status,
            sizeof(context->graphics_status)) != LIB_STATUS_OK) {
        return LIB_STATUS_LIMIT_EXCEEDED;
    }
    out_options->console_control = context->definition->ui.console_control;
    out_options->presentation.kvm = context->definition->ui.kvm;
    out_options->presentation.kvm.window.component.hotkeys = context->command.hotkey_registry;
    out_options->presentation.kvm.console.hotkeys = context->command.hotkey_registry;
    out_options->presentation.running_window_title = context->running_title;
    out_options->presentation.paused_window_title = context->paused_title;
    out_options->presentation.graphics_console_status_text = context->graphics_status;
    return LIB_STATUS_OK;
}

lib_i32 x86_ibmpc_product_run(const x86_ibmpc_product_definition *definition)
{
    x86_ibmpc_product_run_context context = {0};
    lib_i32 result;

    if (definition == LIB_NULL || definition->name == LIB_NULL ||
        definition->banner == LIB_NULL) return 1;
    context.definition = definition;
    context.machine = definition->machine;
    context.machine.map_state = x86_ibmpc_product_map_state;
    context.machine.state_context = LIB_NULL;
    result = emulator_product_run(&(emulator_product_definition){
        .banner = definition->banner,
        .build_timestamp = definition->build_timestamp,
        .machine = context.machine,
        .context = &context,
        .configure = x86_ibmpc_product_configure});
    x86_ibmpc_product_command_dispose(&context.command);
    return result;
}
