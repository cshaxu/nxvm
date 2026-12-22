#include "controls.h"
#include "../board/power_interface.h"
#include "../machine/driver_interface.h"
#include "emulator/product/monitor_interface.h"
#include "lib/types/file_interface.h"
#include "x86-ibmpc/product/keyboard_interface.h"

static const emulator_product_help_row hotkeys[] = {
    {"Ctrl+Alt+P", "pause or resume"},
    {"Ctrl+Alt+A", "toggle adaptive guest resolution"},
    {"Ctrl+Alt+F", "switch Console / Window"},
    {"Ctrl+Alt+D", "send Ctrl+Alt+Del to the guest"},
    {"Ctrl+Alt+M", "release captured mouse"}
};

static void start_guest(void *context, emulator_session_command_result *out)
{
    (void)emulator_product_monitor_request_lifecycle(context,
        EMULATOR_PRODUCT_MONITOR_COMMAND_START, EMULATOR_SESSION_MACHINE_STOPPED, out);
    (void)lib_c_snprintf(out->text, sizeof(out->text),
        "Ctrl+Alt+P pauses the guest. Monitor commands: r resume, b reset, q quit.\n");
}

static void submit(void *context, emulator_session_machine_state state,
    const char *line, emulator_session_command_result *out)
{
    if (lib_text_compare(line, "r") == 0) line = "resume";
    else if (lib_text_compare(line, "b") == 0) line = "reset";
    else if (lib_text_compare(line, "q") == 0) line = "exit";
    emulator_product_monitor_provider_submit_line(context, state, line, out);
}

static void note_viewport(void *context, const kvm_window_viewport *viewport)
{
    const emulator_product_monitor_provider *monitor = context;
    runos_engine *engine = monitor->context;
    const lib_u32 width = viewport->width > RUNOS_DISPLAY_WIDTH ? RUNOS_DISPLAY_WIDTH : viewport->width;
    const lib_u32 height = viewport->height > RUNOS_DISPLAY_HEIGHT ? RUNOS_DISPLAY_HEIGHT : viewport->height;
    if (engine->adaptive && width && height)
        lib_atomic_u32_store_explicit(&engine->display.chip.viewport,
            width | (height << 16) | 0x80000000u, LIB_MEMORY_ORDER_RELAXED);
}

static void set_adaptive(runos_engine *engine, lib_bool active, emulator_session_command_result *out)
{
    engine->adaptive = active;
    if (!active)
        lib_atomic_u32_store_explicit(&engine->display.chip.viewport, 0, LIB_MEMORY_ORDER_RELAXED);
    out->set_content_policy = LIB_TRUE;
    out->content_policy = active ? KVM_WINDOW_CONTENT_ADAPTIVE : KVM_WINDOW_CONTENT_FIXED;
}

static lib_bool handle_hotkey(void *context, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out)
{
    const emulator_product_monitor_provider *monitor = context;
    runos_engine *engine = monitor->context;
    if (lib_text_compare((const char *)identifier, "adaptive") == 0) {
        if (state == EMULATOR_SESSION_MACHINE_RUNNING)
            set_adaptive(engine, !engine->adaptive, out);
        return LIB_TRUE;
    }
    if (lib_text_compare((const char *)identifier, "switch-display") == 0) {
        /* The session is the only writer. Capture consumes the preference. */
        const lib_i32 current = lib_atomic_i32_load_explicit(&engine->window, LIB_MEMORY_ORDER_RELAXED);
        lib_atomic_i32_store_explicit(&engine->window, !current, LIB_MEMORY_ORDER_RELEASE);
        return LIB_TRUE;
    }
    if (lib_text_compare((const char *)identifier, "pause-toggle") != 0)
        return x86_ibmpc_product_keyboard_handle_hotkey(engine->host, state, identifier, out);

    emulator_session_request request;
    if (!emulator_session_request_pause_toggle(state, &request)) return LIB_TRUE;
    return emulator_product_monitor_request_lifecycle(context,
        request == EMULATOR_SESSION_REQUEST_RESUME ? EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME :
        EMULATOR_PRODUCT_MONITOR_COMMAND_PAUSE, state, out);
}

static void note_runtime(void *context, emulator_session_machine_state prior,
    emulator_session_machine_state completed, emulator_session_command_result *out)
{
    emulator_product_monitor_provider_note_runtime(context, prior, completed, out);
    const emulator_product_monitor_provider *monitor = context;
    runos_engine *engine = monitor->context;
    if (completed == EMULATOR_SESSION_MACHINE_STOPPED ||
        completed == EMULATOR_SESSION_MACHINE_RESET_COMPLETED ||
        completed == EMULATOR_SESSION_MACHINE_ERROR)
        set_adaptive(engine, LIB_FALSE, out);
    if (prior != EMULATOR_SESSION_MACHINE_RUNNING) return;
    if (completed == EMULATOR_SESSION_MACHINE_STOPPED && engine->power && engine->power->shutdown)
        (void)lib_c_snprintf(out->text, sizeof(out->text), "%s power off. Machine stopped.\n",
            runos_power_reason(engine->power));
    if (completed != EMULATOR_SESSION_MACHINE_PAUSED) return;

    /* The executor has now published the last active interval. */
    const lib_size used = lib_text_length(out->text);
    char *stats = out->text + used;
    const lib_size available = sizeof(out->text) - used;
    if (runos_speed(monitor->context, stats, available) != LIB_STATUS_OK)
        (void)lib_c_snprintf(stats, available, "Timing unavailable.\n");
}

lib_status runos_configure_control(void *context, emulator_machine *machine,
    emulator_session_options *out)
{
    /* The single product session borrows this provider until teardown. */
    static emulator_product_monitor_provider monitor;
    monitor.context = context;
    monitor.hotkeys = (emulator_product_help_map){hotkeys, sizeof(hotkeys) / sizeof(hotkeys[0])};
    *out = (emulator_session_options){
        .display = EMULATOR_SESSION_DISPLAY_CONSOLE,
        .machine = machine,
        .command = {
            .context = &monitor,
            .open = start_guest,
            .reject_line = emulator_product_monitor_provider_reject_line,
            .submit_line = submit,
            .note_runtime = note_runtime,
            .note_viewport = note_viewport,
            .handle_hotkey = handle_hotkey
        }
    };
    return LIB_STATUS_OK;
}

lib_status runos_configure_ui(void *context, emulator_ui_options *out)
{
    (void)context;
    out->running_window_title = "RunOS";
    out->paused_window_title = "RunOS (paused)";
    out->graphics_console_status_text = "RunOS - Ctrl+Alt+F for text Console, Ctrl+Alt+P to pause";
    static const struct { lib_u32 key; const char *action; } bindings[] = {
        {'A', "adaptive"}, {'P', "pause-toggle"}, {'F', "switch-display"},
        {'D', "send-ctrl-alt-del"}, {'M', "release-window-mouse"}
    };
    kvm_hotkey_registry_initialize(&out->hotkeys);
    for (lib_size i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i) {
        lib_status status = kvm_hotkey_registry_register(&out->hotkeys, bindings[i].key,
            BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT, bindings[i].action);
        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}
