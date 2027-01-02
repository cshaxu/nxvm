#include "memory_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

static lib_u8 *lib_storage_test_bytes;
static lib_size lib_storage_test_capacity, lib_storage_test_length;

typedef struct lib_storage_test_cursor {
    lib_c_file token;
    lib_size position;
    char mode;
} lib_storage_test_cursor;

/* Two cooperating readers and one independent open. */
static lib_storage_test_cursor lib_storage_test_cursors[3];

void lib_storage_test_memory_init(lib_u8 *bytes, lib_size capacity, lib_size length)
{
    lib_storage_test_bytes = bytes;
    lib_storage_test_capacity = capacity;
    lib_storage_test_length = length;
}

lib_c_file *lib_storage_test_memory_open(const char *mode)
{
    for (lib_size i = 0; i < sizeof(lib_storage_test_cursors) / sizeof(lib_storage_test_cursor); ++i) {
        lib_storage_test_cursor *cursor = &lib_storage_test_cursors[i];
        if (cursor->mode) continue;
        if (mode[0] == 'w') lib_storage_test_length = 0;
        cursor->position = mode[0] == 'a' ? lib_storage_test_length : 0;
        cursor->mode = mode[2] == '+' ? '+' : mode[0];
        return &cursor->token;
    }
    return LIB_NULL;
}

lib_size lib_storage_test_memory_read(void *bytes, lib_size size, lib_size count, lib_c_file *file)
{
    lib_storage_test_cursor *cursor = (lib_storage_test_cursor *)file;
    lib_test_assert(size == 1u && (cursor->mode == 'r' || cursor->mode == '+'));
    if (cursor->position >= lib_storage_test_length) return 0;
    lib_size available = lib_storage_test_length - cursor->position;
    if (count > available) count = available;
    lib_memory_copy(bytes, lib_storage_test_bytes + cursor->position, count);
    cursor->position += count;
    return count;
}

lib_size lib_storage_test_memory_write(const void *bytes, lib_size size, lib_size count, lib_c_file *file)
{
    lib_storage_test_cursor *cursor = (lib_storage_test_cursor *)file;
    lib_test_assert(size == 1u && cursor->mode && cursor->mode != 'r');
    lib_test_assert(count <= lib_storage_test_capacity - cursor->position);
    if (cursor->position > lib_storage_test_length)
        lib_memory_set(lib_storage_test_bytes + lib_storage_test_length, 0, cursor->position - lib_storage_test_length);
    lib_memory_copy(lib_storage_test_bytes + cursor->position, bytes, count);
    cursor->position += count;
    if (cursor->position > lib_storage_test_length) lib_storage_test_length = cursor->position;
    return count;
}

lib_i32 lib_storage_test_memory_seek(lib_c_file *file, lib_i64 offset, lib_i32 origin)
{
    lib_storage_test_cursor *cursor = (lib_storage_test_cursor *)file;
    if (origin == LIB_SEEK_END) offset += (lib_i64)lib_storage_test_length;
    else lib_test_assert(origin == LIB_SEEK_SET);
    lib_test_assert((lib_u64)offset <= lib_storage_test_capacity);
    cursor->position = (lib_size)offset;
    return 0;
}

lib_i64 lib_storage_test_memory_tell(lib_c_file *file)
{
    return (lib_i64)((lib_storage_test_cursor *)file)->position;
}

lib_i32 lib_storage_test_memory_close(lib_c_file *file)
{
    lib_storage_test_cursor *cursor = (lib_storage_test_cursor *)file;
    lib_test_assert(cursor->mode);
    cursor->mode = 0;
    return 0;
}
