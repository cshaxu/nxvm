#include "document_interface.h"
#include "lib/storage/file.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

const char *lib_storage_test_path;
const char *lib_storage_test_document;
lib_status lib_storage_test_open_status;

static lib_status lib_storage_test_open(const char *path, lib_bool readwrite, lib_storage_file *out_file)
{
    lib_test_assert(!readwrite && !lib_text_compare(path, lib_storage_test_path));
    (void)out_file;
    return lib_storage_test_open_status;
}
static lib_status lib_storage_test_seek(const lib_storage_file *file, lib_i64 offset, lib_i32 origin)
{
    (void)file; (void)origin;
    lib_test_assert(!offset);
    return LIB_STATUS_OK;
}
static lib_i64 lib_storage_test_tell(const lib_storage_file *file)
{ (void)file; return (lib_i64)lib_text_length(lib_storage_test_document); }
static lib_size lib_storage_test_read(void *out_bytes, lib_size size, lib_size count, lib_c_file *stream)
{
    (void)stream;
    lib_test_assert(size == 1 && count == lib_text_length(lib_storage_test_document));
    lib_memory_copy(out_bytes, lib_storage_test_document, count);
    return count;
}
#define lib_storage_file_platform_open lib_storage_test_open
#define lib_storage_file_platform_seek lib_storage_test_seek
#define lib_storage_file_platform_tell lib_storage_test_tell
#undef lib_c_fread
#undef lib_c_ferror
#define lib_c_fread lib_storage_test_read
#define lib_c_ferror(stream) 0
#include "lib/storage/file.c"
