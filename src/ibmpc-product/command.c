#include "lib/types/file_interface.h"
#include "ibmpc-product/command_interface.h"
#include "emulator/session/session_interface.h"

_Static_assert(EMULATOR_SESSION_PROMPT_CAPACITY >= X86_DEBUG_PROMPT_CAPACITY,
               "Session prompt must hold debugger continuation prompts");

static void ibmpc_product_command_set_prompt(const ibmpc_product_command_context *command,
    emulator_session_command_result *out_result)
{
    (void)lib_c_snprintf(out_result->prompt, sizeof(out_result->prompt), "%s",
        command->debug_active ? command->debug_prompt :
            EMULATOR_SESSION_MONITOR_PROMPT);
}

static void ibmpc_product_command_message(const char *text,
    emulator_session_command_result *out_result)
{
    (void)lib_c_snprintf(out_result->text, sizeof(out_result->text), "%s\r\n", text);
    out_result->arm_prompt = LIB_TRUE;
}

static lib_bool ibmpc_product_command_submit_extension(void *opaque,
    emulator_session_machine_state state, const char *name,
    const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result)
{
    ibmpc_product_command_context *command = opaque;

    return command->extensions.submit != LIB_NULL &&
        command->extensions.submit(command->extensions.context, command->machine,
            state, name, arguments, out_result);
}

static lib_bool ibmpc_product_command_submit_fixed(void *opaque,
    emulator_product_monitor_command fixed_command,
    emulator_session_machine_state state, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result)
{
    ibmpc_product_command_context *command = opaque;

    if (fixed_command == EMULATOR_PRODUCT_MONITOR_COMMAND_SAVE ||
        fixed_command == EMULATOR_PRODUCT_MONITOR_COMMAND_LOAD)
        return command->extensions.submit_snapshot != LIB_NULL &&
            command->extensions.submit_snapshot(command->extensions.context,
                command->machine, fixed_command, state, arguments, out_result);
    if (fixed_command == EMULATOR_PRODUCT_MONITOR_COMMAND_DEBUG) {
        if (x86_debug_open(command->debug, command->machine) != LIB_STATUS_OK) {
            ibmpc_product_command_message("Cannot open debugger.", out_result);
            return LIB_TRUE;
        }
        command->debug_active = LIB_TRUE;
        (void)lib_c_snprintf(command->debug_prompt, sizeof(command->debug_prompt), "-");
        out_result->arm_prompt = LIB_TRUE;
        ibmpc_product_command_set_prompt(command, out_result);
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

static void ibmpc_product_command_copy_debug(ibmpc_product_command_context *command,
    emulator_session_machine_state state, const x86_debug_result *result,
    lib_status status, emulator_session_command_result *command_result)
{
    if (status != LIB_STATUS_OK)
        *command_result = (emulator_session_command_result){0};
    if (status == LIB_STATUS_INVALID_ARGUMENT) {
        x86_debug_close(command->debug);
        command->debug_active = LIB_FALSE;
        ibmpc_product_command_message("Invalid debug context.", command_result);
        ibmpc_product_command_set_prompt(command, command_result);
        return;
    }
    if (!result->prompt_ready) {
        if (command_result->arm_prompt) ibmpc_product_command_set_prompt(command, command_result);
        return;
    }
    command_result->detail = result->text;
    (void)lib_c_snprintf(command->debug_prompt, sizeof(command->debug_prompt), "%s", result->prompt);
    if (!result->keep_active) {
        x86_debug_close(command->debug);
        command->debug_active = LIB_FALSE;
    }
    if (result->lifecycle_request == X86_DEBUG_LIFECYCLE_RESUME &&
        state == EMULATOR_SESSION_MACHINE_PAUSED)
        command_result->request = EMULATOR_SESSION_REQUEST_RESUME;
    else if (result->lifecycle_request != X86_DEBUG_LIFECYCLE_NONE)
        (void)lib_c_snprintf(command_result->text, sizeof(command_result->text), "Debug lifecycle request is not applicable.");
    command_result->arm_prompt = command_result->request == EMULATOR_SESSION_REQUEST_NONE;
    ibmpc_product_command_set_prompt(command, command_result);
}

static void ibmpc_product_command_reject_line(void *opaque,
    emulator_session_command_result *out_result)
{
    emulator_product_monitor_provider *monitor = opaque;

    emulator_product_monitor_provider_reject_line(monitor, out_result);
    ibmpc_product_command_set_prompt(monitor->context, out_result);
}

static void ibmpc_product_command_submit_line(void *opaque,
    emulator_session_machine_state state, const char *line,
    emulator_session_command_result *out_result)
{
    emulator_product_monitor_provider *monitor = opaque;
    ibmpc_product_command_context *command = monitor->context;

    if (command->debug_active) {
        x86_debug_result result = {0};
        lib_status status = x86_debug_submit_line(command->debug, line, &result);
        *out_result = (emulator_session_command_result){0};
        ibmpc_product_command_copy_debug(command, state, &result, status, out_result);
        return;
    }
    emulator_product_monitor_provider_submit_line(opaque, state, line, out_result);
}

static void ibmpc_product_command_note_runtime(void *opaque,
    emulator_session_machine_state prior, emulator_session_machine_state completed,
    emulator_session_command_result *out_result)
{
    emulator_product_monitor_provider *monitor = opaque;
    ibmpc_product_command_context *command = monitor->context;

    emulator_product_monitor_provider_note_runtime(monitor, prior, completed, out_result);
    if (command->debug_active) {
        static const x86_debug_machine_state states[] = {
            [EMULATOR_SESSION_MACHINE_INIT] = X86_DEBUG_MACHINE_STOPPED,
            [EMULATOR_SESSION_MACHINE_STOPPED] = X86_DEBUG_MACHINE_STOPPED,
            [EMULATOR_SESSION_MACHINE_RUNNING] = X86_DEBUG_MACHINE_RUNNING,
            [EMULATOR_SESSION_MACHINE_PAUSED] = X86_DEBUG_MACHINE_PAUSED,
            [EMULATOR_SESSION_MACHINE_ERROR] = X86_DEBUG_MACHINE_FAULT,
            [EMULATOR_SESSION_MACHINE_RESET_COMPLETED] = X86_DEBUG_MACHINE_RESET
        };
        x86_debug_result result = {0};
        lib_status status = x86_debug_observe_machine(command->debug, states[completed], LIB_STATUS_OK, &result);
        ibmpc_product_command_copy_debug(command, completed, &result, status, out_result);
    }
}

lib_status ibmpc_product_command_initialize(ibmpc_product_command_context *command,
    emulator_product_monitor_provider *monitor, emulator_session_command_provider *provider)
{
    monitor->extension_commands = command->extensions.help;
    monitor->submit_fixed = ibmpc_product_command_submit_fixed;
    monitor->submit_extension = ibmpc_product_command_submit_extension;
    provider->open = emulator_product_monitor_provider_open;
    provider->reject_line = ibmpc_product_command_reject_line;
    provider->submit_line = ibmpc_product_command_submit_line;
    provider->note_runtime = ibmpc_product_command_note_runtime;
    return x86_debug_create(&command->debug);
}

void ibmpc_product_command_dispose(ibmpc_product_command_context *command)
{
    x86_debug_destroy(command->debug);
}
