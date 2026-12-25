#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "emulator/machine/machine_interface.h"
#include "machine/debug_interface.h"
#include "machine/driver_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/storage/file_interface.h"

typedef struct app_mynes_test_integration_snapshot_bytes {
    lib_u8 bytes[262144];
    lib_size size, cursor;
} app_mynes_test_integration_snapshot_bytes;

static lib_status app_mynes_test_integration_put(void *opaque, const lib_u8 *bytes, lib_size count)
{
    app_mynes_test_integration_snapshot_bytes *snapshot = opaque;
    if (count > sizeof(snapshot->bytes) - snapshot->size) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(snapshot->bytes + snapshot->size, bytes, count);
    snapshot->size += count;
    return LIB_STATUS_OK;
}

static lib_status app_mynes_test_integration_get(void *opaque, lib_u8 *bytes, lib_size count)
{
    app_mynes_test_integration_snapshot_bytes *snapshot = opaque;
    if (count > snapshot->size - snapshot->cursor) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(bytes, snapshot->bytes + snapshot->cursor, count);
    snapshot->cursor += count;
    return LIB_STATUS_OK;
}

static void app_mynes_test_integration_wait_state(emulator_machine *machine, emulator_machine_state state)
{
    for (lib_u32 i = 0u; i < 1000u; ++i) {
        if (emulator_machine_state_get(machine) == state) return;
        lib_base_sync_sleep_milliseconds(1u);
    }
    lib_test_assert(0 && "lifecycle did not complete");
}

static void app_mynes_test_integration_fixture(void)
{
    /* Continuously sample controller A; change the backdrop once per vblank. */
    static const lib_u8 program[] = {
        0xa9,1, 0x8d,0x16,0x40, 0xa9,0, 0x8d,0x16,0x40,
        0xad,0x16,0x40, 0x29,1, 0x85,0,
        0x2c,0x02,0x20, 0x10,0xea, 0xe6,1,
        0xa9,0x3f, 0x8d,6,0x20, 0xa9,0, 0x8d,6,0x20,
        0xa5,1, 0x29,0x3f, 0x8d,7,0x20, 0x4c,0,0x80
    };
    lib_u8 bytes[16400] = {0};
    lib_storage_file_writer *writer = LIB_NULL;
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1a;
    bytes[4] = 1;
    lib_memory_copy(bytes + 16u, program, sizeof(program));
    bytes[16397] = 0x80;
    lib_test_assert(lib_storage_file_writer_open("mynes-snapshot.nes",
        LIB_STORAGE_FILE_WRITER_TRUNCATE, &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, bytes, sizeof(bytes)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static void app_mynes_test_integration_debug(emulator_machine *machine, const lib_u8 *request,
    lib_size request_size, lib_u8 *response, lib_size expected_size)
{
    emulator_machine_debug_lease lease;
    lib_size size = 0u;
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease, request,
        request_size, response, expected_size, &size) == LIB_STATUS_OK);
    lib_test_assert(size == expected_size);
}

static lib_u64 app_mynes_test_integration_cycles(emulator_machine *machine)
{
    lib_u8 request[8] = {APP_MYNES_MACHINE_DEBUG_VERSION, 0, APP_MYNES_MACHINE_DEBUG_OBSERVE};
    lib_u8 response[52];
    lib_u64 value = 0u;
    app_mynes_test_integration_debug(machine, request, sizeof(request), response, sizeof(response));
    for (lib_u32 i = 0u; i < 8u; ++i) value |= (lib_u64)response[20u + i] << (8u * i);
    return value;
}

/* Compare the publication counter across stop and restore generations. */
static lib_u32 app_mynes_test_integration_publication_count(kvm_base_publisher *output)
{
    lib_u32 count;
    lib_base_sync_mutex_lock(output->frame_lock);
    count = output->published_frame_sequence;
    lib_base_sync_mutex_unlock(output->frame_lock);
    return count;
}

static void app_mynes_test_integration_run_and_check(emulator_machine *machine, kvm_base_publisher *output, lib_bool pressed)
{
    lib_u64 before = app_mynes_test_integration_cycles(machine);
    lib_u32 sequence;
    kvm_types_input_event event = {0};
    lib_u8 request[12] = {APP_MYNES_MACHINE_DEBUG_VERSION, 0, APP_MYNES_MACHINE_DEBUG_PEEK, 0, 4, 0, 0, 0, 0, 0, 1};
    lib_u8 response[17];
    lib_test_assert(emulator_machine_resume(machine));
    app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_RUNNING);
    event.type = KVM_TYPES_EVENT_KEY;
    event.origin.identity = 1u;
    event.data.key.key = 'K';
    event.data.key.pressed = pressed;
    lib_test_assert(emulator_machine_enqueue_input(machine, &event) == LIB_STATUS_OK);
    sequence = app_mynes_test_integration_publication_count(output);
    for (lib_u32 i = 0u; i < 1000u; ++i) {
        if (app_mynes_test_integration_publication_count(output) - sequence >= 2u) break;
        lib_base_sync_sleep_milliseconds(1u);
    }
    lib_test_assert(emulator_machine_pause(machine));
    app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_PAUSED);
    lib_test_assert(app_mynes_test_integration_cycles(machine) > before && "Running must actually advance guest cycles");
    lib_test_assert(app_mynes_test_integration_publication_count(output) - sequence >= 2u);
    app_mynes_test_integration_debug(machine, request, sizeof(request), response, sizeof(response));
    lib_test_assert(response[16] == (pressed ? 1u : 0u));
}

int main(void)
{
    app_mynes_test_integration_fixture();
    for (lib_u32 text = 0u; text < 2u; ++text) {
        app_mynes_machine_driver *driver = LIB_NULL;
        emulator_machine *machine = LIB_NULL;
        emulator_machine_driver binding;
        app_mynes_test_integration_snapshot_bytes snapshot = {0};
        lib_u64 saved;
        lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options){.text_output = text != 0u}) == LIB_STATUS_OK);
        lib_test_assert(app_mynes_machine_driver_make_driver(driver, &binding) == LIB_STATUS_OK);
        kvm_base_publisher publisher;
        lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
        lib_test_assert(emulator_machine_create(&binding, kvm_base_publisher_output(&publisher), &machine) == LIB_STATUS_OK);
        lib_test_assert(emulator_machine_set_removable_media(machine, "mynes-snapshot.nes", LIB_STORAGE_MEDIUM_READONLY));
        lib_test_assert(emulator_machine_reset(machine));
        app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_PAUSED);
        app_mynes_test_integration_run_and_check(machine, &publisher, LIB_TRUE);
        lib_test_assert(emulator_machine_read_state(machine, &(emulator_machine_state_writer){app_mynes_test_integration_put, &snapshot}) == LIB_STATUS_OK);
        app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_PAUSED);
        app_mynes_test_integration_run_and_check(machine, &publisher, LIB_FALSE);
        saved = app_mynes_test_integration_cycles(machine);
        snapshot.size = 0u;
        lib_test_assert(emulator_machine_read_state(machine, &(emulator_machine_state_writer){app_mynes_test_integration_put, &snapshot}) == LIB_STATUS_OK);
        app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_PAUSED);
        /* Restore the same completed frame: the old publication cache must
         * not suppress the first image of the new run generation. */
        {
            lib_u32 sequence = app_mynes_test_integration_publication_count(&publisher);
            lib_test_assert(emulator_machine_stop(machine));
            app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_STOPPED);
            snapshot.cursor = 0u;
            lib_test_assert(emulator_machine_write_state(machine, &(emulator_machine_state_reader){app_mynes_test_integration_get, &snapshot}) == LIB_STATUS_OK);
            app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_PAUSED);
            lib_test_assert(app_mynes_test_integration_cycles(machine) == saved);
            lib_test_assert(app_mynes_test_integration_publication_count(&publisher) != sequence);
        }
        app_mynes_test_integration_run_and_check(machine, &publisher, LIB_FALSE);
        for (lib_u32 repeat = 0u; repeat < 2u; ++repeat) {
            lib_test_assert(emulator_machine_stop(machine));
            app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_STOPPED);
            snapshot.cursor = 0u;
            lib_test_assert(emulator_machine_write_state(machine, &(emulator_machine_state_reader){app_mynes_test_integration_get, &snapshot}) == LIB_STATUS_OK);
            app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_PAUSED);
            lib_test_assert(app_mynes_test_integration_cycles(machine) == saved);
            app_mynes_test_integration_run_and_check(machine, &publisher, repeat == 0u);
        }
        lib_test_assert(emulator_machine_stop(machine));
        app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_STOPPED);
        snapshot.bytes[0] = 'X'; snapshot.cursor = 0u;
        lib_test_assert(emulator_machine_write_state(machine, &(emulator_machine_state_reader){app_mynes_test_integration_get, &snapshot}) != LIB_STATUS_OK);
        lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_STOPPED);
        lib_test_assert(emulator_machine_reset(machine));
        app_mynes_test_integration_wait_state(machine, EMULATOR_MACHINE_PAUSED);
        app_mynes_test_integration_run_and_check(machine, &publisher, LIB_FALSE);
        lib_test_assert(emulator_machine_shutdown(machine) == LIB_STATUS_OK);
        lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
        kvm_base_publisher_dispose(&publisher);
        lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    }
    return 0;
}
