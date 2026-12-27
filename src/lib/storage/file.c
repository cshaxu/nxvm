#include "lib/types/memory_interface.h"

#include "lib/storage/file.h"
#include "lib/storage/file_interface.h"

lib_status lib_storage_file_close(lib_storage_file *file)
{
    lib_i32 result;
    if (file->stream == LIB_NULL) return LIB_STATUS_OK;
    result = lib_c_fclose(file->stream);
    file->stream = LIB_NULL;
    return result == 0 ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

struct lib_storage_file_writer { lib_storage_file file; };
struct lib_storage_file_reader { lib_storage_file file; };

lib_status lib_storage_file_read_exact(const lib_storage_file *file, lib_size byte_count,
    void *out_bytes)
{
    lib_size transferred;

    if (out_bytes == LIB_NULL && byte_count != 0u) return LIB_STATUS_INVALID_ARGUMENT;
    transferred = byte_count ? lib_c_fread(out_bytes, 1u, byte_count, file->stream) : 0u;
    return transferred == byte_count && !lib_c_ferror(file->stream) ?
        LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_status lib_storage_file_write_exact(lib_storage_file *file,
    const void *bytes, lib_size byte_count, lib_size *out_written)
{
    lib_size transferred;

    if (bytes == LIB_NULL && byte_count != 0u) return LIB_STATUS_INVALID_ARGUMENT;
    transferred = byte_count ? lib_c_fwrite(bytes, 1u, byte_count, file->stream) : 0u;
    if (out_written != LIB_NULL) *out_written = transferred;
    return transferred == byte_count && !lib_c_ferror(file->stream) ?
        LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_status lib_storage_file_flush(lib_storage_file *file)
{ return lib_c_fflush(file->stream) == 0 ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR; }

lib_status lib_storage_file_open_sized(const char *path, lib_bool readwrite,
    lib_size maximum, lib_storage_file *out_file, lib_size *out_byte_count)
{
    lib_status status = lib_storage_file_platform_open(path, readwrite, out_file);
    if (status != LIB_STATUS_OK) return status;
    if (lib_storage_file_platform_seek(out_file, 0, LIB_SEEK_END) != LIB_STATUS_OK)
        return LIB_STATUS_IO_ERROR;
    lib_i64 length = lib_storage_file_platform_tell(out_file);
    if (length < 0 || lib_storage_file_platform_seek(out_file, 0, LIB_SEEK_SET) != LIB_STATUS_OK)
        return LIB_STATUS_IO_ERROR;
    if ((lib_u64)length > maximum) return LIB_STATUS_LIMIT_EXCEEDED;
    *out_byte_count = (lib_size)length;
    return LIB_STATUS_OK;
}

static lib_status lib_storage_file_read_buffer(const char *path, lib_size maximum, lib_bool text,
    void **out_bytes, lib_size *out_byte_count)
{
    lib_storage_file file = { 0 };
    lib_size length;
    void *bytes = LIB_NULL;
    lib_status status, close_status;

    if (out_bytes != LIB_NULL) *out_bytes = LIB_NULL;
    if (out_byte_count != LIB_NULL) *out_byte_count = 0u;
    if (out_bytes == LIB_NULL || out_byte_count == LIB_NULL || path == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_file_open_sized(path, LIB_FALSE, maximum, &file, &length);
    if (status == LIB_STATUS_OK) {
        bytes = lib_allocate(text || !length ? length + 1u : length);
        status = bytes == LIB_NULL ? LIB_STATUS_NO_MEMORY :
            lib_storage_file_read_exact(&file, length, bytes);
    }
    close_status = lib_storage_file_close(&file);
    if (status == LIB_STATUS_OK) status = close_status;
    if (status != LIB_STATUS_OK) {
        lib_release(bytes);
        return status;
    }
    if (text) ((char *)bytes)[length] = '\0';
    *out_bytes = bytes;
    *out_byte_count = length;
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_read_owned(const char *path, lib_size maximum,
    void **out_bytes, lib_size *out_byte_count)
{
    return lib_storage_file_read_buffer(path, maximum, LIB_FALSE, out_bytes, out_byte_count);
}

lib_status lib_storage_file_read_text(const char *path, lib_size maximum, char **out_text)
{
    void *bytes;
    lib_size length;
    lib_status status;
    if (out_text == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_text = LIB_NULL;
    if (maximum == LIB_SIZE_MAX) --maximum;
    status = lib_storage_file_read_buffer(path, maximum, LIB_TRUE, &bytes, &length);
    if (status != LIB_STATUS_OK) return status;
    if (lib_memory_find(bytes, 0, length)) {
        lib_release(bytes);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_text = bytes;
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_write_all(const char *path, const void *bytes, lib_size count)
{
    lib_storage_file file = { 0 };
    lib_status status, closed;
    if (!path || (!bytes && count)) return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_file_platform_writer_open(path, LIB_FALSE, &file);
    if (status != LIB_STATUS_OK) return status;
    if (count) status = lib_storage_file_write_exact(&file, bytes, count, LIB_NULL);
    closed = lib_storage_file_close(&file);
    return status == LIB_STATUS_OK ? closed : status;
}

lib_status lib_storage_file_reader_open(const char *path,
    lib_storage_file_reader **out_reader)
{
    lib_storage_file_reader *reader;
    lib_status status;

    if (out_reader == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_reader = LIB_NULL;
    if (path == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    reader = lib_allocate(sizeof(*reader));
    if (reader == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = lib_storage_file_platform_open(path, LIB_FALSE, &reader->file);
    if (status != LIB_STATUS_OK) {
        lib_release(reader);
        return status;
    }
    *out_reader = reader;
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_reader_read(lib_storage_file_reader *reader,
    lib_size byte_count, void *out_bytes)
{
    if (reader == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_storage_file_read_exact(&reader->file, byte_count, out_bytes);
}

lib_status lib_storage_file_reader_close(lib_storage_file_reader **reader)
{
    if (reader == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_storage_file_reader *value = *reader;
    if (value == LIB_NULL) return LIB_STATUS_OK;
    *reader = LIB_NULL;
    lib_status status = lib_storage_file_close(&value->file);
    lib_release(value);
    return status;
}

lib_status lib_storage_file_writer_open(const char *path,
    lib_storage_file_writer_mode mode,
    lib_storage_file_writer **out_writer)
{
    lib_storage_file_writer *writer;
    lib_status status;

    if (out_writer == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_writer = LIB_NULL;
    if (path == LIB_NULL ||
        mode < LIB_STORAGE_FILE_WRITER_TRUNCATE ||
        mode > LIB_STORAGE_FILE_WRITER_APPEND) return LIB_STATUS_INVALID_ARGUMENT;
    writer = lib_allocate(sizeof(*writer));
    if (writer == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = lib_storage_file_platform_writer_open(path,
        mode == LIB_STORAGE_FILE_WRITER_APPEND, &writer->file);
    if (status != LIB_STATUS_OK) {
        lib_release(writer);
        return status;
    }
    *out_writer = writer;
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_writer_write(lib_storage_file_writer *writer,
    const void *bytes, lib_size byte_count)
{
    if (writer == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_storage_file_write_exact(&writer->file, bytes, byte_count, LIB_NULL);
}

lib_status lib_storage_file_writer_close(lib_storage_file_writer **writer)
{
    if (writer == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_storage_file_writer *value = *writer;
    if (value == LIB_NULL) return LIB_STATUS_OK;
    *writer = LIB_NULL;
    lib_status status = lib_storage_file_close(&value->file);
    lib_release(value);
    return status;
}

lib_status lib_storage_file_writer_write_some(lib_storage_file_writer *writer,
    const void *bytes, lib_size byte_count, lib_size *out_written)
{
    if (out_written == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_written = 0u;
    if (writer == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_storage_file_write_exact(&writer->file, bytes, byte_count, out_written);
}

lib_status lib_storage_file_writer_flush(lib_storage_file_writer *writer)
{
    return writer == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT :
        lib_storage_file_flush(&writer->file);
}
