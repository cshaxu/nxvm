#include "lib/types/test_interface.h"

#include "product/composition.h"
#include "kvm/base/publisher_interface.h"
#include "emulator/product/composition_interface.h"

static lib_i32 app_nes_test_product_run(const struct exe_nxvm_host *host,
    const nxvm_backend_definition *definition)
{
    (void)host;
    const emulator_product_machine *machine = definition->machine;
    kvm_base_publisher publisher;
    emulator_machine *emulator;
    emulator_session_command_provider command = {0};
    kvm_base_hotkey_registry keys = {0};
    lib_test_assert(definition->pause_key == LIB_KEY_ESCAPE && definition->prefer_monitor);
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&machine->driver, kvm_base_publisher_output(&publisher),
        &emulator) == LIB_STATUS_OK);
    lib_test_assert(machine->bind(machine->machine, emulator) == LIB_STATUS_OK);
    lib_test_assert(definition->configure(definition->context, emulator, &command, &keys) == LIB_STATUS_IO_ERROR);
    lib_test_assert(machine->bind(machine->machine, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(emulator) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_test_assert(machine->destroy(machine->machine) == LIB_STATUS_OK);
    return 1;
}

int main(void)
{
    const nxvm_backend_product product = {.run = app_nes_test_product_run};
    app_nes_product_startup_config config = { .rom_path = "mynes-no-such-startup-rom.nes" };

    /* Media admission precedes session/UI construction. A missing ROM must
     * unwind the machine and driver without starting the cooked session. */
    lib_test_assert(app_nes_product_composition_run(&config, &product) == 1);
    lib_test_assert(app_nes_product_composition_run(0, &product) == 1);
    return 0;
}
