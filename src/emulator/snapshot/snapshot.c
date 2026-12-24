#include "emulator/snapshot/snapshot_interface.h"
#include "lib/storage/file_interface.h"

typedef struct emulator_snapshot_output {
    const char *path;
    lib_storage_file_writer *writer;
} emulator_snapshot_output;

static lib_status emulator_snapshot_write(void *context,
    const lib_u8 *bytes, lib_size byte_count)
{
    emulator_snapshot_output *output = context;
    if (byte_count == 0u) return LIB_STATUS_OK;
    if (output->writer == LIB_NULL) {
        lib_status status = lib_storage_file_writer_open(output->path,
            LIB_STORAGE_FILE_WRITER_TRUNCATE, &output->writer);
        if (status != LIB_STATUS_OK) return status;
    }
    return lib_storage_file_writer_write(output->writer, bytes, byte_count);
}

static lib_status emulator_snapshot_read(void *context,
    lib_u8 *bytes, lib_size byte_count)
{
    return lib_storage_file_reader_read(context, byte_count, bytes);
}

lib_status emulator_snapshot_save(emulator_machine *machine, const char *path)
{
    emulator_snapshot_output output = { path, LIB_NULL };
    lib_status status = emulator_machine_read_state(machine,
        &(emulator_machine_state_writer){ emulator_snapshot_write, &output });
    lib_status closed = lib_storage_file_writer_close(&output.writer);
    return status == LIB_STATUS_OK ? closed : status;
}

lib_status emulator_snapshot_load(emulator_machine *machine, const char *path)
{
    lib_storage_file_reader *reader = LIB_NULL;
    lib_status status = lib_storage_file_reader_open(path, &reader);
    if (status != LIB_STATUS_OK) return status;
    status = emulator_machine_write_state(machine,
        &(emulator_machine_state_reader){ emulator_snapshot_read, reader });
    lib_status closed = lib_storage_file_reader_close(&reader);
    return status == LIB_STATUS_OK ? closed : status;
}
