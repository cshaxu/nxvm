#ifdef APP_NES_PRIVATE_CONSOLE
#include "../../../tools/test-launcher/private_console_interface.h"
#endif
#include "exe-nxvm/product_interface.h"
#include "emulator/product/composition_interface.h"
#include "product/command_interface.h"

/* Exercise the host policy while the probe controls the native Session. */
static lib_status app_nes_test_integration_configure(void *context, emulator_machine *machine,
    emulator_session_command_provider *command, kvm_base_hotkey_registry *hotkeys)
{
    (void)hotkeys;
    app_nes_product_command_initialize(context, machine, LIB_TRUE);
    *command = (emulator_session_command_provider){
        .context = context,
        .reject_line = emulator_product_monitor_provider_reject_line,
        .submit_line = app_nes_product_command_submit_line,
        .handle_window_close = app_nes_product_command_handle_window_close,
        .note_runtime = app_nes_product_command_note_runtime};
    return LIB_STATUS_OK;
}

static lib_i32 app_nes_test_integration_launch(const nxvm_backend_request *request)
{
    app_nes_product_command_context command = {0};
    const emulator_product_machine machine = {0};
    return request->product->run(request->product->host, &(nxvm_backend_definition){
        .machine = &machine, .context = &command, .configure = app_nes_test_integration_configure,
        .pause_key = LIB_KEY_ESCAPE, .prefer_monitor = LIB_TRUE});
}

int main(int argc, char **argv)
{
#ifdef APP_NES_PRIVATE_CONSOLE
    if (!test_private_console(argc, argv)) return 125;
#else
    (void)argc;
    (void)argv;
#endif
    exe_nxvm_config config = {.console_control = -1, .initial_full_screen = -1};
    return exe_nxvm_product_launch(&(nxvm_backend_descriptor){
        .identity = "NES", .launch = app_nes_test_integration_launch}, &config, "test");
}
