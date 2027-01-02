#include "lib/base/process_interface.h"
#include "lib/types/os_process_interface.h"
#include "lib/base/text_interface.h"
#include "lib/types/text_interface.h"

lib_bool lib_base_process_module_name(const char *name)
{
    const lib_size length = lib_text_length(name);
    return length > 3u && !lib_text_compare(name + length - 3u, ".so");
}

lib_status lib_base_process_executable_directory(char *out_directory, lib_size capacity)
{
    lib_linux_ssize_t length;
    char *separator;

    if (out_directory == LIB_NULL || capacity < 2u || capacity > (lib_size)LIB_LINUX_SSIZE_MAX)
        return LIB_STATUS_INVALID_ARGUMENT;
    length = lib_linux_readlink("/proc/self/exe", out_directory, capacity);
    if (length < 0) return LIB_STATUS_IO_ERROR;
    if ((lib_size)length >= capacity) return LIB_STATUS_LIMIT_EXCEEDED;
    out_directory[length] = '\0';
    if (!lib_base_text_utf8_valid(out_directory)) return LIB_STATUS_UNSUPPORTED;
    separator = out_directory + length;
    while (separator != out_directory && separator[-1] != '/') --separator;
    if (separator == out_directory) return LIB_STATUS_IO_ERROR;
    if (separator > out_directory + 1) --separator;
    *separator = '\0';
    return LIB_STATUS_OK;
}
