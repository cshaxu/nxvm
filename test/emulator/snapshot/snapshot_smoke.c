#include "lib/types/test_interface.h"
#include "emulator/machine/machine_interface.h"

#include "../machine/input_probe_interface.h"

#include "../../lib/storage/close_probe_interface.h"
#include "emulator/snapshot/snapshot.c"

static lib_status emulator_snapshot_test_result;

static lib_status emulator_snapshot_test_read(void *context,
    const emulator_machine_state_writer *writer)
{
    (void)context;
    const lib_u8 value = 42u;
    lib_test_assert(writer->write(writer->context, LIB_NULL, 0u) == LIB_STATUS_OK);
    if (emulator_snapshot_test_result == LIB_STATUS_UNSUPPORTED) return emulator_snapshot_test_result;
    lib_test_assert(writer->write(writer->context, &value, 1u) == LIB_STATUS_OK);
    return emulator_snapshot_test_result;
}

static lib_status emulator_snapshot_test_write(void *context,
    const emulator_machine_state_reader *reader)
{
    (void)context;
    lib_u8 value;
    lib_test_assert(reader->read(reader->context, &value, 1u) == LIB_STATUS_OK);
    lib_test_assert(value == 42u);
    return emulator_snapshot_test_result;
}

static lib_bool emulator_snapshot_test_ready(void *context, lib_status *status)
{
    (void)context;
    *status = LIB_STATUS_OK;
    return LIB_TRUE;
}

int main(void)
{
    const char *path = "state.bin";
    lib_u8 bytes[1];
    lib_storage_test_attach(path, bytes, sizeof(bytes));
    const emulator_machine_driver driver = { .begin_state_read = emulator_snapshot_test_read,
        .take_state_read_result = emulator_snapshot_test_ready, .write_state = emulator_snapshot_test_write };
    emulator_machine *machine = emulator_machine_test_stopped(driver);
    emulator_machine_test_reset_paused(machine);
    lib_test_assert(emulator_snapshot_save(machine, path) == LIB_STATUS_OK);
    emulator_snapshot_test_result = LIB_STATUS_UNSUPPORTED;
    lib_test_assert(emulator_snapshot_save(machine, path) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(lib_storage_test_closes == 1u);

    emulator_snapshot_test_result = LIB_STATUS_OK;
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    machine = emulator_machine_test_stopped(driver);
    lib_test_assert(emulator_snapshot_load(machine, path) == LIB_STATUS_OK);
    lib_storage_test_close_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_snapshot_save(machine, path) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    machine = emulator_machine_test_stopped(driver);
    lib_test_assert(emulator_snapshot_load(machine, path) == LIB_STATUS_IO_ERROR);
    emulator_snapshot_test_result = LIB_STATUS_LIMIT_EXCEEDED;
    lib_test_assert(emulator_snapshot_save(machine, path) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    machine = emulator_machine_test_stopped(driver);
    lib_test_assert(emulator_snapshot_load(machine, path) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(lib_storage_test_closes == 6u);
    lib_storage_test_reader_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_snapshot_load(machine, path) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_storage_test_closes == 6u);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    return 0;
}
