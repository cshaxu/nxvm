#include "exe-nxvm/product_interface.h"
#include "exe-nxvm/version.h"
#include "lib/types/file_interface.h"
#include "emulator/product/monitor_interface.h"
#include "emulator/session/session_interface.h"

struct exe_nxvm_presentation {
    const nxvm_backend_request *request;
    char running[256];
    char paused[256];
    char status[EMULATOR_SESSION_TEXT_CAPACITY];
};

/* The host opens the prompt. The monitor still handles explicit help. */
void exe_nxvm_monitor_open(void *context, emulator_session_command_result *out)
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
static void exe_nxvm_show_banner(const nxvm_backend_product *product, lib_bool whp)
{
    lib_c_printf("%s\n\nBuilt on %s\n\n", product->banner, product->build_timestamp);
    exe_nxvm_show_machine(product->machine, whp);
}

static void exe_nxvm_start_guest(void *context, emulator_session_command_result *out)
{
    (void)emulator_product_monitor_request_lifecycle(context,
        EMULATOR_PRODUCT_MONITOR_COMMAND_START, EMULATOR_SESSION_MACHINE_STOPPED, out);
}

static lib_status exe_nxvm_present(const nxvm_backend_product *product,
    emulator_session_options *session, const kvm_base_hotkey_registry *hotkeys,
    nxvm_backend_policy policy)
{
    struct exe_nxvm_presentation *ui = product->presentation;
    const emulator_product_monitor_provider *monitor = session->command.context;
    lib_status status = emulator_product_monitor_format_window_titles(product->name,
        ui->running, sizeof(ui->running), ui->paused, sizeof(ui->paused));
    if (status != LIB_STATUS_OK) return status;
    status = emulator_product_monitor_format_window_status(product->name, monitor->hotkeys,
        ui->status, sizeof(ui->status));
    if (status != LIB_STATUS_OK) return status;

    const lib_bool full_screen = ui->request->initial_full_screen == 1;
    session->console_control = ui->request->console_control < 0
        ? policy.default_console_control : ui->request->console_control == 1;
    session->command.open = policy.auto_start ? exe_nxvm_start_guest : product->prompt;
    session->presentation = (emulator_session_presentation_options){
        .kvm = {
            .display = full_screen ? KVM_TYPES_SESSION_WINDOW : KVM_TYPES_SESSION_CONSOLE,
            .window.full_screen = full_screen,
            .window.keep_mouse_capture_on_unfocus = policy.keep_capture,
            .window.component.hotkeys = *hotkeys,
            .console.hotkeys = *hotkeys},
        .running_window_title = ui->running,
        .paused_window_title = ui->paused,
        .graphics_console_status_text = ui->status};
    if (policy.adaptive)
        session->presentation.kvm.window.content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    exe_nxvm_show_machine(product->machine, policy.whp);
    return LIB_STATUS_OK;
}

lib_i32 exe_nxvm_product_launch(const nxvm_backend_descriptor *backend,
    nxvm_backend_request *request, const char *build_timestamp)
{
    struct exe_nxvm_presentation ui = {.request = request};
    const nxvm_backend_product product = {
        .presentation = &ui,
        .present = exe_nxvm_present,
        .prompt = exe_nxvm_monitor_open,
        .name = EXE_NXVM_PRODUCT_NAME,
        .banner = EXE_NXVM_PRODUCT_NAME " [" EXE_NXVM_PRODUCT_VERSION "]\n"
            EXE_NXVM_PRODUCT_COPYRIGHT,
        .build_timestamp = build_timestamp,
        .machine = backend->identity,
        .show_banner = exe_nxvm_show_banner,
        .show_machine = exe_nxvm_show_machine
    };
    request->product = &product;
    const lib_i32 result = backend->launch(request);
    request->product = LIB_NULL;
    return result;
}
