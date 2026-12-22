#include <ddk/wdm.h>
#include "viewport.h"

/* The video timer runs at DISPATCH_LEVEL. Only a change queues passive
 * work. The single display publishes the latest value, never a backlog. */
static PDRIVER_OBJECT driver;
static volatile LONG latest;
static volatile LONG pending;

static VOID NTAPI publish(PDEVICE_OBJECT device, PVOID context)
{
    UNICODE_STRING path = RTL_CONSTANT_STRING(L"\\Registry\\Machine\\System\\CurrentControlSet\\Services\\RunVid\\Viewport");
    UNICODE_STRING name = RTL_CONSTANT_STRING(L"Size");
    OBJECT_ATTRIBUTES attributes;
    HANDLE key;
    (void)device;
    IoFreeWorkItem(context);
    InitializeObjectAttributes(&attributes, &path, OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, NULL);
    if (NT_SUCCESS(ZwCreateKey(&key, KEY_SET_VALUE, &attributes, 0, NULL,
            REG_OPTION_VOLATILE, NULL))) {
        LONG size;
        do {
            size = latest;
            ZwSetValueKey(key, &name, 0, REG_DWORD, &size, sizeof(size));
            InterlockedExchange(&pending, 0);
        } while (latest != size && !InterlockedExchange(&pending, 1));
        ZwClose(key);
    } else InterlockedExchange(&pending, 0);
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
