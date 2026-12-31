#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "lib/base/process_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/os_process_interface.h"
#include "lib/base/text_interface.h"
#include "lib/types/os_sync_interface.h"

lib_status lib_base_process_module(const char *path, const char *symbol,
    lib_base_process_entry *out_entry, lib_u32 *out_error)
{
    /* Pin the inode without opening devices or following a final symlink.
     * The ELF loader validates the host ABI and resolves imports eagerly. */
    const lib_i32 fd = lib_linux_open(path,
        LIB_LINUX_O_PATH | LIB_LINUX_O_NOFOLLOW | LIB_LINUX_O_CLOEXEC);
    if (fd < 0) {
        *out_error = (lib_u32)lib_linux_errno;
        return LIB_STATUS_IO_ERROR;
    }
    lib_linux_stat info;
    void *module = LIB_NULL;
    *out_error = 0u;
    if (lib_linux_fstat(fd, &info))
        *out_error = (lib_u32)lib_linux_errno;
    else if (lib_linux_regular(info.st_mode)) {
        char pinned[32];
        lib_c_snprintf(pinned, sizeof(pinned), "/proc/self/fd/%d", fd);
        module = lib_linux_dlopen(pinned, LIB_LINUX_RTLD_NOW | LIB_LINUX_RTLD_LOCAL);
    }
    lib_linux_close(fd);
    if (!module) return LIB_STATUS_IO_ERROR;
    void *entry = lib_linux_dlsym(module, symbol);
    lib_memory_copy(out_entry, &entry, sizeof(entry));
    return LIB_STATUS_OK;
}
