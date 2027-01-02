#include "lib/types/test_interface.h"
#include "ibmpc-product/entry_interface.h"
#include "../x86-debug/product/allocation_probe_interface.h"
#include "../emulator/machine/input_probe_interface.h"

int main(void)
{
    ibmpc_product_context product = {0};
    emulator_machine *machine = emulator_machine_test_stopped((emulator_machine_driver){0});
    emulator_session_command_provider provider = {0};
    lib_test_assert(ibmpc_product_initialize(LIB_NULL, machine, LIB_NULL, &provider) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_product_initialize(&product, LIB_NULL, LIB_NULL, &provider) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_product_initialize(&product, machine, LIB_NULL, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);

    ibmpc_product_extensions extensions = {
        .command.context = &product.command, .hotkey.context = &product.hotkey
    };
    x86_debug_product_test_fail_next_allocation();
    lib_test_assert(ibmpc_product_initialize(&product, machine, &extensions, &provider) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(!provider.context && !provider.submit_line && !provider.handle_window_close && !provider.handle_hotkey);
    ibmpc_product_dispose(&product);
    lib_test_assert(!x86_debug_product_test_live());

    for (lib_u32 i = 0; i < 2u; ++i) {
        lib_test_assert(ibmpc_product_initialize(&product, machine, i ? &extensions : LIB_NULL, &provider) == LIB_STATUS_OK);
        lib_test_assert(product.command.machine == machine && product.hotkey.machine == machine);
        lib_test_assert(product.command.extensions.context == (i ? &product.command : LIB_NULL));
        lib_test_assert(product.hotkey.extensions.context == (i ? &product.hotkey : LIB_NULL));
        lib_test_assert(provider.context == &product.monitor && product.monitor.context == &product.command);
        lib_test_assert(!provider.open && provider.submit_line && provider.handle_hotkey && product.command.debug);
        lib_test_assert(provider.handle_window_close(provider.context) == EMULATOR_SESSION_REQUEST_PAUSE);
        lib_test_assert(product.hotkey.registry.count && product.monitor.hotkeys.rows);
        lib_test_assert(x86_debug_product_test_live() == 1u);
        ibmpc_product_dispose(&product);
        lib_test_assert(!x86_debug_product_test_live());
    }
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    return 0;
}
