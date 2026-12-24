#define _POSIX_C_SOURCE 200809L
#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/base/text_interface.h"

#include "lib/types/os_file_interface.h"

#include "lib/storage/file.h"

lib_status lib_storage_file_platform_open(const char *path, lib_bool readwrite,
    lib_storage_file *out_file)
{
    out_file->stream = LIB_NULL;
    if (!lib_base_text_utf8_valid(path)) return LIB_STATUS_INVALID_ARGUMENT;
    out_file->stream = lib_c_fopen(path, readwrite ? "rb+" : "rb");
    if (out_file->stream == LIB_NULL) return LIB_STATUS_IO_ERROR;
    /* flock belongs to this open file description, not to the process. */
    if (lib_linux_flock(lib_linux_fileno(out_file->stream), LIB_LINUX_LOCK_NB |
            (readwrite ? LIB_LINUX_LOCK_EX : LIB_LINUX_LOCK_SH)) != 0) {
        (void)lib_c_fclose(out_file->stream);
        out_file->stream = LIB_NULL;
        return LIB_STATUS_IO_ERROR;
    }
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_platform_writer_open(const char *path, lib_bool append,
    lib_storage_file *out_file)
{
    out_file->stream = LIB_NULL;
    if (!lib_base_text_utf8_valid(path)) return LIB_STATUS_INVALID_ARGUMENT;
    out_file->stream = lib_c_fopen(path, append ? "ab" : "wb");
    return out_file->stream != LIB_NULL ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_status lib_storage_file_platform_seek(const lib_storage_file *file, lib_i64 offset,
    lib_i32 origin)
{ return lib_linux_fseeko(file->stream, (lib_linux_off_t)offset, origin) == 0 ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR; }

lib_i64 lib_storage_file_platform_tell(const lib_storage_file *file)
{ return (lib_i64)lib_linux_ftello(file->stream); }
