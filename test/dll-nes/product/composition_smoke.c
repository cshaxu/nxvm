#include "lib/types/test_interface.h"

#include "product/composition.h"

static void dll_nes_test_product_machine(const char *name, lib_bool whp)
{
    lib_test_assert(*name && !whp);
}

int main(void)
{
    const nxvm_backend_product product = {
        .name = "NXVM test", .banner = "Test banner", .build_timestamp = "stamp",
        .machine = "fixture", .show_machine = dll_nes_test_product_machine
    };
    dll_nes_product_startup_config config = { .rom_path = "mynes-no-such-startup-rom.nes" };

    /* Media admission precedes session/UI construction. A missing ROM must
     * unwind the machine and driver without starting the cooked session. */
    lib_test_assert(dll_nes_product_composition_run(&config, &product) == 1);
    lib_test_assert(dll_nes_product_composition_run(0, &product) == 1);
    return 0;
}
