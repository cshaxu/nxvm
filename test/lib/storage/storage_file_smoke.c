#include "fault.h"
#include "lib/storage/file.c"

static const lib_u8 payload[] = { 'A', 0u, 'B', '\n' };

static void stream_modes(const char *path)
{
    lib_u8 actual[sizeof(payload) * 2u];
    lib_storage_file_writer *writer = LIB_NULL;
    lib_storage_file_reader *reader = LIB_NULL;
    for (lib_i32 mode = LIB_STORAGE_FILE_WRITER_TRUNCATE;
            mode <= LIB_STORAGE_FILE_WRITER_APPEND; ++mode) {
        lib_test_assert(lib_storage_file_writer_open(path,
            (lib_storage_file_writer_mode)mode, &writer) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_writer_write(writer, LIB_NULL, 0u) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_writer_write(writer, LIB_NULL, 1u) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lib_storage_file_writer_write(writer, payload, sizeof(payload)) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
        lib_test_assert(writer == LIB_NULL);
        lib_test_assert(lib_storage_file_reader_open(path, &reader) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_reader_read(reader, 0u, LIB_NULL) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_reader_read(reader, 1u, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
        lib_size count = mode == LIB_STORAGE_FILE_WRITER_APPEND ? sizeof(actual) : sizeof(payload);
        lib_test_assert(lib_storage_file_reader_read(reader, count, actual) == LIB_STATUS_OK);
        for (lib_size offset = 0u; offset < count; offset += sizeof(payload))
            lib_test_assert(lib_memory_compare(actual + offset, payload, sizeof(payload)) == 0);
        lib_test_assert(lib_storage_file_reader_close(&reader) == LIB_STATUS_OK);
        lib_test_assert(reader == LIB_NULL);
    }
    lib_test_assert(lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_TRUNCATE, &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, payload, sizeof(payload)) == LIB_STATUS_OK);
    reject_close = LIB_TRUE;
    lib_u32 closed = close_calls;
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_IO_ERROR);
    lib_test_assert(writer == LIB_NULL);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
    lib_test_assert(close_calls == closed + 1u && live_allocations == 0u);
    lib_test_assert(lib_storage_file_reader_open(path, &reader) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_reader_close(&reader) == LIB_STATUS_IO_ERROR);
    lib_test_assert(reader == LIB_NULL);
    lib_test_assert(lib_storage_file_reader_close(&reader) == LIB_STATUS_OK);
    reject_close = LIB_FALSE;
    lib_test_assert(live_allocations == 0u);
    reject_allocation = LIB_TRUE;
    lib_test_assert(lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_APPEND, &writer) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(lib_storage_file_reader_open(path, &reader) == LIB_STATUS_NO_MEMORY);
    reject_allocation = LIB_FALSE;
    lib_test_assert(writer == LIB_NULL && reader == LIB_NULL);
    lib_test_assert(lib_storage_file_writer_open(path, (lib_storage_file_writer_mode)99, &writer) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_reader_open(LIB_NULL, &reader) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_reader_open(path, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_APPEND, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_reader_read(LIB_NULL, 1u, actual) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_writer_write(LIB_NULL, payload, 1u) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_reader_close(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_writer_close(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(writer == LIB_NULL && reader == LIB_NULL && live_allocations == 0u);
}

static void writer_progress(const char *path)
{
    lib_storage_file_writer *writer = LIB_NULL;
    lib_size written = 99u;
    lib_test_assert(lib_storage_file_writer_write_some(LIB_NULL, "abcd", 4u,
        &written) == LIB_STATUS_INVALID_ARGUMENT && written == 0u);
    lib_test_assert(lib_storage_file_writer_flush(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write_some(writer, "abcd", 4u,
        LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    written = 99u;
    lib_test_assert(lib_storage_file_writer_write_some(writer, LIB_NULL, 1u,
        &written) == LIB_STATUS_INVALID_ARGUMENT && written == 0u);
    fail_write_at = write_calls + 1u;
    lib_test_assert(lib_storage_file_writer_write_some(writer, "abcd", 4u,
        &written) == LIB_STATUS_IO_ERROR && written == 2u);
    fail_write_at = 0u;
    lib_test_assert(lib_storage_file_writer_write_some(writer, "cd", 2u,
        &written) == LIB_STATUS_OK && written == 2u);
    reject_flush = LIB_TRUE;
    lib_test_assert(lib_storage_file_writer_flush(writer) == LIB_STATUS_IO_ERROR);
    reject_flush = LIB_FALSE;
    lib_test_assert(lib_storage_file_writer_flush(writer) == LIB_STATUS_OK);
    /* Storage's readonly lease deliberately excludes a live writer on Windows.
     * A sharing CRT reader observes flush visibility without changing that lease. */
    lib_c_file *reader = lib_c_fopen(path, "rb");
    lib_u8 bytes[4];
    lib_test_assert(reader != LIB_NULL && lib_c_fread(bytes, 1u, 4u, reader) == 4u);
    lib_test_assert(lib_memory_compare(bytes, "abcd", 4u) == 0);
    lib_test_assert(lib_c_fclose(reader) == 0);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
    lib_test_assert(live_allocations == 0u);
}

int main(void)
{
    lib_storage_file positioned = { lib_c_tmpfile() };
    lib_test_assert(positioned.stream != LIB_NULL);
    lib_test_assert(storage_file_platform_tell(&positioned) == 0);
    lib_test_assert(storage_file_platform_seek(&positioned, 4096, LIB_SEEK_SET) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_write_exact(&positioned, "Z", 1u, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(storage_file_platform_seek(&positioned, 7, LIB_SEEK_SET) == LIB_STATUS_OK);
    lib_test_assert(storage_file_platform_tell(&positioned) == 7);
    lib_test_assert(storage_file_platform_seek(&positioned, 0, LIB_SEEK_END) == LIB_STATUS_OK);
    lib_test_assert(storage_file_platform_tell(&positioned) == 4097);
    lib_test_assert(lib_storage_file_close(&positioned) == LIB_STATUS_OK);
    lib_u8 actual[sizeof(payload)] = { 0u };
    const char *path = "shared-storage-writer-binary-smoke.bin";
    lib_storage_file_writer *writer = LIB_NULL;
    lib_c_file *file;

    lib_test_assert(lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, payload, sizeof(payload)) ==
        LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
    file = lib_c_fopen(path, "rb");
    lib_test_assert(file != LIB_NULL);
    lib_test_assert(lib_c_fread(actual, 1u, sizeof(actual), file) == sizeof(actual));
    lib_test_assert(fgetc(file) == LIB_C_EOF);
    lib_test_assert(lib_c_fclose(file) == 0);
    lib_test_assert(lib_memory_compare(actual, payload, sizeof(payload)) == 0);
    lib_test_assert(allocations == 1u && live_allocations == 0u);
    {
        lib_storage_file_reader *reader = LIB_NULL;
        lib_u8 prefix[2] = { 0u };
        lib_u8 suffix[2] = { 0u };

        lib_test_assert(lib_storage_file_reader_open(path, &reader) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_reader_read(reader, sizeof(prefix), prefix) ==
            LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_reader_read(reader, sizeof(suffix), suffix) ==
            LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_reader_read(reader, 1u, suffix) ==
            LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_storage_file_reader_close(&reader) == LIB_STATUS_OK);
        lib_test_assert(lib_memory_compare(prefix, payload, sizeof(prefix)) == 0);
        lib_test_assert(lib_memory_compare(suffix, payload + sizeof(prefix),
            sizeof(suffix)) == 0);
    }
    void *owned = LIB_NULL;
    lib_size length = 0u;
    lib_u32 before = allocations;
    lib_test_assert(lib_storage_file_read_owned(path, sizeof(payload), &owned, &length) == LIB_STATUS_OK);
    lib_test_assert(length == sizeof(payload) && allocations == before + 1u);
    lib_test_assert(lib_memory_compare(owned, payload, length) == 0);
    lib_release(owned);
    lib_u32 closes = close_calls;
    lib_test_assert(lib_storage_file_read_owned(path, 1u, &owned, &length) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(close_calls == closes + 1u);
    lib_test_assert(owned == LIB_NULL && length == 0u && live_allocations == 0u);
    reject_allocation = LIB_TRUE;
    lib_test_assert(lib_storage_file_read_owned(path, sizeof(payload), &owned, &length) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(owned == LIB_NULL && live_allocations == 0u);
    reject_allocation = LIB_FALSE;
    reject_close = LIB_TRUE;
    lib_test_assert(lib_storage_file_read_owned(path, sizeof(payload), &owned, &length) == LIB_STATUS_IO_ERROR);
    lib_test_assert(owned == LIB_NULL && live_allocations == 0u);
    reject_close = LIB_FALSE;
    stream_modes(path);
    writer_progress(path);
    lib_test_assert(shared_test_remove_file(path));
    return 0;
}
