#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0a00
#endif
#include "exe-nxvm/product_interface.h"
#include "exe-nxvm/version.h"
#include "lib/types/file_interface.h"
#include "lib/types/text_interface.h"
#ifdef _WIN32
#include "lib/types/os_window_interface.h"
#endif
#include "emulator/session/session_interface.h"
#include "emulator/product/composition_interface.h"
#include "emulator/product/monitor_interface.h"

#define EXE_NXVM_BANNER EXE_NXVM_PRODUCT_NAME " [" EXE_NXVM_PRODUCT_VERSION "]\n" EXE_NXVM_PRODUCT_COPYRIGHT

struct exe_nxvm_host {
    const exe_nxvm_config *config;
    const char *build_timestamp;
};

typedef struct exe_nxvm_presentation {
    const struct exe_nxvm_host *host;
    const nxvm_backend_definition *definition;
    char running[256];
    char paused[256];
    char status[EMULATOR_SESSION_TEXT_CAPACITY];
} exe_nxvm_presentation;

/* The host opens the prompt. The monitor still handles explicit help. */
static void exe_nxvm_monitor_open(void *context, emulator_session_command_result *out)
{
    (void)context;
    *out = (emulator_session_command_result){
        .arm_prompt = LIB_TRUE, .prompt = EMULATOR_SESSION_MONITOR_PROMPT};
}

static void exe_nxvm_show_machine(const char *machine, lib_bool whp)
{
    lib_c_printf("Current Machine: %s (%s%s)\n\n"
        "Type 'help' to view available commands and hotkeys.\n\n", machine,
        sizeof(void *) == 8u ? "x64" : "x86", whp ? ", WHP" : "");
}

/* A non-interactive backend has no Emulator Product startup. */
static void exe_nxvm_show_banner(const struct exe_nxvm_host *host, lib_bool whp)
{
    lib_c_printf("%s\n\nBuilt on %s\n\n", EXE_NXVM_BANNER, host->build_timestamp);
    exe_nxvm_show_machine(host->config->request.product->machine, whp);
}

static void exe_nxvm_start_guest(void *context, emulator_session_command_result *out)
{
    (void)emulator_product_monitor_request_lifecycle(context,
        EMULATOR_PRODUCT_MONITOR_COMMAND_START, EMULATOR_SESSION_MACHINE_STOPPED, out);
}

static lib_bool exe_nxvm_pause(void *context, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out)
{
    if (lib_text_compare((const char *)identifier, "pause-toggle")) return LIB_FALSE;
    emulator_session_request request;
    (void)emulator_session_request_pause_toggle(state, &request);
    return emulator_product_monitor_request_lifecycle(context,
        request == EMULATOR_SESSION_REQUEST_RESUME ? EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME :
            EMULATOR_PRODUCT_MONITOR_COMMAND_PAUSE, state, out);
}

static lib_status exe_nxvm_configure(void *context, emulator_machine *machine,
    emulator_session_options *session)
{
    exe_nxvm_presentation *ui = context;
    const nxvm_backend_definition *policy = ui->definition;
    const exe_nxvm_config *config = ui->host->config;
    kvm_base_hotkey_registry hotkeys = {0};
    lib_status status = policy->configure(policy->context, machine, &session->command, &hotkeys);
    if (status != LIB_STATUS_OK) return status;
    if (policy->pause_key) {
        if (session->command.handle_hotkey) return LIB_STATUS_INVALID_ARGUMENT;
        status = kvm_base_hotkey_registry_register(&hotkeys,
            &(kvm_base_hotkey_registration){policy->pause_key, 0u, "pause-toggle", LIB_FALSE});
        if (status != LIB_STATUS_OK) return status;
        session->command.handle_hotkey = exe_nxvm_pause;
    }
    const emulator_product_monitor_provider *monitor = session->command.context;
    status = emulator_product_monitor_format_window_titles(EXE_NXVM_PRODUCT_NAME,
        ui->running, sizeof(ui->running), ui->paused, sizeof(ui->paused));
    if (status != LIB_STATUS_OK) return status;
    status = emulator_product_monitor_format_window_status(EXE_NXVM_PRODUCT_NAME, monitor->hotkeys,
        ui->status, sizeof(ui->status));
    if (status != LIB_STATUS_OK) return status;

    const lib_bool full_screen = config->initial_full_screen == 1;
    session->console_control = config->console_control < 0
        ? policy->prefer_monitor : config->console_control == 1;
    session->command.open = policy->auto_start ? exe_nxvm_start_guest : exe_nxvm_monitor_open;
    session->presentation = (emulator_session_presentation_options){
        .kvm = {
            .display = full_screen ? KVM_TYPES_SESSION_WINDOW : KVM_TYPES_SESSION_CONSOLE,
            .window.full_screen = full_screen,
            .window.keep_mouse_capture_on_unfocus = policy->keep_capture,
            .window.component.hotkeys = hotkeys,
            .console.hotkeys = hotkeys},
        .running_window_title = ui->running,
        .paused_window_title = ui->paused,
        .graphics_console_status_text = ui->status};
    if (policy->adaptive)
        session->presentation.kvm.window.content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    exe_nxvm_show_machine(config->request.product->machine, policy->whp);
    return LIB_STATUS_OK;
}

static void exe_nxvm_unconfigure(void *context)
{
    const exe_nxvm_presentation *ui = context;
    ui->definition->unconfigure(ui->definition->context);
}

static lib_i32 exe_nxvm_run(const struct exe_nxvm_host *host, const nxvm_backend_definition *definition)
{
    exe_nxvm_presentation ui = {.host = host, .definition = definition};
    return emulator_product_run(&(emulator_product_definition){
        .banner = EXE_NXVM_BANNER, .build_timestamp = host->build_timestamp,
        .machine = *definition->machine, .context = &ui, .configure = exe_nxvm_configure,
        .unconfigure = definition->unconfigure ? exe_nxvm_unconfigure : LIB_NULL});
}

static lib_u32 exe_nxvm_workspace(void)
{
#ifdef _WIN32
    (void)SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    RECT area;
    RECT frame = {0};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0) ||
        !AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0))
        return 0;
    const LONG width = area.right - area.left - (frame.right - frame.left);
    const LONG height = area.bottom - area.top - (frame.bottom - frame.top);
    if (width <= 0 || height <= 0) return 0;
    return (lib_u32)width | ((lib_u32)height << 16);
#else
    return 0;
#endif
}

lib_i32 exe_nxvm_product_launch(const nxvm_backend_descriptor *backend,
    exe_nxvm_config *config, const char *build_timestamp)
{
#ifdef _WIN32
    DWORD mode;
#endif
    const struct exe_nxvm_host host = {config, build_timestamp};
    const nxvm_backend_product product = {
        .host = &host, .machine = backend->identity, .run = exe_nxvm_run,
        .show_banner = exe_nxvm_show_banner, .workspace = exe_nxvm_workspace,
#ifdef _WIN32
        .native_console = GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) &&
            GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode)
#endif
    };
    config->request.product = &product;
    const lib_i32 result = backend->launch(&config->request);
    config->request.product = LIB_NULL;
    return result;
}
