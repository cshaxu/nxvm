#include "lib/types/text_interface.h"
#include "controls.h"
#include "../board/power_interface.h"
#include "../machine/driver_interface.h"
#include "emulator/product/monitor_interface.h"
#include "lib/types/file_interface.h"

_Static_assert(lib_offsetof(dll_runos_product_controls, monitor) == 0,
    "RunOS callbacks share the Monitor address");

static void dll_runos_product_start_guest(void *context, emulator_session_command_result *out)
{
    const dll_runos_product_controls *controls = context;
    (void)emulator_product_monitor_request_lifecycle(context,
        EMULATOR_PRODUCT_MONITOR_COMMAND_START, EMULATOR_SESSION_MACHINE_STOPPED, out);
    out->detail = controls->window_help;
}

static void dll_runos_product_submit(void *context, emulator_session_machine_state state,
    const char *line, emulator_session_command_result *out)
{
    if (lib_text_compare(line, "r") == 0) line = "resume";
    else if (lib_text_compare(line, "b") == 0) line = "reset";
    else if (lib_text_compare(line, "q") == 0) line = "exit";
    emulator_product_monitor_provider_submit_line(context, state, line, out);
}

static emulator_session_request dll_runos_product_handle_window_close(void *context)
{
    const emulator_product_monitor_provider *monitor = context;
    return dll_runos_machine_request_power_button(monitor->context)
        ? EMULATOR_SESSION_REQUEST_NONE
        : EMULATOR_SESSION_REQUEST_PAUSE;
}

static void dll_runos_product_note_viewport(void *context, const kvm_types_window_viewport *viewport)
{
    const emulator_product_monitor_provider *monitor = context;
    dll_runos_machine_engine *engine = monitor->context;
    const lib_u32 width = viewport->width > IBMPC_HARDWARE_CHIPS_SVGA_WIDTH ? IBMPC_HARDWARE_CHIPS_SVGA_WIDTH : viewport->width;
    const lib_u32 height = viewport->height > IBMPC_HARDWARE_CHIPS_SVGA_HEIGHT ? IBMPC_HARDWARE_CHIPS_SVGA_HEIGHT : viewport->height;
    if (width && height)
        dll_runos_machine_request_viewport(engine, width | (height << 16) | 0x80000000u);
}

static lib_bool dll_runos_product_handle_hotkey(void *context, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out)
{
    dll_runos_product_controls *controls = context;
    return ibmpc_product_hotkey_dispatch(&controls->keys, &controls->monitor, state, identifier, out);
}

static void dll_runos_product_note_runtime(void *context, emulator_session_machine_state prior,
    emulator_session_machine_state completed, emulator_session_command_result *out)
{
    if (completed == EMULATOR_SESSION_MACHINE_RUNNING) return;
    emulator_product_monitor_provider_note_runtime(context, prior, completed, out);
    const emulator_product_monitor_provider *monitor = context;
    dll_runos_machine_engine *engine = monitor->context;
    if (completed == EMULATOR_SESSION_MACHINE_ERROR && engine->failure[0])
        (void)lib_c_snprintf(out->text, sizeof(out->text), "Machine error. %s\n", engine->failure);
    if (completed == EMULATOR_SESSION_MACHINE_STOPPED && engine->power && engine->power->shutdown) {
        out->exit_requested = LIB_TRUE;
        return;
    }
    if (prior != EMULATOR_SESSION_MACHINE_RUNNING || completed != EMULATOR_SESSION_MACHINE_PAUSED) return;

    /* The executor has now published the last active interval. */
    const lib_size used = lib_text_length(out->text);
    char *stats = out->text + used;
    const lib_size available = sizeof(out->text) - used;
    if (dll_runos_machine_speed(monitor->context, stats, available) != LIB_STATUS_OK)
        (void)lib_c_snprintf(stats, available, "Timing unavailable.\n");
}

lib_status dll_runos_product_configure(void *context, emulator_machine *machine,
    emulator_session_options *session)
{
    dll_runos_product_controls *controls = context;
    emulator_product_monitor_provider *monitor = &controls->monitor;
    controls->product->show_machine(controls->product->machine, LIB_TRUE);
    controls->keys.machine = machine;
    lib_status status = ibmpc_product_hotkey_configure(&controls->keys, monitor);
    if (status != LIB_STATUS_OK) return status;
    *session = (emulator_session_options){
        .console_control = controls->console_control,
        .command = {
            .context = monitor,
            .open = dll_runos_product_start_guest,
            .reject_line = emulator_product_monitor_provider_reject_line,
            .submit_line = dll_runos_product_submit,
            .note_runtime = dll_runos_product_note_runtime,
            .handle_window_close = dll_runos_product_handle_window_close,
            .note_viewport = dll_runos_product_note_viewport,
            .handle_hotkey = dll_runos_product_handle_hotkey
        }
    };

    emulator_session_presentation_options *out = &session->presentation;
    out->kvm.window.full_screen = controls->initial_full_screen;
    out->kvm.display = controls->initial_full_screen ? KVM_TYPES_SESSION_WINDOW : KVM_TYPES_SESSION_CONSOLE;
    out->kvm.window.content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    out->kvm.window.keep_mouse_capture_on_unfocus = LIB_TRUE;
    status = emulator_product_monitor_format_window_titles(controls->product->name,
        controls->running_title, sizeof(controls->running_title),
        controls->paused_title, sizeof(controls->paused_title));
    if (status != LIB_STATUS_OK) return status;
    status = emulator_product_monitor_format_window_status(controls->product->name, monitor->hotkeys,
        controls->window_help, sizeof(controls->window_help));
    if (status != LIB_STATUS_OK) return status;
    out->running_window_title = controls->running_title;
    out->paused_window_title = controls->paused_title;
    out->graphics_console_status_text = controls->window_help;
    out->kvm.window.component.hotkeys = controls->keys.registry;
    out->kvm.console.hotkeys = controls->keys.registry;
    return LIB_STATUS_OK;
}
