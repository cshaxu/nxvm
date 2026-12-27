#ifdef _MSC_VER
#include <wdm.h>
#else
#include <ddk/wdm.h>
#endif
#include "viewport.h"

/* The display DPC runs at DISPATCH_LEVEL. Only a change queues passive
 * work. The single display publishes the latest value, never a backlog. */
static PDRIVER_OBJECT app_runos_addon_winnt_driver;
static volatile LONG app_runos_addon_winnt_latest;
static volatile LONG app_runos_addon_winnt_pending;

/* RunGuest owns the local endpoint. Keep the system thread's handle
 * only for this write so a login or helper restart needs no cleanup. */
static BOOLEAN app_runos_addon_winnt_deliver(LONG size)
{
    UNICODE_STRING path = RTL_CONSTANT_STRING(L"\\Device\\Mailslot\\RunVBE.Viewport");
    OBJECT_ATTRIBUTES attributes;
    IO_STATUS_BLOCK result;
    HANDLE file;
    InitializeObjectAttributes(&attributes, &path, OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, NULL);
    if (!NT_SUCCESS(ZwOpenFile(&file, GENERIC_WRITE | SYNCHRONIZE, &attributes,
            &result, FILE_SHARE_READ, FILE_SYNCHRONOUS_IO_NONALERT))) return FALSE;
    NTSTATUS status = ZwWriteFile(file, NULL, NULL, NULL, &result, &size, sizeof(size), NULL, NULL);
    ZwClose(file);
    return NT_SUCCESS(status);
}

/* Remember the last size before login and serve older registry listeners. */
static VOID app_runos_addon_winnt_remember(LONG size)
{
#ifdef RUNOS_WDDM
    UNICODE_STRING path = RTL_CONSTANT_STRING(L"\\Registry\\Machine\\System\\CurrentControlSet\\Services\\RunWDM\\Viewport");
#else
    UNICODE_STRING path = RTL_CONSTANT_STRING(L"\\Registry\\Machine\\System\\CurrentControlSet\\Services\\RunVBE\\Viewport");
#endif
    UNICODE_STRING name = RTL_CONSTANT_STRING(L"Size");
    OBJECT_ATTRIBUTES attributes;
    HANDLE key;
    InitializeObjectAttributes(&attributes, &path, OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, NULL);
    if (NT_SUCCESS(ZwCreateKey(&key, KEY_SET_VALUE, &attributes, 0, NULL,
            REG_OPTION_VOLATILE, NULL))) {
        ZwSetValueKey(key, &name, 0, REG_DWORD, &size, sizeof(size));
        ZwClose(key);
    }
}

static VOID NTAPI app_runos_addon_winnt_publish(PDEVICE_OBJECT device, PVOID context)
{
    /* Only the pending worker owns this flag. Once the listener takes
     * over, retire the bootstrap hint so a restart cannot replay it. */
    static BOOLEAN remembered;
    LONG size;
    (void)device;
    IoFreeWorkItem(context);
    do {
        size = app_runos_addon_winnt_latest;
        if (!app_runos_addon_winnt_deliver(size)) {
            app_runos_addon_winnt_remember(size);
            remembered = size != 0;
        } else if (remembered) {
            app_runos_addon_winnt_remember(0);
            remembered = FALSE;
        }
        InterlockedExchange(&app_runos_addon_winnt_pending, 0);
    } while (app_runos_addon_winnt_latest != size && !InterlockedExchange(&app_runos_addon_winnt_pending, 1));
}

VOID app_runos_addon_winnt_attach(PVOID object)
{
    app_runos_addon_winnt_driver = object;
}

BOOLEAN app_runos_addon_winnt_notify(ULONG size)
{
    InterlockedExchange(&app_runos_addon_winnt_latest, (LONG)size);
    if (InterlockedExchange(&app_runos_addon_winnt_pending, 1)) return TRUE;
    PIO_WORKITEM item = IoAllocateWorkItem(app_runos_addon_winnt_driver->DeviceObject);
    if (!item) {
        InterlockedExchange(&app_runos_addon_winnt_pending, 0);
        return FALSE;
    }
    IoQueueWorkItem(item, app_runos_addon_winnt_publish, DelayedWorkQueue, item);
    return TRUE;
}
