#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "product/command_interface.h"
#include "emulator/machine/machine_interface.h"
#include "machine/driver_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/storage/file_interface.h"

#define APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH "mynes-app-debug-commands-fixture.nes"

static lib_i32 app_mynes_test_integration_command_output_compare(const char *actual, const char *expected)
{
    lib_size length = lib_text_length(expected);

    while (length != 0u && (expected[length - 1u] == '\r' || expected[length - 1u] == '\n'))
        --length;
    return lib_memory_compare(actual, expected, length) != 0 || actual[length] != '\0';
}

static lib_i32 app_mynes_test_integration_command_normal_output_compare(const char *actual, const char *expected)
{
    return lib_text_compare(actual, expected);
}

#undef lib_text_compare
#define lib_text_compare app_mynes_test_integration_command_output_compare

static void app_mynes_test_integration_make_fixture(lib_u8 *bytes)
{
    static const lib_u8 program[] = { 0xa9u, 0x2au, 0xeau, 0x4cu, 0x02u, 0x80u };
    lib_memory_set(bytes, 0, 16u + 16384u);
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u;
    lib_memory_copy(bytes + 16u, program, sizeof(program));
    bytes[16u + 0x3ffcu] = 0x00u;
    bytes[16u + 0x3ffdu] = 0x80u;
}

static void app_mynes_test_integration_write_fixture(const lib_u8 *bytes, lib_size size)
{
    lib_storage_file_writer *writer = 0;
    lib_test_assert(lib_storage_file_writer_open(APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, bytes, size) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void app_mynes_test_integration_wait_for_paused(emulator_machine *machine)
{
    lib_u32 attempt;
    for (attempt = 0u; attempt < 1000u; ++attempt) {
        if (emulator_machine_state_get(machine) == EMULATOR_MACHINE_PAUSED) return;
        lib_base_sync_sleep_milliseconds(1u);
    }
    lib_test_assert(0 && "machine did not pause");
}

static void app_mynes_test_integration_submit(app_mynes_product_command_context *context, const char *line,
    emulator_session_command_result *result)
{
    app_mynes_product_command_submit_line(context, EMULATOR_SESSION_MACHINE_PAUSED, line, result);
    lib_test_assert(result->arm_prompt && !result->exit_requested);
}

int main(void)
{
    lib_u8 fixture[16u + 16384u];
    app_mynes_machine_driver *driver = 0;
    emulator_machine *machine = 0;
    emulator_machine_driver emulator_driver;
    app_mynes_product_command_context command;
    emulator_session_command_result result;

    app_mynes_test_integration_make_fixture(fixture);
    app_mynes_test_integration_write_fixture(fixture, sizeof(fixture));
    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_make_driver(driver, &emulator_driver) == LIB_STATUS_OK);
    kvm_base_publisher publisher;
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&emulator_driver, kvm_base_publisher_output(&publisher), &machine) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_set_removable_media(machine, APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH,
        LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(emulator_machine_reset(machine));
    app_mynes_test_integration_wait_for_paused(machine);
    app_mynes_product_command_initialize(&command, machine, LIB_TRUE);

    app_mynes_test_integration_submit(&command, "debug", &result);
    lib_test_assert(result.prompt[0] == '-' && result.prompt[1] == '\0');
    app_mynes_test_integration_submit(&command, "r", &result);
    lib_test_assert(lib_text_compare(result.text, "A=00 X=00 Y=00 S=FD P=24 PC=8000 cycles=7 instructions=0\n") == 0);
    app_mynes_test_integration_submit(&command, "e $10 $55 170", &result);
    lib_test_assert(lib_text_compare(result.text, "Memory updated.\n") == 0);
    app_mynes_test_integration_submit(&command, "d 16 2", &result);
    lib_test_assert(lib_text_compare(result.text, "0010: 55 AA\n") == 0);
    app_mynes_test_integration_submit(&command, "set mem.count 2", &result);
    lib_test_assert(lib_text_compare(result.text, "Unknown debug command; enter debug help.\n") == 0);
    app_mynes_test_integration_submit(&command, "d 16 2", &result);
    lib_test_assert(lib_text_compare(result.text, "0010: 55 AA\n") == 0);
    app_mynes_test_integration_submit(&command, "set disasm.count 3", &result);
    lib_test_assert(lib_text_compare(result.text, "Unknown debug command; enter debug help.\n") == 0);
    app_mynes_test_integration_submit(&command, "u $8000 3", &result);
    lib_test_assert(lib_text_compare(result.text,
        "8000: A9 2A    LDA #$2A\n"
        "8002: EA       NOP\n"
        "8003: 4C 02 80 JMP $8002\n") == 0);
    app_mynes_test_integration_submit(&command, "t", &result);
    lib_test_assert(lib_text_compare(result.text, "Stepped 1 instruction(s), 2 cycle(s); PC=8002.\n") == 0);
    app_mynes_test_integration_submit(&command, "b $8002", &result);
    lib_test_assert(lib_text_compare(result.text, "Set breakpoint 8002.\n") == 0);
    app_mynes_test_integration_submit(&command, "bl", &result);
    lib_test_assert(lib_text_compare(result.text, "Breakpoints: 8002\n") == 0);
    app_mynes_test_integration_submit(&command, "bc 32770", &result);
    lib_test_assert(lib_text_compare(result.text, "Removed breakpoint 8002.\n") == 0);
    app_mynes_test_integration_submit(&command, "z", &result);
    lib_test_assert(lib_text_compare(result.text, "Soft reset complete; machine paused.\n") == 0);
    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_RUNNING, "q", &result);
    app_mynes_product_command_submit_line(&command, EMULATOR_SESSION_MACHINE_RUNNING, "debug", &result);
    lib_test_assert(app_mynes_test_integration_command_normal_output_compare(result.text,
        "Pause with a cartridge before debugging.\r\n") == 0);

    lib_test_assert(emulator_machine_shutdown(machine) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
