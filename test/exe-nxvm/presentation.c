#include "exe-nxvm/product_interface.h"
#include "emulator/product/monitor_interface.h"
#include "emulator/session/session_interface.h"
#include "lib/types/text_interface.h"
#undef NDEBUG
#include "lib/types/test_interface.h"

static lib_i32 exe_nxvm_test_launch(const nxvm_backend_request *request)
{
    const emulator_product_help_row row = {"Esc", "pause"};
    emulator_product_monitor_provider monitor = {.hotkeys = {&row, 1u}};
    const kvm_base_hotkey_registry registry = {.entries = {{LIB_KEY_ESCAPE, 0u, "pause", LIB_FALSE}}, .count = 1u};
    const nxvm_backend_product *product = request->product;
    for (lib_i32 start = 0; start <= 1; ++start) {
        emulator_session_options session = {.command.context = &monitor};
        const nxvm_backend_policy policy = {.default_console_control = !start,
            .auto_start = start, .adaptive = start, .keep_capture = start};
        lib_test_assert(product->present(product, &session, &registry, policy) == LIB_STATUS_OK);
        const emulator_session_presentation_options *ui = &session.presentation;
        const lib_bool full = request->initial_full_screen == 1;
        lib_test_assert(session.console_control == (request->console_control < 0
            ? !start : request->console_control == 1));
        lib_test_assert(ui->kvm.window.full_screen == full &&
            ui->kvm.display == (full ? KVM_TYPES_SESSION_WINDOW : KVM_TYPES_SESSION_CONSOLE));
        lib_test_assert(ui->kvm.window.keep_mouse_capture_on_unfocus == start);
        if (start) lib_test_assert(ui->kvm.window.content_policy == KVM_TYPES_WINDOW_CONTENT_ADAPTIVE);
        lib_test_assert(ui->kvm.console.hotkeys.count == 1u && ui->kvm.window.component.hotkeys.count == 1u);
        lib_test_assert(lib_text_find_substring(ui->running_window_title, "(Running)") &&
            lib_text_find_substring(ui->paused_window_title, "(Paused)"));
        lib_test_assert(lib_text_find_substring(ui->graphics_console_status_text, "running in the window") &&
            lib_text_find_substring(ui->graphics_console_status_text, "Esc"));
        emulator_session_command_result result = {0};
        session.command.open(session.command.context, &result);
        lib_test_assert(!result.detail && !result.text[0]);
        if (start) {
            lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_START);
            product->prompt(&monitor, &result);
        }
        lib_test_assert(result.arm_prompt && result.prompt[0] && !result.detail &&
            !result.text[0] && result.request == EMULATOR_SESSION_REQUEST_NONE);
    }
    monitor.hotkeys.rows = LIB_NULL;
    emulator_session_options invalid = {.command.context = &monitor};
    lib_test_assert(product->present(product, &invalid, &registry,
        (nxvm_backend_policy){0}) == LIB_STATUS_INVALID_ARGUMENT);
    return 0;
}

int main(void)
{
    const nxvm_backend_descriptor backend = {.identity = "Test", .launch = exe_nxvm_test_launch};
    for (lib_i32 option = -1; option <= 1; ++option) {
        nxvm_backend_request request = {.console_control = option, .initial_full_screen = option};
        lib_test_assert(exe_nxvm_product_launch(&backend, &request, "test") == 0);
        lib_test_assert(!request.product);
    }
    return 0;
}
