#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/kvm-console/console.h"

static lib_win32_dword LIB_WIN32_WINAPI kvm_console_worker(void *opaque)
{
    kvm_console_run(opaque);
    return 0u;
}

lib_status kvm_console_platform_start(kvm_console *console)
{
    console->worker_state = lib_win32_create_thread(LIB_NULL, 0u,
        kvm_console_worker, console, 0u, LIB_NULL);
    return console->worker_state ? LIB_STATUS_OK : LIB_STATUS_NO_MEMORY;
}

lib_status kvm_console_platform_join(kvm_console *console, lib_bool wait)
{
    if (lib_win32_wait_for_single_object(console->worker_state,
            wait ? LIB_WIN32_INFINITE : 0u) != LIB_WIN32_WAIT_OBJECT_0)
        return LIB_STATUS_INTERNAL_ERROR;
    return lib_win32_close_handle(console->worker_state) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}
