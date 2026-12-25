#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "emulator/machine/machine_interface.h"
#include "machine/driver_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/storage/file_interface.h"

#define APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH "mynes-lifecycle-fixture.nes"
#define APP_MYNES_TEST_INTEGRATION_REPLACEMENT_PATH "mynes-lifecycle-replacement.nes"

static void app_mynes_test_integration_note_state(void *context, emulator_machine_state state, lib_u32 generation)
{
    (void)generation;
    if (state == EMULATOR_MACHINE_RESET_COMPLETED)
        lib_test_assert(lib_base_sync_event_signal(context) == LIB_STATUS_OK);
}

static void app_mynes_test_integration_reset_and_wait(emulator_machine *machine, lib_base_sync_event *completed)
{
    lib_test_assert(lib_base_sync_event_reset(completed) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_reset(machine));
    lib_test_assert(lib_base_sync_event_wait(completed, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_PAUSED);
}

static void app_mynes_test_integration_make_fixture(lib_u8 *bytes)
{
    static const lib_u8 program[] = {
        0x78u, 0xa9u, 0x2au, 0x8du, 0x00u, 0x02u, 0xa2u, 0x00u,
        0xe8u, 0xe0u, 0x0au, 0xd0u, 0xfbu, 0x4cu, 0x0du, 0x80u
    };

    lib_memory_set(bytes, 0, 16u + 16384u);
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u;
    lib_memory_copy(bytes + 16u, program, sizeof(program));
    bytes[16u + 0x3ffcu] = 0x00u;
    bytes[16u + 0x3ffdu] = 0x80u;
}

static void app_mynes_test_integration_write_fixture(const char *path, const lib_u8 *bytes, lib_size size)
{
    lib_storage_file_writer *writer = 0;

    lib_test_assert(lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, bytes, size) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void app_mynes_test_integration_wait_for_state(emulator_machine *machine, emulator_machine_state expected)
{
    lib_u32 attempt;
    for (attempt = 0u; attempt < 1000u; ++attempt) {
        if (emulator_machine_state_get(machine) == expected) return;
        lib_base_sync_sleep_milliseconds(1u);
    }
    lib_test_assert(0 && "machine did not reach its expected lifecycle state");
}

static void app_mynes_test_integration_observe(emulator_machine *machine, lib_u8 *response)
{
    emulator_machine_debug_lease lease;
    static const lib_u8 request[8] = { 1u, 0u, 1u, 0u, 0u, 0u, 0u, 0u };
    lib_size response_size = 0u;

    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request,
        sizeof(request), response, 64u, &response_size) == LIB_STATUS_OK);
    lib_test_assert(response_size == 52u);
}

int main(void)
{
    lib_u8 fixture[16u + 16384u];
    lib_u8 replacement[16u + 16384u];
    lib_u8 invalid[16u + 16384u];
    lib_u8 response[64u];
    lib_u8 response_before_rejection[64u];
    app_mynes_machine_driver *driver = 0;
    emulator_machine *machine = 0;
    emulator_machine_driver emulator_driver;
    lib_base_sync_event *reset_completed = 0;
    lib_u32 repetition;

    app_mynes_test_integration_make_fixture(fixture);
    app_mynes_test_integration_make_fixture(replacement);
    replacement[16u + 0x0010u] = 0xeau;
    replacement[16u + 0x3ffcu] = 0x10u;
    lib_memory_set(invalid, 0, sizeof(invalid));
    app_mynes_test_integration_write_fixture(APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, fixture, sizeof(fixture));
    app_mynes_test_integration_write_fixture(APP_MYNES_TEST_INTEGRATION_REPLACEMENT_PATH, replacement, sizeof(replacement));
    app_mynes_test_integration_write_fixture("mynes-invalid-fixture.nes", invalid, sizeof(invalid));
    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_make_driver(driver, &emulator_driver) == LIB_STATUS_OK);
    kvm_base_publisher publisher;
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&emulator_driver, kvm_base_publisher_output(&publisher), &machine) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &reset_completed) == LIB_STATUS_OK);
    emulator_machine_set_state_sink(machine, app_mynes_test_integration_note_state, reset_completed);
    lib_test_assert(emulator_machine_set_removable_media(machine, APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH,
        LIB_STORAGE_MEDIUM_READONLY));
    app_mynes_test_integration_reset_and_wait(machine, reset_completed);
    app_mynes_test_integration_observe(machine, response);
    lib_test_assert(response[13] == 0u && response[18] == 0u && response[19] == 0x80u);
    for (repetition = 0u; repetition < 3u; ++repetition) {
        lib_test_assert(emulator_machine_resume(machine));
        app_mynes_test_integration_wait_for_state(machine, EMULATOR_MACHINE_RUNNING);
        lib_test_assert(emulator_machine_pause(machine));
        app_mynes_test_integration_wait_for_state(machine, EMULATOR_MACHINE_PAUSED);
        app_mynes_test_integration_observe(machine, response);
        lib_test_assert(response[46] == 0u);
    }
    app_mynes_test_integration_observe(machine, response);
    lib_test_assert(response[13] == 0x0au && response[18] == 0x0du && response[19] == 0x80u);
    lib_memory_copy(response_before_rejection, response, sizeof(response_before_rejection));
    lib_test_assert(!emulator_machine_set_removable_media(machine, "mynes-invalid-fixture.nes",
        LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(app_mynes_machine_driver_has_cartridge(driver));
    lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_PAUSED);
    app_mynes_test_integration_observe(machine, response);
    lib_test_assert(lib_memory_compare(response, response_before_rejection, 52u) == 0);
    lib_test_assert(emulator_machine_set_removable_media(machine, APP_MYNES_TEST_INTEGRATION_REPLACEMENT_PATH,
        LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(app_mynes_machine_driver_has_cartridge(driver));
    app_mynes_test_integration_observe(machine, response);
    lib_test_assert(response[18] == 0x10u && response[19] == 0x80u);
    app_mynes_test_integration_reset_and_wait(machine, reset_completed);
    app_mynes_test_integration_observe(machine, response);
    lib_test_assert(response[13] == 0u);
    lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_PAUSED);
    lib_base_sync_sleep_milliseconds(5u);
    lib_test_assert(emulator_machine_set_removable_media(machine, 0, LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(!app_mynes_machine_driver_has_cartridge(driver));
    lib_test_assert(emulator_machine_shutdown(machine) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_base_sync_event_destroy(reset_completed);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
