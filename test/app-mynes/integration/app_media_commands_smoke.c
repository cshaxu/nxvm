#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "product/command_interface.h"
#include "emulator/machine/machine_interface.h"
#include "emulator/session/session_interface.h"
#include "machine/driver_interface.h"
#include "lib/storage/file_interface.h"

#define APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH "mynes-app-media-fixture.nes"

static void app_mynes_test_integration_write_fixture(void)
{
    lib_u8 bytes[16u + 16384u];
    lib_storage_file_writer *writer = LIB_NULL;

    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u;
    bytes[16u] = 0xeau;
    bytes[16u + 0x3ffcu] = 0u; bytes[16u + 0x3ffdu] = 0x80u;
    lib_test_assert(lib_storage_file_writer_open(APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, bytes, sizeof(bytes)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

int main(void)
{
    app_mynes_machine_driver *driver = LIB_NULL;
    emulator_machine *machine = LIB_NULL;
    emulator_machine_driver emulator_driver;
    app_mynes_product_command_context command;
    emulator_session_command_result result;

    app_mynes_test_integration_write_fixture();
    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_make_driver(driver, &emulator_driver) == LIB_STATUS_OK);
    kvm_base_publisher publisher;
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&emulator_driver, kvm_base_publisher_output(&publisher), &machine) == LIB_STATUS_OK);
    app_mynes_product_command_initialize(&command, machine, LIB_FALSE);

    command.speed_context = driver;
    command.get_turbo = app_mynes_machine_driver_get_turbo;
    command.set_turbo = app_mynes_machine_driver_set_turbo;
    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_STOPPED, "speed", &result);
    lib_test_assert(lib_text_compare(result.text, "Speed: standard\r\n") == 0);
    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_STOPPED, "speed turbo", &result);
    lib_test_assert(lib_text_compare(result.text, "Speed: turbo\r\n") == 0);
    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_RUNNING, "speed standard", &result);
    lib_test_assert(lib_text_compare(result.text, "Cannot change speed while session is running.\r\n") == 0);
    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_RUNNING, "speed", &result);
    lib_test_assert(lib_text_compare(result.text, "Speed: turbo\r\n") == 0);
    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_PAUSED, "speed standard", &result);
    lib_test_assert(!app_mynes_machine_driver_get_turbo(driver) && result.arm_prompt);

    /* Exercise the App's first public INIT to STOPPED notification. */
    {
        lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_STOPPED);
        app_mynes_product_command_note_runtime(&command, EMULATOR_SESSION_MACHINE_INIT,
            EMULATOR_SESSION_MACHINE_STOPPED, &result);
        app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_STOPPED,
            "start", &result);
        lib_test_assert(lib_text_compare(result.text,
            "Insert a cartridge before starting.\r\n") == 0);
        app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_STOPPED,
            "rom insert mynes-app-media-fixture.nes", &result);
        lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_RESET);
        lib_test_assert(command.cartridge_present);
        app_mynes_product_command_note_runtime(&command, EMULATOR_SESSION_MACHINE_STOPPED,
            EMULATOR_SESSION_MACHINE_STOPPED, &result);
        lib_test_assert(emulator_machine_set_removable_media(machine, LIB_NULL,
            LIB_STORAGE_MEDIUM_READONLY));
        app_mynes_product_command_initialize(&command, machine, LIB_FALSE);
    }

    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_STOPPED,
        "rom insert mynes-app-media-fixture.nes", &result);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_RESET && !result.arm_prompt &&
        app_mynes_machine_driver_has_cartridge(driver));
    app_mynes_product_command_note_runtime(&command, EMULATOR_SESSION_MACHINE_STOPPED,
        EMULATOR_SESSION_MACHINE_RESET_COMPLETED, &result);
    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_STOPPED,
        "rom insert mynes-missing-media-fixture.nes", &result);
    lib_test_assert(lib_text_compare(result.text, "Cartridge insertion failed.\r\n") == 0 &&
        result.request == EMULATOR_SESSION_REQUEST_NONE && app_mynes_machine_driver_has_cartridge(driver));
    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_RUNNING,
        "rom eject", &result);
    lib_test_assert(lib_text_compare(result.text, "Stop or pause before ejecting the cartridge.\r\n") == 0 &&
        app_mynes_machine_driver_has_cartridge(driver));
    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_PAUSED, "rom eject", &result);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_STOP && !result.arm_prompt &&
        !app_mynes_machine_driver_has_cartridge(driver));
    lib_test_assert(emulator_machine_shutdown(machine) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
