#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "emulator/machine/machine_interface.h"
#include "machine/driver_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/storage/file_interface.h"

#define APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH "mynes-debug-workflow-fixture.nes"

static void app_mynes_test_integration_write_u16(lib_u8 *bytes, lib_u16 value)
{
    bytes[0] = (lib_u8)value;
    bytes[1] = (lib_u8)(value >> 8u);
}

static void app_mynes_test_integration_write_u32(lib_u8 *bytes, lib_u32 value)
{
    bytes[0] = (lib_u8)value;
    bytes[1] = (lib_u8)(value >> 8u);
    bytes[2] = (lib_u8)(value >> 16u);
    bytes[3] = (lib_u8)(value >> 24u);
}

static lib_u16 app_mynes_test_integration_read_u16(const lib_u8 *bytes)
{
    return (lib_u16)bytes[0] | ((lib_u16)bytes[1] << 8u);
}

static lib_u32 app_mynes_test_integration_read_u32(const lib_u8 *bytes)
{
    return (lib_u32)bytes[0] | ((lib_u32)bytes[1] << 8u) |
        ((lib_u32)bytes[2] << 16u) | ((lib_u32)bytes[3] << 24u);
}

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

static lib_size app_mynes_test_integration_execute(emulator_machine *machine, const lib_u8 *request,
    lib_size request_size, lib_u8 *response, lib_size response_capacity)
{
    emulator_machine_debug_lease lease;
    lib_size response_size = 0u;
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request,
        request_size, response, response_capacity, &response_size) == LIB_STATUS_OK);
    return response_size;
}

static void app_mynes_test_integration_header(lib_u8 *request, lib_u16 operation, lib_u32 payload_size)
{
    app_mynes_test_integration_write_u16(request, 1u);
    app_mynes_test_integration_write_u16(request + 2u, operation);
    app_mynes_test_integration_write_u32(request + 4u, payload_size);
}

static void app_mynes_test_integration_wait_for_instruction_count(emulator_machine *machine, lib_u64 expected)
{
    lib_u8 request[8] = { 0 };
    lib_u8 response[64];
    lib_u32 attempt;
    app_mynes_test_integration_header(request, 1u, 0u);
    for (attempt = 0u; attempt < 1000u; ++attempt) {
        /* Resume closes debug admission before the executor publishes RUNNING.
         * A fast breakpoint can also arrive before we observe RUNNING. */
        emulator_machine_debug_lease lease;
        lib_status status = emulator_machine_debug_acquire(machine, &lease);
        if (status != LIB_STATUS_INVALID_STATE) {
            lib_size size = 0u;
            lib_test_assert(status == LIB_STATUS_OK);
            lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request,
                sizeof(request), response, sizeof(response), &size) == LIB_STATUS_OK);
            if (size == 52u &&
                ((lib_u64)app_mynes_test_integration_read_u32(response + 28u) |
                ((lib_u64)app_mynes_test_integration_read_u32(response + 32u) << 32u)) == expected)
                return;
        }
        lib_base_sync_sleep_milliseconds(1u);
    }
    lib_test_assert(0 && "machine did not stop at expected instruction count");
}

int main(void)
{
    lib_u8 fixture[16u + 16384u];
    lib_u8 request[128] = { 0 };
    lib_u8 response[1536];
    app_mynes_machine_driver *driver = 0;
    emulator_machine *machine = 0;
    emulator_machine_driver emulator_driver;
    emulator_machine_debug_lease lease;
    lib_size response_size = 0u;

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

    app_mynes_test_integration_header(request, 1u, 0u);
    lib_test_assert(app_mynes_test_integration_execute(machine, request, 8u, response, sizeof(response)) == 52u);
    lib_test_assert(app_mynes_test_integration_read_u16(response) == 1u && app_mynes_test_integration_read_u16(response + 2u) == 1u);
    lib_test_assert(app_mynes_test_integration_read_u16(response + 18u) == 0x8000u);

    app_mynes_test_integration_header(request, 3u, 6u);
    app_mynes_test_integration_write_u16(request + 8u, 0x0010u); app_mynes_test_integration_write_u16(request + 10u, 2u);
    request[12] = 0x55u; request[13] = 0xaau;
    lib_test_assert(app_mynes_test_integration_execute(machine, request, 14u, response, sizeof(response)) == 12u);

    app_mynes_test_integration_header(request, 2u, 4u);
    app_mynes_test_integration_write_u16(request + 8u, 0x0010u); app_mynes_test_integration_write_u16(request + 10u, 2u);
    lib_test_assert(app_mynes_test_integration_execute(machine, request, 12u, response, sizeof(response)) == 18u);
    lib_test_assert(app_mynes_test_integration_read_u16(response + 12u) == 2u && response[16] == 0x55u && response[17] == 0xaau);

    app_mynes_test_integration_header(request, 4u, 4u); app_mynes_test_integration_write_u32(request + 8u, 1u);
    lib_test_assert(app_mynes_test_integration_execute(machine, request, 12u, response, sizeof(response)) == 60u);
    lib_test_assert(response[8] == 1u && response[12] == 1u && response[20] == 0x2au);

    app_mynes_test_integration_header(request, 5u, 4u);
    app_mynes_test_integration_write_u16(request + 8u, 0x8002u); app_mynes_test_integration_write_u16(request + 10u, 1u);
    lib_test_assert(app_mynes_test_integration_execute(machine, request, 12u, response, sizeof(response)) == 12u);
    app_mynes_test_integration_header(request, 6u, 0u);
    lib_test_assert(app_mynes_test_integration_execute(machine, request, 8u, response, sizeof(response)) == 18u);
    lib_test_assert(app_mynes_test_integration_read_u16(response + 12u) == 1u && app_mynes_test_integration_read_u16(response + 16u) == 0x8002u);

    lib_test_assert(emulator_machine_resume(machine));
    app_mynes_test_integration_wait_for_instruction_count(machine, 1u);
    app_mynes_test_integration_header(request, 1u, 0u);
    (void)app_mynes_test_integration_execute(machine, request, 8u, response, sizeof(response));
    lib_test_assert(app_mynes_test_integration_read_u16(response + 18u) == 0x8002u);
    lib_test_assert(emulator_machine_resume(machine));
    app_mynes_test_integration_wait_for_instruction_count(machine, 3u);
    (void)app_mynes_test_integration_execute(machine, request, 8u, response, sizeof(response));
    lib_test_assert(app_mynes_test_integration_read_u16(response + 18u) == 0x8002u);

    app_mynes_test_integration_header(request, 7u, 0u);
    lib_test_assert(app_mynes_test_integration_execute(machine, request, 8u, response, sizeof(response)) == 52u);
    lib_test_assert(app_mynes_test_integration_read_u16(response + 18u) == 0x8000u);
    app_mynes_test_integration_header(request, 2u, 4u);
    app_mynes_test_integration_write_u16(request + 8u, 0x0010u); app_mynes_test_integration_write_u16(request + 10u, 2u);
    (void)app_mynes_test_integration_execute(machine, request, 12u, response, sizeof(response));
    lib_test_assert(response[16] == 0x55u && response[17] == 0xaau);

    app_mynes_test_integration_header(request, 3u, 5u);
    app_mynes_test_integration_write_u16(request + 8u, 0x8000u); app_mynes_test_integration_write_u16(request + 10u, 1u); request[12] = 0u;
    lib_memory_set(response, 0x5au, sizeof(response));
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request, 13u,
        response, sizeof(response), &response_size) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(response_size == 0u && response[0] == 0x5au);

    app_mynes_test_integration_header(request, 8u, 8u);
    lib_memory_set(request + 8u, 0, 8u);
    request[8u] = 1u;
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request, 16u,
        response, sizeof(response), &response_size) == LIB_STATUS_OK);
    lib_test_assert(response_size == 12u && app_mynes_test_integration_read_u16(response + 2u) == 8u);
    request[8u] = 2u;
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request, 16u,
        response, sizeof(response), &response_size) == LIB_STATUS_INVALID_ARGUMENT);

    app_mynes_test_integration_header(request, 9u, 12u);
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request, 20u,
        response, sizeof(response), &response_size) == LIB_STATUS_UNSUPPORTED);
    lib_memory_set(response, 0x5au, sizeof(response));
    app_mynes_test_integration_header(request, 1u, 0u); request[0] = 2u;
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request, 8u,
        response, sizeof(response), &response_size) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(response_size == 0u && response[0] == 0x5au);
    app_mynes_test_integration_header(request, 1u, 1u); request[8] = 0u;
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request, 9u,
        response, sizeof(response), &response_size) == LIB_STATUS_INVALID_ARGUMENT);
    app_mynes_test_integration_header(request, 1u, 0u);
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request, 8u,
        response, 51u, &response_size) == LIB_STATUS_INVALID_ARGUMENT);

    {
        lib_u16 address;
        for (address = 0x8100u; address < 0x810fu; ++address) {
            app_mynes_test_integration_header(request, 5u, 4u);
            app_mynes_test_integration_write_u16(request + 8u, address); app_mynes_test_integration_write_u16(request + 10u, 1u);
            (void)app_mynes_test_integration_execute(machine, request, 12u, response, sizeof(response));
        }
        app_mynes_test_integration_header(request, 5u, 4u);
        app_mynes_test_integration_write_u16(request + 8u, 0x8110u); app_mynes_test_integration_write_u16(request + 10u, 1u);
        lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
        lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request, 12u,
            response, sizeof(response), &response_size) == LIB_STATUS_LIMIT_EXCEEDED);
    }
    app_mynes_test_integration_header(request, 1u, 0u);
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_reset(machine));
    app_mynes_test_integration_wait_for_paused(machine);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request, 8u,
        response, sizeof(response), &response_size) == LIB_STATUS_INVALID_STATE);

    lib_test_assert(emulator_machine_shutdown(machine) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
