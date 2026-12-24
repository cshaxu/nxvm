#include "lib/types/file_interface.h"
#include "lib/types/test_interface.h"
#include "lib/storage/file_interface.h"
#include "emulator/machine/machine_interface.h"

struct emulator_machine { lib_status result; };
static lib_status emulator_snapshot_test_close_status;
static lib_u32 emulator_snapshot_test_closes;

static lib_status emulator_snapshot_test_close_writer(lib_storage_file_writer **writer)
{
    if (*writer == LIB_NULL) return LIB_STATUS_OK;
    ++emulator_snapshot_test_closes;
    lib_test_assert(lib_storage_file_writer_close(writer) == LIB_STATUS_OK);
    return emulator_snapshot_test_close_status;
}

static lib_status emulator_snapshot_test_close_reader(lib_storage_file_reader **reader)
{
    ++emulator_snapshot_test_closes;
    lib_test_assert(lib_storage_file_reader_close(reader) == LIB_STATUS_OK);
    return emulator_snapshot_test_close_status;
}

#define lib_storage_file_writer_close emulator_snapshot_test_close_writer
#define lib_storage_file_reader_close emulator_snapshot_test_close_reader
#include "emulator/snapshot/snapshot.c"

lib_status emulator_machine_read_state(emulator_machine *machine,
    const emulator_machine_state_writer *writer)
{
    const lib_u8 value = 42u;
    lib_test_assert(writer->write(writer->context, LIB_NULL, 0u) == LIB_STATUS_OK);
    if (machine->result == LIB_STATUS_UNSUPPORTED) return machine->result;
    lib_test_assert(writer->write(writer->context, &value, 1u) == LIB_STATUS_OK);
    return machine->result;
}

lib_status emulator_machine_write_state(emulator_machine *machine,
    const emulator_machine_state_reader *reader)
{
    lib_u8 value;
    lib_test_assert(reader->read(reader->context, &value, 1u) == LIB_STATUS_OK);
    lib_test_assert(value == 42u);
    return machine->result;
}

int main(void)
{
    const char *path = "state.bin";
    emulator_machine machine = { LIB_STATUS_OK };
    lib_test_assert(emulator_snapshot_save(&machine, path) == LIB_STATUS_OK);
    machine.result = LIB_STATUS_UNSUPPORTED;
    lib_test_assert(emulator_snapshot_save(&machine, path) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(emulator_snapshot_test_closes == 1u);

    machine.result = LIB_STATUS_OK;
    lib_test_assert(emulator_snapshot_load(&machine, path) == LIB_STATUS_OK);
    emulator_snapshot_test_close_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_snapshot_save(&machine, path) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_snapshot_load(&machine, path) == LIB_STATUS_IO_ERROR);
    machine.result = LIB_STATUS_LIMIT_EXCEEDED;
    lib_test_assert(emulator_snapshot_save(&machine, path) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(emulator_snapshot_load(&machine, path) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(emulator_snapshot_test_closes == 6u);
    lib_test_assert(lib_c_remove(path) == 0);
    lib_test_assert(emulator_snapshot_load(&machine, path) != LIB_STATUS_OK);
    return 0;
}
