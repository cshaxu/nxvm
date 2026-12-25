#include "lib/types/test_interface.h"

#include "product/composition.h"

int main(void)
{
    app_mynes_product_startup_config config = { .rom_path = "mynes-no-such-startup-rom.nes" };

    /* Media admission precedes session/UI construction. A missing ROM must
     * unwind the machine and driver without starting the cooked session. */
    lib_test_assert(app_mynes_product_composition_run(&config, "stamp") == 1);
    lib_test_assert(app_mynes_product_composition_run(0, "stamp") == 1);
    return 0;
}
