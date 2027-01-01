#include "fault.h"
static lib_bool lib_storage_test_stream_error;
static lib_i32 lib_storage_test_error(lib_c_file *stream)
{ return lib_storage_test_stream_error || lib_c_ferror(stream); }
#undef lib_c_ferror
#define lib_c_ferror lib_storage_test_error
#include "lib/storage/file.c"

static const lib_u8 lib_storage_test_payload[] = { 'A', 0u, 'B', '\n' };

static void lib_storage_test_stream_modes(const char *path)
{
    lib_u8 actual[sizeof(lib_storage_test_payload) * 2u];
    lib_storage_file_writer *writer = LIB_NULL;
    lib_storage_file_reader *reader = LIB_NULL;
    for (lib_i32 mode = LIB_STORAGE_FILE_WRITER_TRUNCATE;
            mode <= LIB_STORAGE_FILE_WRITER_APPEND; ++mode) {
        lib_test_assert(lib_storage_file_writer_open(path,
            (lib_storage_file_writer_mode)mode, &writer) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_writer_write(writer, LIB_NULL, 0u) == LIB_STATUS_OK);
        lib_size written = 1u;
        lib_storage_test_stream_error = LIB_TRUE;
        lib_test_assert(lib_storage_file_writer_write_some(writer, LIB_NULL, 0u, &written) == LIB_STATUS_IO_ERROR);
        lib_test_assert(written == 0u);
        lib_storage_test_stream_error = LIB_FALSE;
        lib_test_assert(lib_storage_file_writer_write(writer, LIB_NULL, 1u) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lib_storage_file_writer_write(writer, lib_storage_test_payload, sizeof(lib_storage_test_payload)) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
        lib_test_assert(writer == LIB_NULL);
        lib_test_assert(lib_storage_file_reader_open(path, &reader) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_file_reader_read(reader, 0u, LIB_NULL) == LIB_STATUS_OK);
        lib_storage_test_stream_error = LIB_TRUE;
        lib_test_assert(lib_storage_file_reader_read(reader, 0u, LIB_NULL) == LIB_STATUS_IO_ERROR);
        lib_storage_test_stream_error = LIB_FALSE;
        lib_test_assert(lib_storage_file_reader_read(reader, 1u, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
        lib_size count = mode == LIB_STORAGE_FILE_WRITER_APPEND ? sizeof(actual) : sizeof(lib_storage_test_payload);
        lib_test_assert(lib_storage_file_reader_read(reader, count, actual) == LIB_STATUS_OK);
        for (lib_size offset = 0u; offset < count; offset += sizeof(lib_storage_test_payload))
            lib_test_assert(lib_memory_compare(actual + offset, lib_storage_test_payload, sizeof(lib_storage_test_payload)) == 0);
        lib_test_assert(lib_storage_file_reader_close(&reader) == LIB_STATUS_OK);
        lib_test_assert(reader == LIB_NULL);
    }
    lib_test_assert(lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_TRUNCATE, &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, lib_storage_test_payload, sizeof(lib_storage_test_payload)) == LIB_STATUS_OK);
    lib_storage_test_reject_close = LIB_TRUE;
    lib_u32 closed = lib_storage_test_close_calls;
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_IO_ERROR);
    lib_test_assert(writer == LIB_NULL);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_close_calls == closed + 1u && lib_storage_test_live_allocations == 0u);
    lib_test_assert(lib_storage_file_reader_open(path, &reader) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_reader_close(&reader) == LIB_STATUS_IO_ERROR);
    lib_test_assert(reader == LIB_NULL);
    lib_test_assert(lib_storage_file_reader_close(&reader) == LIB_STATUS_OK);
    lib_storage_test_reject_close = LIB_FALSE;
    lib_test_assert(lib_storage_test_live_allocations == 0u);
    lib_storage_test_reject_allocation = LIB_TRUE;
    lib_test_assert(lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_APPEND, &writer) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(lib_storage_file_reader_open(path, &reader) == LIB_STATUS_NO_MEMORY);
    lib_storage_test_reject_allocation = LIB_FALSE;
    lib_test_assert(writer == LIB_NULL && reader == LIB_NULL);
    lib_test_assert(lib_storage_file_writer_open(path, (lib_storage_file_writer_mode)99, &writer) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_reader_open(LIB_NULL, &reader) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_reader_open(path, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_APPEND, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_reader_read(LIB_NULL, 1u, actual) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_writer_write(LIB_NULL, lib_storage_test_payload, 1u) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_reader_close(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_writer_close(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(writer == LIB_NULL && reader == LIB_NULL && lib_storage_test_live_allocations == 0u);
}

static void lib_storage_test_writer_progress(const char *path)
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
    lib_storage_test_fail_write_at = lib_storage_test_write_calls + 1u;
    lib_test_assert(lib_storage_file_writer_write_some(writer, "abcd", 4u,
        &written) == LIB_STATUS_IO_ERROR && written == 2u);
    lib_storage_test_fail_write_at = 0u;
    lib_test_assert(lib_storage_file_writer_write_some(writer, "cd", 2u,
        &written) == LIB_STATUS_OK && written == 2u);
    lib_storage_test_reject_flush = LIB_TRUE;
    lib_test_assert(lib_storage_file_writer_flush(writer) == LIB_STATUS_IO_ERROR);
    lib_storage_test_reject_flush = LIB_FALSE;
    lib_test_assert(lib_storage_file_writer_flush(writer) == LIB_STATUS_OK);
    /* Storage's readonly lease deliberately excludes a live writer on Windows.
     * A sharing CRT reader observes flush visibility without changing that lease. */
    lib_c_file *reader = lib_c_fopen(path, "rb");
    lib_u8 bytes[4];
    lib_test_assert(reader != LIB_NULL && lib_c_fread(bytes, 1u, 4u, reader) == 4u);
    lib_test_assert(lib_memory_compare(bytes, "abcd", 4u) == 0);
    lib_test_assert(lib_c_fclose(reader) == 0);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_live_allocations == 0u);
}

int main(void)
{
    const char *path = "shared-storage-writer-binary-smoke.bin";
    lib_storage_file positioned = { lib_c_fopen(path, "wb") };
    lib_test_assert(positioned.stream != LIB_NULL);
    /* Leave a longer prefix so the EOF check below also verifies truncation. */
    lib_test_assert(lib_storage_file_write_exact(&positioned, "stale", 5u, LIB_NULL) == LIB_STATUS_OK);
    lib_u32 initial_closes = lib_storage_test_close_calls;
    lib_test_assert(lib_storage_file_close(&positioned) == LIB_STATUS_OK);
    lib_test_assert(positioned.stream == LIB_NULL && lib_storage_test_close_calls == initial_closes + 1u);
    lib_u8 actual[sizeof(lib_storage_test_payload)] = { 0u };
    lib_storage_file_writer *writer = LIB_NULL;
    lib_c_file *file;

    lib_test_assert(lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, lib_storage_test_payload, sizeof(lib_storage_test_payload)) ==
        LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
    file = lib_c_fopen(path, "rb");
    lib_test_assert(file != LIB_NULL);
    lib_test_assert(lib_c_fread(actual, 1u, sizeof(actual), file) == sizeof(actual));
    lib_test_assert(fgetc(file) == LIB_C_EOF);
    lib_test_assert(lib_c_fclose(file) == 0);
    lib_test_assert(lib_memory_compare(actual, lib_storage_test_payload, sizeof(lib_storage_test_payload)) == 0);
    lib_test_assert(lib_storage_test_allocations == 1u && lib_storage_test_live_allocations == 0u);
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
        lib_test_assert(lib_memory_compare(prefix, lib_storage_test_payload, sizeof(prefix)) == 0);
        lib_test_assert(lib_memory_compare(suffix, lib_storage_test_payload + sizeof(prefix),
            sizeof(suffix)) == 0);
    }
    void *owned = LIB_NULL;
    lib_size length = 0u;
    lib_u32 before = lib_storage_test_allocations;
    lib_test_assert(lib_storage_file_read_owned(path, sizeof(lib_storage_test_payload), &owned, &length) == LIB_STATUS_OK);
    lib_test_assert(length == sizeof(lib_storage_test_payload) && lib_storage_test_allocations == before + 1u);
    lib_test_assert(lib_memory_compare(owned, lib_storage_test_payload, length) == 0);
    lib_release(owned);
    lib_u32 closes = lib_storage_test_close_calls;
    lib_test_assert(lib_storage_file_read_owned(path, 1u, &owned, &length) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(lib_storage_test_close_calls == closes + 1u);
    lib_test_assert(owned == LIB_NULL && length == 0u && lib_storage_test_live_allocations == 0u);
    lib_storage_test_reject_allocation = LIB_TRUE;
    lib_test_assert(lib_storage_file_read_owned(path, sizeof(lib_storage_test_payload), &owned, &length) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(owned == LIB_NULL && lib_storage_test_live_allocations == 0u);
    lib_storage_test_reject_allocation = LIB_FALSE;
    lib_storage_test_reject_close = LIB_TRUE;
    lib_test_assert(lib_storage_file_read_owned(path, sizeof(lib_storage_test_payload), &owned, &length) == LIB_STATUS_IO_ERROR);
    lib_test_assert(owned == LIB_NULL && lib_storage_test_live_allocations == 0u);
    lib_storage_test_reject_close = LIB_FALSE;
    char *text;
    lib_test_assert(lib_storage_file_read_text(path, LIB_SIZE_MAX, &text) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(!text && !lib_storage_test_live_allocations);
    lib_test_assert(lib_storage_file_read_text(path, sizeof(lib_storage_test_payload) - 1u, &text) ==
        LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(lib_storage_file_write_all(path, "xyz", 4u) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_read_text(path, 4u, &text) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(!text && !lib_storage_test_live_allocations);
    before = lib_storage_test_allocations;
    lib_test_assert(lib_storage_file_write_all(path, "xyz", 3u) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_write_all(path, LIB_NULL, 1u) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_read_text(path, 3u, &text) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_allocations == before + 1u);
    lib_test_assert(!lib_memory_compare(text, "xyz", 4u));
    lib_release(text);
    lib_storage_test_reject_close = LIB_TRUE;
    lib_test_assert(lib_storage_file_write_all(path, LIB_NULL, 0u) == LIB_STATUS_IO_ERROR);
    lib_storage_test_reject_close = LIB_FALSE;
    lib_test_assert(lib_storage_file_read_text(path, 0u, &text) == LIB_STATUS_OK);
    lib_test_assert(!text[0]);
    lib_release(text);
    lib_storage_test_stream_modes(path);
    lib_storage_test_writer_progress(path);
    lib_test_assert(lib_storage_test_cleanup_file(path));
    return 0;
}
