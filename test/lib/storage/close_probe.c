#include "close_probe_interface.h"
#include "memory_interface.h"
#include "lib/storage/file.h"
#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"

static const char *lib_storage_test_close_path;
lib_status lib_storage_test_reader_status, lib_storage_test_close_status;
lib_u32 lib_storage_test_closes;

void lib_storage_test_attach(const char *path, lib_u8 *bytes, lib_size capacity)
{
    lib_storage_test_close_path = path;
    lib_storage_test_memory_init(bytes, capacity, 0u);
}

static lib_status lib_storage_test_open(const char *path, const char *mode, lib_storage_file *file)
{
    lib_test_assert(!lib_text_compare(path, lib_storage_test_close_path));
    if (mode[0] == 'r' && lib_storage_test_reader_status != LIB_STATUS_OK) return lib_storage_test_reader_status;
    file->stream = lib_storage_test_memory_open(mode);
    return LIB_STATUS_OK;
}

static lib_i32 lib_storage_test_close(lib_c_file *stream)
{
    lib_storage_test_memory_close(stream);
    ++lib_storage_test_closes;
    return lib_storage_test_close_status == LIB_STATUS_OK ? 0 : LIB_C_EOF;
}

#define lib_storage_file_platform_open(path, writable, file) lib_storage_test_open(path, (writable) ? "rb+" : "rb", file)
#define lib_storage_file_platform_writer_open(path, append, file) lib_storage_test_open(path, (append) ? "ab" : "wb", file)
#define lib_storage_file_platform_seek(file, offset, origin) lib_storage_test_memory_seek((file)->stream, offset, origin)
#define lib_storage_file_platform_tell(file) lib_storage_test_memory_tell((file)->stream)
#undef lib_c_fread
#undef lib_c_fwrite
#undef lib_c_ferror
#undef lib_c_fclose
#undef lib_c_fflush
#define lib_c_fread lib_storage_test_memory_read
#define lib_c_fwrite lib_storage_test_memory_write
#define lib_c_ferror(stream) 0
#define lib_c_fflush(stream) ((void)(stream), 0)
#define lib_c_fclose lib_storage_test_close
#include "lib/storage/file.c"
#include "lib/storage/medium.c"
