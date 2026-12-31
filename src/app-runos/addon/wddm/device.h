/* A device and its contexts borrow the adapter. The memory manager
 * owns the allocation lifetime across opens on different devices. */
typedef struct app_runos_addon_wddm_device {
    app_runos_addon_wddm_adapter *adapter;
} app_runos_addon_wddm_device;

static NTSTATUS app_runos_addon_wddm_create_device(HANDLE adapter, DXGKARG_CREATEDEVICE *args)
{
    app_runos_addon_wddm_device *device = ExAllocatePoolWithTag(NonPagedPool, sizeof(*device), 'DBVR');
    if (!device) return STATUS_INSUFFICIENT_RESOURCES;
    device->adapter = adapter;
    args->hDevice = device;
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_destroy_device(HANDLE device)
{
    ExFreePoolWithTag(device, 'DBVR');
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_create_context(HANDLE device, DXGKARG_CREATECONTEXT *args)
{
    DXGK_CONTEXTINFO *info = &args->ContextInfo;
    if (args->NodeOrdinal || args->EngineAffinity != 1) return STATUS_INVALID_PARAMETER;
    /* One engine. No per-context registers or private command buffer. */
    args->hContext = device;
    RtlZeroMemory(info, sizeof(*info));
    /* Segment set zero requests contiguous system memory from VidMm. */
    info->DmaBufferSize = ((app_runos_addon_wddm_device *)device)->adapter->dma_bytes;
    info->AllocationListSize = PAGE_SIZE / sizeof(DXGK_ALLOCATIONLIST);
    info->PatchLocationListSize = PAGE_SIZE / sizeof(D3DDDI_PATCHLOCATIONLIST);
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_destroy_context(HANDLE context)
{
    UNREFERENCED_PARAMETER(context);
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_open_allocation(HANDLE context, const DXGKARG_OPENALLOCATION *args)
{
    app_runos_addon_wddm_device *device = context;
    DXGKARGCB_GETHANDLEDATA lookup = {0};
    UINT i;
    lookup.Type = DXGK_HANDLE_ALLOCATION;
    for (i = 0; i < args->NumAllocations; ++i) {
        DXGK_OPENALLOCATIONINFO *item = &args->pOpenAllocation[i];
        lookup.hObject = item->hAllocation;
        item->hDeviceSpecificAllocation = device->adapter->kernel.DxgkCbGetHandleData(&lookup);
        if (!item->hDeviceSpecificAllocation) return STATUS_INVALID_HANDLE;
    }
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_close_allocation(HANDLE context, const DXGKARG_CLOSEALLOCATION *args)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(args);
    return STATUS_SUCCESS;
}
