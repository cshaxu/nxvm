#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "../machine/rom_fixture_interface.h"
#include "lib/storage/file_interface.h"

#define APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH "mynes-controller-rom-fixture.nes"

static void app_mynes_test_integration_write_fixture(void)
{
    lib_u8 bytes[16u + 16384u];
    lib_storage_file_writer *writer = LIB_NULL;
    /* Latch pad one, read A through Start from $4016 into $0000..$0003,
     * then loop.  This exercises the production serial order, rather than
     * only the first A bit. */
    static const lib_u8 program[] = {
        0xa9u, 1u, 0x8du, 0x16u, 0x40u, 0xa9u, 0u, 0x8du, 0x16u, 0x40u,
        0xadu, 0x16u, 0x40u, 0x8du, 0u, 0u,
        0xadu, 0x16u, 0x40u, 0x8du, 1u, 0u,
        0xadu, 0x16u, 0x40u, 0x8du, 2u, 0u,
        0xadu, 0x16u, 0x40u, 0x8du, 3u, 0u,
        0x4cu, 0u, 0x80u
    };

    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u;
    lib_memory_copy(bytes + 16u, program, sizeof(program));
    bytes[16u + 0x3ffcu] = 0u; bytes[16u + 0x3ffdu] = 0x80u;
    lib_test_assert(lib_storage_file_writer_open(APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, bytes, sizeof(bytes)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

int main(void)
{
    app_mynes_machine_driver *driver = LIB_NULL;
    kvm_types_input_event input = { .type = KVM_TYPES_EVENT_KEY, .origin.identity = 1u };
    lib_u32 index;
    lib_u8 button;

    app_mynes_test_integration_write_fixture();
    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_set_media(driver, APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_MEDIUM_READONLY));
    input.data.key.key = 'K'; input.data.key.pressed = 1u;
    app_mynes_machine_driver_deliver_input(driver, &input);
    for (index = 0u; index < 16u; ++index) lib_test_assert(app_mynes_machine_driver_run(driver));
    lib_test_assert(app_mynes_core_machine_peek(app_mynes_test_machine_driver_core(driver), 0u, 1u, &button) == LIB_STATUS_OK);
    lib_test_assert((button & 1u) == 1u);
    input.data.key.pressed = 0u;
    app_mynes_machine_driver_deliver_input(driver, &input);
    for (index = 0u; index < 16u; ++index) lib_test_assert(app_mynes_machine_driver_run(driver));
    lib_test_assert(app_mynes_core_machine_peek(app_mynes_test_machine_driver_core(driver), 0u, 1u, &button) == LIB_STATUS_OK);
    lib_test_assert((button & 1u) == 0u);
    input.data.key.key = LIB_KEY_ENTER; input.data.key.pressed = 1u;
    app_mynes_machine_driver_deliver_input(driver, &input);
    for (index = 0u; index < 16u; ++index) lib_test_assert(app_mynes_machine_driver_run(driver));
    lib_test_assert(app_mynes_core_machine_peek(app_mynes_test_machine_driver_core(driver), 3u, 1u, &button) == LIB_STATUS_OK);
    lib_test_assert((button & 1u) == 1u);
    input.data.key.pressed = 0u;
    app_mynes_machine_driver_deliver_input(driver, &input);
    for (index = 0u; index < 16u; ++index) lib_test_assert(app_mynes_machine_driver_run(driver));
    lib_test_assert(app_mynes_core_machine_peek(app_mynes_test_machine_driver_core(driver), 3u, 1u, &button) == LIB_STATUS_OK);
    lib_test_assert((button & 1u) == 0u);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
