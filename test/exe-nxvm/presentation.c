#include "exe-nxvm/product.c"
#include "emulator/product/composition_interface.h"
#include "emulator/product/monitor_interface.h"
#include "lib/types/text_interface.h"
#undef NDEBUG
#include "lib/types/test_interface.h"

enum {
    EXE_NXVM_TEST_MONITOR, EXE_NXVM_TEST_START, EXE_NXVM_TEST_CONFIG_ERROR,
    EXE_NXVM_TEST_BAD_HELP, EXE_NXVM_TEST_DUPLICATE, EXE_NXVM_TEST_HANDLER
};
static const lib_status exe_nxvm_test_expected[] = {
    LIB_STATUS_OK, LIB_STATUS_OK, LIB_STATUS_IO_ERROR,
    LIB_STATUS_INVALID_ARGUMENT, LIB_STATUS_INVALID_STATE, LIB_STATUS_INVALID_ARGUMENT
};
static lib_size exe_nxvm_test_case;
static lib_i32 exe_nxvm_test_disposed;
static const struct exe_nxvm_test_options {
    lib_i32 control, full;
    lib_bool adaptive, capture;
} *exe_nxvm_test_option;
static emulator_product_monitor_provider exe_nxvm_test_monitor;

static emulator_session_request exe_nxvm_test_close(void *context)
{
    lib_test_assert(context == &exe_nxvm_test_monitor);
    return EMULATOR_SESSION_REQUEST_NONE;
}

static lib_bool exe_nxvm_test_handler(void *context, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out)
{
    (void)context;
    (void)state;
    (void)identifier;
    (void)out;
    return LIB_FALSE;
}

static lib_status exe_nxvm_test_configure(void *context, emulator_machine *machine,
    emulator_session_command_provider *command, kvm_base_hotkey_registry *hotkeys)
{
    static const emulator_product_help_row row = {"Esc", "pause"};
    lib_test_assert(context == &exe_nxvm_test_monitor && machine == (emulator_machine *)context);
    if (exe_nxvm_test_case == EXE_NXVM_TEST_CONFIG_ERROR) return LIB_STATUS_IO_ERROR;
    exe_nxvm_test_monitor.hotkeys = (emulator_product_help_map){&row, 1u};
    if (exe_nxvm_test_case == EXE_NXVM_TEST_BAD_HELP) exe_nxvm_test_monitor.hotkeys.rows = LIB_NULL;
    command->context = context;
    command->handle_window_close = exe_nxvm_test_close;
    if (exe_nxvm_test_case == EXE_NXVM_TEST_HANDLER) command->handle_hotkey = exe_nxvm_test_handler;
    if (exe_nxvm_test_case == EXE_NXVM_TEST_START || exe_nxvm_test_case == EXE_NXVM_TEST_DUPLICATE)
        return kvm_base_hotkey_registry_register(hotkeys,
            &(kvm_base_hotkey_registration){LIB_KEY_ESCAPE, 0u, "fixture", LIB_FALSE});
    return LIB_STATUS_OK;
}

static void exe_nxvm_test_dispose(void *context)
{
    lib_test_assert(context == &exe_nxvm_test_monitor);
    ++exe_nxvm_test_disposed;
}

static void exe_nxvm_test_pause(emulator_session_command_provider *command)
{
    emulator_session_command_result result = {0};
    const lib_u8 toggle[] = "pause-toggle";
    lib_test_assert(command->handle_hotkey(command->context, EMULATOR_SESSION_MACHINE_RUNNING,
        toggle, &result) && result.request == EMULATOR_SESSION_REQUEST_PAUSE);
    lib_test_assert(command->handle_hotkey(command->context, EMULATOR_SESSION_MACHINE_PAUSED,
        toggle, &result) && result.request == EMULATOR_SESSION_REQUEST_RESUME);
    lib_test_assert(command->handle_hotkey(command->context, EMULATOR_SESSION_MACHINE_STOPPED,
        toggle, &result) && lib_text_find_substring(result.text, "Machine is stopped"));
    lib_test_assert(command->handle_hotkey(command->context, EMULATOR_SESSION_MACHINE_ERROR,
        toggle, &result) && lib_text_find_substring(result.text, "Machine has failed"));
    lib_test_assert(!command->handle_hotkey(command->context, EMULATOR_SESSION_MACHINE_RUNNING,
        (const lib_u8 *)"unknown", &result));
}

/* Observe the actual host definition without opening a native session. */
static lib_i32 exe_nxvm_test_present(const struct exe_nxvm_host *host, const nxvm_backend_definition *definition)
{
    exe_nxvm_presentation presentation = { .host = host, .definition = definition };
    emulator_session_options session = {0};
    lib_test_assert(lib_text_find_substring(EXE_NXVM_BANNER, NXVM_BACKEND_ABI));
    lib_test_assert(!lib_text_compare(host->build_timestamp, "test"));
    lib_test_assert(definition->machine->machine == &exe_nxvm_test_monitor);
    lib_status status = exe_nxvm_configure(&presentation,
        (emulator_machine *)&exe_nxvm_test_monitor, &session);
    lib_test_assert(status == exe_nxvm_test_expected[exe_nxvm_test_case]);
    if (exe_nxvm_test_case == EXE_NXVM_TEST_HANDLER)
        lib_test_assert(session.command.handle_hotkey == exe_nxvm_test_handler);
    if (status == LIB_STATUS_OK) {
        const lib_bool start = exe_nxvm_test_case == EXE_NXVM_TEST_START;
        const lib_bool full = exe_nxvm_test_option->full == 1;
        const emulator_session_presentation_options *ui = &session.presentation;
        lib_test_assert(session.console_control ==
            (exe_nxvm_test_option->control < 0 ? !start : exe_nxvm_test_option->control));
        lib_test_assert(ui->kvm.window.full_screen == full &&
            ui->kvm.display == (full ? KVM_TYPES_SESSION_WINDOW : KVM_TYPES_SESSION_CONSOLE));
        lib_test_assert(ui->kvm.window.keep_mouse_capture_on_unfocus == exe_nxvm_test_option->capture);
        lib_test_assert(ui->kvm.window.content_policy == (exe_nxvm_test_option->adaptive
            ? KVM_TYPES_WINDOW_CONTENT_ADAPTIVE : KVM_TYPES_WINDOW_CONTENT_SCALE));
        lib_test_assert(ui->kvm.console.hotkeys.count == 1u && ui->kvm.window.component.hotkeys.count == 1u);
        lib_test_assert(ui->kvm.console.hotkeys.entries[0].key == LIB_KEY_ESCAPE &&
            ui->kvm.window.component.hotkeys.entries[0].key == LIB_KEY_ESCAPE);
        lib_test_assert(lib_text_find_substring(ui->running_window_title, "(Running)") &&
            lib_text_find_substring(ui->paused_window_title, "(Paused)"));
        lib_test_assert(lib_text_find_substring(ui->graphics_console_status_text, "running in the window") &&
            lib_text_find_substring(ui->graphics_console_status_text, "Esc"));
        lib_test_assert(session.command.handle_window_close == exe_nxvm_test_close);
        emulator_session_command_result result = {0};
        session.command.open(session.command.context, &result);
        lib_test_assert(!result.detail && !result.text[0]);
        if (start) lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_START);
        else {
            lib_test_assert(result.arm_prompt && result.prompt[0]);
            exe_nxvm_test_pause(&session.command);
        }
    }
    exe_nxvm_unconfigure(&presentation);
    return status != LIB_STATUS_OK;
}

static lib_i32 exe_nxvm_test_launch(const nxvm_backend_request *request)
{
    const nxvm_backend_product *product = request->product;
    const emulator_product_machine machine = {.machine = &exe_nxvm_test_monitor};
    const lib_size count = exe_nxvm_test_option->control < 0
        ? sizeof(exe_nxvm_test_expected) / sizeof(exe_nxvm_test_expected[0]) : EXE_NXVM_TEST_CONFIG_ERROR;
    for (exe_nxvm_test_case = 0; exe_nxvm_test_case < count; ++exe_nxvm_test_case) {
        const lib_bool start = exe_nxvm_test_case == EXE_NXVM_TEST_START;
        const nxvm_backend_definition definition = {
            .machine = &machine, .context = &exe_nxvm_test_monitor,
            .configure = exe_nxvm_test_configure, .unconfigure = exe_nxvm_test_dispose,
            .pause_key = start ? 0 : LIB_KEY_ESCAPE, .prefer_monitor = !start,
            .auto_start = start, .adaptive = exe_nxvm_test_option->adaptive,
            .keep_capture = exe_nxvm_test_option->capture};
        exe_nxvm_test_disposed = 0;
        lib_test_assert(product->run == exe_nxvm_run);
        lib_test_assert(exe_nxvm_test_present(product->host, &definition) ==
            (exe_nxvm_test_expected[exe_nxvm_test_case] != LIB_STATUS_OK));
        lib_test_assert(exe_nxvm_test_disposed == 1);
    }
    return 0;
}

int main(void)
{
    const nxvm_backend_descriptor backend = {.identity = "Test", .launch = exe_nxvm_test_launch};
    static const struct exe_nxvm_test_options options[] = {
        {-1, -1, LIB_FALSE, LIB_FALSE},
        { 0,  0, LIB_TRUE,  LIB_FALSE},
        { 1,  1, LIB_FALSE, LIB_TRUE},
        { 1,  0, LIB_TRUE,  LIB_TRUE},
        { 0,  1, LIB_TRUE,  LIB_TRUE}
    };
    for (lib_size i = 0; i < sizeof(options) / sizeof(options[0]); ++i) {
        exe_nxvm_test_option = &options[i];
        exe_nxvm_config config = {.console_control = exe_nxvm_test_option->control,
            .initial_full_screen = exe_nxvm_test_option->full};
        lib_test_assert(exe_nxvm_product_launch(&backend, &config, "test") == 0);
        lib_test_assert(!config.request.product);
    }
    return 0;
}
