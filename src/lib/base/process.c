#include "lib/base/process_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

static lib_bool lib_base_process_separator(char value)
{
    return value == '/' || value == '\\';
}

lib_status lib_base_process_adjacent(char *path, lib_size capacity, const char *name)
{
    lib_status status = lib_base_process_executable_directory(path, capacity);
    lib_size prefix, size;
    lib_bool separator;
    if (status != LIB_STATUS_OK) return status;
    prefix = lib_text_length(path);
    size = lib_text_length(name) + 1u;
    separator = !lib_base_process_separator(path[prefix - 1u]);
    if (size > capacity - prefix - separator) return LIB_STATUS_LIMIT_EXCEEDED;
    if (separator) path[prefix++] = path[0] == '/' ? '/' : '\\';
    lib_memory_copy(path + prefix, name, size);
    return LIB_STATUS_OK;
}

lib_bool lib_base_process_resolve(char *path, lib_size capacity, const char *anchor)
{
    lib_size prefix, length;
    char drive = path[0];
    if (!drive || lib_base_process_separator(drive) ||
        (((drive >= 'A' && drive <= 'Z') || (drive >= 'a' && drive <= 'z')) &&
         path[1] == ':' && lib_base_process_separator(path[2]))) return LIB_TRUE;
    prefix = lib_text_length(anchor);
    while (prefix && !lib_base_process_separator(anchor[prefix - 1u])) --prefix;
    length = lib_text_length(path);
    if (!prefix || prefix >= capacity - length) return LIB_FALSE;
    lib_memory_move(path + prefix, path, length + 1u);
    lib_memory_copy(path, anchor, prefix);
    return LIB_TRUE;
}
