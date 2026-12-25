#include "lib/types/text_interface.h"
#include "lib/types/atomic_interface.h"
#include "controls.h"
#include "../board/power_interface.h"
#include "../machine/driver_interface.h"
#include "emulator/product/monitor_interface.h"
#include "lib/types/file_interface.h"
#include "ibmpc-product/hotkey_interface.h"

static const emulator_product_help_row app_runos_product_hotkeys[] = {
    {"Ctrl+Alt+P", "pause or resume"},
    {"Ctrl+Alt+F", "toggle fullscreen (Window only)"},
    {"Ctrl+Alt+I", "switch Console / Window"},
    {"Ctrl+Alt+D", "send Ctrl+Alt+Del to the guest"},
    {"Ctrl+Alt+M", "release captured mouse"}
};

/* The UI borrows this page for the lifetime of the product session. */
static char app_runos_product_window_help[EMULATOR_SESSION_TEXT_CAPACITY];
static const char *app_runos_product_hotkey_help;

static void app_runos_product_start_guest(void *context, emulator_session_command_result *out)
{
    (void)emulator_product_monitor_request_lifecycle(context,
        EMULATOR_PRODUCT_MONITOR_COMMAND_START, EMULATOR_SESSION_MACHINE_STOPPED, out);
    out->detail = app_runos_product_hotkey_help;
}

static void app_runos_product_submit(void *context, emulator_session_machine_state state,
    const char *line, emulator_session_command_result *out)
{
    if (lib_text_compare(line, "r") == 0) line = "resume";
    else if (lib_text_compare(line, "b") == 0) line = "reset";
    else if (lib_text_compare(line, "q") == 0) line = "exit";
    emulator_product_monitor_provider_submit_line(context, state, line, out);
}

static emulator_session_request app_runos_product_handle_window_close(void *context)
{
    const emulator_product_monitor_provider *monitor = context;
    return app_runos_machine_request_power_button(monitor->context)
        ? EMULATOR_SESSION_REQUEST_NONE
        : EMULATOR_SESSION_REQUEST_PAUSE;
}

static void app_runos_product_note_viewport(void *context, const kvm_types_window_viewport *viewport)
{
    const emulator_product_monitor_provider *monitor = context;
    app_runos_machine_engine *engine = monitor->context;
    const lib_u32 width = viewport->width > NXVM_HARDWARE_CHIPS_SVGA_WIDTH ? NXVM_HARDWARE_CHIPS_SVGA_WIDTH : viewport->width;
    const lib_u32 height = viewport->height > NXVM_HARDWARE_CHIPS_SVGA_HEIGHT ? NXVM_HARDWARE_CHIPS_SVGA_HEIGHT : viewport->height;
    if (width && height)
        app_runos_machine_request_viewport(engine, width | (height << 16) | 0x80000000u);
}

static lib_bool app_runos_product_handle_hotkey(void *context, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out)
{
    const emulator_product_monitor_provider *monitor = context;
    app_runos_machine_engine *engine = monitor->context;
    if (lib_text_compare((const char *)identifier, "switch-display") == 0) {
        /* The session is the only writer. Capture consumes the preference. */
        const lib_i32 current = lib_atomic_i32_load_explicit(&engine->window, LIB_MEMORY_ORDER_RELAXED);
        lib_atomic_i32_store_explicit(&engine->window, !current, LIB_MEMORY_ORDER_RELEASE);
        return LIB_TRUE;
    }
    if (lib_text_compare((const char *)identifier, "pause-toggle") != 0)
        return ibmpc_product_hotkey_handle(engine->host, state, identifier, out);

    emulator_session_request request;
    if (!emulator_session_request_pause_toggle(state, &request)) return LIB_TRUE;
    return emulator_product_monitor_request_lifecycle(context,
        request == EMULATOR_SESSION_REQUEST_RESUME ? EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME :
        EMULATOR_PRODUCT_MONITOR_COMMAND_PAUSE, state, out);
}

static void app_runos_product_note_runtime(void *context, emulator_session_machine_state prior,
    emulator_session_machine_state completed, emulator_session_command_result *out)
{
    if (completed == EMULATOR_SESSION_MACHINE_RUNNING) return;
    emulator_product_monitor_provider_note_runtime(context, prior, completed, out);
    const emulator_product_monitor_provider *monitor = context;
    app_runos_machine_engine *engine = monitor->context;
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
    if (app_runos_machine_speed(monitor->context, stats, available) != LIB_STATUS_OK)
        (void)lib_c_snprintf(stats, available, "Timing unavailable.\n");
}

lib_status app_runos_product_configure(void *context, emulator_machine *machine,
    emulator_session_options *session)
{
    /* The single product session borrows this provider until teardown. */
    static emulator_product_monitor_provider monitor;
    monitor.context = context;
    monitor.hotkeys = (emulator_product_help_map){app_runos_product_hotkeys, sizeof(app_runos_product_hotkeys) / sizeof(app_runos_product_hotkeys[0])};
    (void)machine;
    *session = (emulator_session_options){
        .command = {
            .context = &monitor,
            .open = app_runos_product_start_guest,
            .reject_line = emulator_product_monitor_provider_reject_line,
            .submit_line = app_runos_product_submit,
            .note_runtime = app_runos_product_note_runtime,
            .handle_window_close = app_runos_product_handle_window_close,
            .note_viewport = app_runos_product_note_viewport,
            .handle_hotkey = app_runos_product_handle_hotkey
        }
    };

    emulator_session_presentation_options *out = &session->presentation;
    const app_runos_machine_engine *engine = context;
    out->kvm.full_screen = lib_atomic_i32_load_explicit(&engine->window, LIB_MEMORY_ORDER_ACQUIRE);
    out->kvm.window.content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    out->kvm.window.keep_mouse_capture_on_unfocus = LIB_TRUE;
    out->running_window_title = "RunOS";
    out->paused_window_title = "RunOS (paused)";
    const lib_i32 header = lib_c_snprintf(app_runos_product_window_help, sizeof(app_runos_product_window_help),
        "%s\n\nBuilt on %s\n\n", app_runos_product_info.banner, app_runos_product_info.build_timestamp);
    if (header < 0 || (lib_size)header >= sizeof(app_runos_product_window_help)) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_size used = (lib_size)header;
    app_runos_product_hotkey_help = app_runos_product_window_help + used;
    for (lib_size i = 0; i < sizeof(app_runos_product_hotkeys) / sizeof(app_runos_product_hotkeys[0]); ++i) {
        const lib_size room = sizeof(app_runos_product_window_help) - used;
        const lib_i32 n = lib_c_snprintf(app_runos_product_window_help + used, room,
            "%s  %s\n", app_runos_product_hotkeys[i].key, app_runos_product_hotkeys[i].description);
        if (n < 0 || (lib_size)n >= room) return LIB_STATUS_LIMIT_EXCEEDED;
        used += (lib_size)n;
    }
    out->graphics_console_status_text = app_runos_product_window_help;
    static const kvm_base_hotkey_registration bindings[] = {
        {'P', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "pause-toggle", LIB_FALSE},
        {'I', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "switch-display", LIB_TRUE},
        {'F', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, KVM_TYPES_TOGGLE_FULLSCREEN, LIB_TRUE},
        {'D', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "send-ctrl-alt-del", LIB_FALSE},
        {'M', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "release-window-mouse", LIB_FALSE}
    };
    kvm_base_hotkey_registry *registry = &out->kvm.window.component.hotkeys;
    for (lib_size i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i) {
        lib_status status = kvm_base_hotkey_registry_register(registry, &bindings[i]);
        if (status != LIB_STATUS_OK) return status;
    }
    out->kvm.console.hotkeys = *registry;
    return LIB_STATUS_OK;
}
