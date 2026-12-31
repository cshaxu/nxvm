#include "exe-nxvm/product_interface.h"
#include "exe-nxvm/version.h"
#include "lib/types/file_interface.h"
#include "emulator/session/result_interface.h"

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

lib_i32 exe_nxvm_product_launch(const nxvm_backend_descriptor *backend,
    nxvm_backend_request *request, const char *build_timestamp)
{
    const nxvm_backend_product product = {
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
