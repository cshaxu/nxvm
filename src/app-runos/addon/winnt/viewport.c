#include <ddk/wdm.h>
#include "viewport.h"

/* The display DPC runs at DISPATCH_LEVEL. Only a change queues passive
 * work. The single display publishes the latest value, never a backlog. */
static PDRIVER_OBJECT driver;
static volatile LONG latest;
static volatile LONG pending;

/* RunGuest owns the local endpoint. Keep the system thread's handle
 * only for this write so a login or helper restart needs no cleanup. */
static BOOLEAN deliver(LONG size)
{
    UNICODE_STRING path = RTL_CONSTANT_STRING(L"\\Device\\Mailslot\\RunVid.Viewport");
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
static VOID remember(LONG size)
{
    UNICODE_STRING path = RTL_CONSTANT_STRING(L"\\Registry\\Machine\\System\\CurrentControlSet\\Services\\RunVid\\Viewport");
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

static VOID NTAPI publish(PDEVICE_OBJECT device, PVOID context)
{
    /* Only the pending worker owns this flag. Once the listener takes
     * over, retire the bootstrap hint so a restart cannot replay it. */
    static BOOLEAN remembered;
    LONG size;
    (void)device;
    IoFreeWorkItem(context);
    do {
        size = latest;
        if (!deliver(size)) {
            remember(size);
            remembered = size != 0;
        } else if (remembered) {
            remember(0);
            remembered = FALSE;
        }
        InterlockedExchange(&pending, 0);
    } while (latest != size && !InterlockedExchange(&pending, 1));
}

VOID runvid_attach(PVOID object)
{
    driver = object;
}

BOOLEAN runvid_notify(ULONG size)
{
    InterlockedExchange(&latest, (LONG)size);
    if (InterlockedExchange(&pending, 1)) return TRUE;
    PIO_WORKITEM item = IoAllocateWorkItem(driver->DeviceObject);
    if (!item) {
        InterlockedExchange(&pending, 0);
        return FALSE;
    }
    IoQueueWorkItem(item, publish, DelayedWorkQueue, item);
    return TRUE;
}
