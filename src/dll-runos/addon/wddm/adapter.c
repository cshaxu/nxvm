#include <ntddk.h>
#include <dispmprt.h>
#include "contract.h"
#include "queue.h"
#include "../winnt/viewport.h"

enum {
    DLL_RUNOS_ADDON_WDDM_DMA = DLL_RUNOS_BOARD_COMPLETE | DLL_RUNOS_BOARD_FAULT
};

/* Vista 1.0, one adapter and one virtual connector. */
typedef struct dll_runos_addon_wddm_adapter {
    DXGKRNL_INTERFACE kernel;
    PULONG control, ports;
    ULONG mode, origin, interrupt_mask;
    volatile LONG viewport_pending;
    volatile ULONG monitor_current, monitor_target;
    PHYSICAL_ADDRESS framebuffer;
    ULONG aperture, capacity, dma_bytes, draw_revision, queue_depth;
    dll_runos_addon_wddm_queue queue;
} dll_runos_addon_wddm_adapter;

static NTSTATUS dll_runos_addon_wddm_add(PDEVICE_OBJECT physical, PVOID *context)
{
    dll_runos_addon_wddm_adapter *adapter;
    UNREFERENCED_PARAMETER(physical);
    adapter = ExAllocatePoolWithTag(NonPagedPool, sizeof(*adapter), 'DBVR');
    if (!adapter) return STATUS_INSUFFICIENT_RESOURCES;
    RtlZeroMemory(adapter, sizeof(*adapter));
    *context = adapter;
    return STATUS_SUCCESS;
}

static NTSTATUS dll_runos_addon_wddm_remove(PVOID context)
{
    ExFreePoolWithTag(context, 'DBVR');
    return STATUS_SUCCESS;
}

static NTSTATUS dll_runos_addon_wddm_stop(PVOID context)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    PVOID page = (PVOID)adapter->control;
    WRITE_PORT_ULONG(adapter->ports, 0);
    WRITE_REGISTER_ULONG(adapter->control, 0);
    adapter->control = NULL;
    dll_runos_addon_wddm_release(&adapter->queue);
    return adapter->kernel.DxgkCbUnmapMemory(adapter->kernel.DeviceHandle, page);
}

/* Win32_VideoController reads the adapter software key. Publish usable
 * VRAM, not the rounded PCI BAR size. Inventory is optional for scanout. */
static void dll_runos_addon_wddm_inventory(PUNICODE_STRING path, ULONG capacity)
{
    UNICODE_STRING name = RTL_CONSTANT_STRING(L"HardwareInformation.MemorySize");
    OBJECT_ATTRIBUTES attributes;
    HANDLE key;
    InitializeObjectAttributes(&attributes, path, OBJ_KERNEL_HANDLE | OBJ_CASE_INSENSITIVE, NULL, NULL);
    if (NT_SUCCESS(ZwOpenKey(&key, KEY_SET_VALUE, &attributes))) {
        ZwSetValueKey(key, &name, 0, REG_DWORD, &capacity, sizeof(capacity));
        ZwClose(key);
    }
}

static NTSTATUS dll_runos_addon_wddm_start(PVOID context, PDXGK_START_INFO start,
    PDXGKRNL_INTERFACE kernel, PULONG sources, PULONG children)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    DXGK_DEVICE_INFO info;
    PHYSICAL_ADDRESS control = {0};
    PVOID page;
    NTSTATUS status;
    ULONG i;
    status = kernel->DxgkCbGetDeviceInformation(kernel->DeviceHandle, &info);
    if (!NT_SUCCESS(status)) return status;
    adapter->mode = adapter->origin = 0;
    adapter->viewport_pending = 0;
    adapter->monitor_current = adapter->monitor_target = 0;
    adapter->aperture = 0;
    adapter->ports = NULL;
    for (i = 0; i < info.TranslatedResourceList->Count; ++i) {
        PCM_PARTIAL_RESOURCE_LIST list = &info.TranslatedResourceList->List[i].PartialResourceList;
        ULONG j;
        for (j = 0; j < list->Count; ++j) {
            PCM_PARTIAL_RESOURCE_DESCRIPTOR item = &list->PartialDescriptors[j];
            if (item->Type == CmResourceTypePort && item->u.Port.Length == 16)
                adapter->ports = (PULONG)(ULONG_PTR)item->u.Port.Start.LowPart;
            if (item->Type != CmResourceTypeMemory) continue;
            if (item->u.Memory.Length == PAGE_SIZE) control = item->u.Memory.Start;
            if (item->Flags & CM_RESOURCE_MEMORY_PREFETCHABLE) {
                adapter->framebuffer = item->u.Memory.Start;
                adapter->aperture = item->u.Memory.Length;
            }
        }
    }
    if (!adapter->ports || !control.QuadPart || !adapter->aperture) return STATUS_DEVICE_CONFIGURATION_ERROR;
    status = kernel->DxgkCbMapMemory(kernel->DeviceHandle, control, PAGE_SIZE,
        FALSE, FALSE, MmNonCached, &page);
    if (!NT_SUCCESS(status)) return status;
    adapter->kernel = *kernel;
    adapter->control = page;
    WRITE_REGISTER_ULONG(adapter->control, DLL_RUNOS_BOARD_PROTOCOL);
    if (READ_REGISTER_ULONG(adapter->control) != (DLL_RUNOS_BOARD_ACTIVE | DLL_RUNOS_BOARD_PROTOCOL)) {
        dll_runos_addon_wddm_stop(adapter);
        return STATUS_DEVICE_PROTOCOL_ERROR;
    }
    adapter->dma_bytes = READ_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_DMA_LIMIT);
    if (adapter->dma_bytes >= DLL_RUNOS_BOARD_DMA_BYTES) adapter->dma_bytes = DLL_RUNOS_BOARD_DMA_BYTES;
    else if (adapter->dma_bytes >= DLL_RUNOS_BOARD_SHORT_DMA_BYTES) adapter->dma_bytes = DLL_RUNOS_BOARD_SHORT_DMA_BYTES;
    else if (adapter->dma_bytes >= DLL_RUNOS_BOARD_DRAW_BYTES) adapter->dma_bytes = DLL_RUNOS_BOARD_DRAW_BYTES;
    else adapter->dma_bytes = adapter->dma_bytes >= 3 * PAGE_SIZE ? 3 * PAGE_SIZE : PAGE_SIZE;
    adapter->draw_revision = READ_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_DRAW_VERSION);
    adapter->queue_depth = READ_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_QUEUE_DEPTH) == 2 ? 2 : 1;
    adapter->capacity = READ_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_CAPACITY);
    if (!adapter->capacity || adapter->capacity > adapter->aperture) {
        dll_runos_addon_wddm_stop(adapter);
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    }
    status = dll_runos_addon_wddm_reserve(&adapter->queue, start->RequiredDmaQueueEntry);
    if (!NT_SUCCESS(status)) {
        dll_runos_addon_wddm_stop(adapter);
        return status;
    }
    dll_runos_addon_wddm_inventory(&info.DeviceRegistryPath, adapter->capacity);
    adapter->interrupt_mask = DLL_RUNOS_ADDON_WDDM_DMA | DLL_RUNOS_BOARD_VIEWPORT;
    WRITE_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_MASK, adapter->interrupt_mask);
    *sources = 1;
    *children = 1;
    return STATUS_SUCCESS;
}

static NTSTATUS dll_runos_addon_wddm_children(PVOID context, PDXGK_CHILD_DESCRIPTOR children, ULONG bytes)
{
    UNREFERENCED_PARAMETER(context);
    if (bytes < 2 * sizeof(*children)) return STATUS_BUFFER_TOO_SMALL;
    RtlZeroMemory(children, bytes);
    children->ChildDeviceType = TypeVideoOutput;
    children->ChildUid = 1;
    children->ChildCapabilities.HpdAwareness = HpdAwarenessInterruptible;
    children->ChildCapabilities.Type.VideoOutput.InterfaceTechnology = D3DKMDT_VOT_DVI;
    children->ChildCapabilities.Type.VideoOutput.MonitorOrientationAwareness = D3DKMDT_MOA_NONE;
    return STATUS_SUCCESS;
}

static NTSTATUS dll_runos_addon_wddm_status(PVOID context, PDXGK_CHILD_STATUS child, BOOLEAN observe)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(observe);
    if (child->ChildUid != 1 || child->Type != StatusConnection) return STATUS_NOT_SUPPORTED;
    child->HotPlug.Connected = TRUE;
    return STATUS_SUCCESS;
}

static NTSTATUS dll_runos_addon_wddm_query(HANDLE context, const DXGKARG_QUERYADAPTERINFO *request)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    DXGK_DRIVERCAPS *caps = request->pOutputData;
    DXGK_QUERYSEGMENTOUT *segments = request->pOutputData;
    DXGK_SEGMENTDESCRIPTOR *local;
    switch (request->Type) {
    case DXGKQAITYPE_UMDRIVERPRIVATE: {
        dll_runos_addon_wddm_info *info = request->pOutputData;
        if (request->OutputDataSize != sizeof(*info)) return STATUS_INVALID_PARAMETER;
        /* Older hosts retain Basic scanout. The draw revision covers
         * instructions as well as the maximum packet layout. */
        static const UINT versions[] = {
            DLL_RUNOS_ADDON_WDDM_DEPTH_ABI, DLL_RUNOS_ADDON_WDDM_RASTER_ABI,
            DLL_RUNOS_ADDON_WDDM_LINEAR_ABI, DLL_RUNOS_ADDON_WDDM_BIAS_ABI,
            DLL_RUNOS_ADDON_WDDM_STENCIL_ABI, DLL_RUNOS_ADDON_WDDM_LUMA_ABI, DLL_RUNOS_ADDON_WDDM_BC_ABI,
            DLL_RUNOS_ADDON_WDDM_GAMMA_ABI, DLL_RUNOS_ADDON_WDDM_MIP_ABI, DLL_RUNOS_ADDON_WDDM_CUBE_ABI,
            DLL_RUNOS_ADDON_WDDM_VOLUME_ABI, DLL_RUNOS_ADDON_WDDM_FORMAT_ABI, DLL_RUNOS_ADDON_WDDM_OUTPUT_ABI,
            DLL_RUNOS_ADDON_WDDM_RG16_ABI, DLL_RUNOS_ADDON_WDDM_BLEND_ABI, DLL_RUNOS_ADDON_WDDM_FACTOR_ABI,
            DLL_RUNOS_ADDON_WDDM_RGB565_ABI, DLL_RUNOS_ADDON_WDDM_BATCH_ABI,
            DLL_RUNOS_ADDON_WDDM_MESH_ABI, DLL_RUNOS_ADDON_WDDM_COPY_ABI,
            DLL_RUNOS_ADDON_WDDM_FILTER_ABI, DLL_RUNOS_ADDON_WDDM_LONG_ABI,
            DLL_RUNOS_ADDON_WDDM_MESH_FACTOR_ABI
        };
        C_ASSERT(ARRAYSIZE(versions) == DLL_RUNOS_BOARD_DRAW_REVISION - DLL_RUNOS_BOARD_DEPTH_REVISION + 1);
        ULONG revision = min(adapter->draw_revision, DLL_RUNOS_BOARD_DRAW_REVISION);
        info->version = revision < DLL_RUNOS_BOARD_DEPTH_REVISION ? 0 :
            versions[revision - DLL_RUNOS_BOARD_DEPTH_REVISION];
        info->capacity = adapter->capacity;
        return STATUS_SUCCESS;
    }
    case DXGKQAITYPE_DRIVERCAPS:
        if (request->OutputDataSize < sizeof(*caps)) return STATUS_BUFFER_TOO_SMALL;
        RtlZeroMemory(caps, sizeof(*caps));
#if DXGKDDI_INTERFACE_VERSION >= DXGKDDI_INTERFACE_VERSION_WIN7
        /* The Win7 runtime requires an explicit WDDM 1.0 version. */
        caps->WDDMVersion = DXGKDDI_WDDMv1;
        caps->PresentationCaps.AlignmentShift = 2;
#endif
        if (adapter->draw_revision >= DLL_RUNOS_BOARD_GAMMA_REVISION)
            caps->GammaRampCaps.Gamma_Rgb256x3x16 = 1;
        caps->HighestAcceptableAddress.LowPart = MAXULONG;
        if (adapter->draw_revision >= DLL_RUNOS_BOARD_FLIP_REVISION) {
            caps->FlipCaps.FlipOnVSyncMmIo = 1;
            caps->FlipCaps.FlipImmediateMmIo = 1;
            caps->MaxQueuedFlipOnVSync = 1;
        }
        caps->MaxAllocationListSlotId = DXGK_PRESENT_MAX_INDEX;
        caps->SchedulingCaps.MultiEngineAware = 1;
        caps->PresentationCaps.NoScreenToScreenBlt = 1;
        caps->PresentationCaps.NoOverlapScreenBlt = 1;
        caps->GpuEngineTopology.NbAsymetricProcessingNodes = 1;
        return STATUS_SUCCESS;
    case DXGKQAITYPE_QUERYSEGMENT:
        if (request->OutputDataSize < sizeof(*segments)) return STATUS_BUFFER_TOO_SMALL;
        local = segments->pSegmentDescriptor;
        segments->NbSegment = 1;
        if (!local) return STATUS_SUCCESS;
        RtlZeroMemory(local, sizeof(*local));
        local->CpuTranslatedAddress = adapter->framebuffer;
        local->Size = adapter->capacity;
        local->CommitLimit = adapter->capacity;
        local->Flags.CpuVisible = 1;
        segments->PagingBufferSegmentId = 0;
        segments->PagingBufferSize = PAGE_SIZE;
        segments->PagingBufferPrivateDataSize = 0;
        return STATUS_SUCCESS;
    default:
        return STATUS_NOT_SUPPORTED;
    }
}

#include "submit.h"

static BOOLEAN dll_runos_addon_wddm_interrupt(PVOID context, ULONG message)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    DXGKARGCB_NOTIFY_INTERRUPT_DATA event = {0};
    ULONG causes, fence = 0;
    UNREFERENCED_PARAMETER(message);
    if (!adapter->control) return FALSE;
    causes = READ_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_PENDING) & READ_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_MASK);
    if (!causes) return FALSE;
    if (causes & DLL_RUNOS_BOARD_VSYNC) {
        event.InterruptType = DXGK_INTERRUPT_CRTC_VSYNC;
        event.CrtcVsync.VidPnTargetId = 1;
        event.CrtcVsync.PhysicalAddress.LowPart = READ_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_SCANOUT);
        adapter->kernel.DxgkCbNotifyInterrupt(adapter->kernel.DeviceHandle, &event);
        RtlZeroMemory(&event, sizeof(event));
    }
    /* Acknowledgement can promote and complete the posted DMA. */
    if (causes & DLL_RUNOS_BOARD_COMPLETE)
        fence = READ_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_FENCE);
    WRITE_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_PENDING, causes);
    if (causes & DLL_RUNOS_BOARD_VIEWPORT) InterlockedExchange(&adapter->viewport_pending, 1);
    if (!(causes & DLL_RUNOS_ADDON_WDDM_DMA) || !adapter->queue.count) {
        adapter->kernel.DxgkCbQueueDpc(adapter->kernel.DeviceHandle);
        return TRUE;
    }
    if (!(causes & DLL_RUNOS_BOARD_FAULT) && dll_runos_addon_wddm_retire(&adapter->queue, fence)) {
        event.InterruptType = DXGK_INTERRUPT_DMA_COMPLETED;
        event.DmaCompleted.SubmissionFenceId = adapter->queue.completed;
        adapter->kernel.DxgkCbNotifyInterrupt(adapter->kernel.DeviceHandle, &event);
        if (adapter->queue.preempting && !adapter->queue.count)
            dll_runos_addon_wddm_notify_preempt(adapter);
        else if (adapter->queue.count)
            dll_runos_addon_wddm_kick(adapter);
    } else {
        event.InterruptType = DXGK_INTERRUPT_DMA_FAULTED;
        event.DmaFaulted.FaultedFenceId = adapter->queue.entries[adapter->queue.head].fence;
        event.DmaFaulted.Status = STATUS_DEVICE_DATA_ERROR;
        adapter->kernel.DxgkCbNotifyInterrupt(adapter->kernel.DeviceHandle, &event);
    }
    adapter->kernel.DxgkCbQueueDpc(adapter->kernel.DeviceHandle);
    return TRUE;
}

#include "mode.h"

static VOID dll_runos_addon_wddm_dpc(PVOID context)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    if (InterlockedExchange(&adapter->viewport_pending, 0) &&
        !dll_runos_addon_wddm_reuse_monitor(adapter)) {
        /* The host replaces the virtual monitor timing at the end of
         * a resize. Retire the cached mode list before notifying the
         * interactive session. Keep the adapter and source intact. */
        DXGK_CHILD_STATUS child = {0};
        child.Type = StatusConnection;
        child.ChildUid = 1;
        adapter->kernel.DxgkCbIndicateChildStatus(adapter->kernel.DeviceHandle, &child);
        child.HotPlug.Connected = TRUE;
        adapter->kernel.DxgkCbIndicateChildStatus(adapter->kernel.DeviceHandle, &child);
    }
    adapter->kernel.DxgkCbNotifyDpc(adapter->kernel.DeviceHandle);
}

static NTSTATUS dll_runos_addon_wddm_fence(HANDLE context, DXGKARG_QUERYCURRENTFENCE *query)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    query->CurrentFence = adapter->queue.completed;
    return STATUS_SUCCESS;
}

static NTSTATUS dll_runos_addon_wddm_restart(HANDLE context)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    WRITE_REGISTER_ULONG(adapter->control, DLL_RUNOS_BOARD_PROTOCOL);
    if (READ_REGISTER_ULONG(adapter->control) != (DLL_RUNOS_BOARD_ACTIVE | DLL_RUNOS_BOARD_PROTOCOL)) return STATUS_DEVICE_PROTOCOL_ERROR;
    WRITE_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_MASK, adapter->interrupt_mask);
    return STATUS_SUCCESS;
}

static NTSTATUS dll_runos_addon_wddm_power(PVOID context, ULONG uid, DEVICE_POWER_STATE state, POWER_ACTION action)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    UNREFERENCED_PARAMETER(action);
    if (uid != MAXULONG && uid != 1) return STATUS_INVALID_PARAMETER;
    if (uid == MAXULONG) {
        if (state == PowerDeviceD0) {
            NTSTATUS status = dll_runos_addon_wddm_restart(adapter);
            if (!NT_SUCCESS(status)) return status;
        } else {
            if (adapter->queue.count) return STATUS_DEVICE_BUSY;
            WRITE_REGISTER_ULONG(adapter->control + DLL_RUNOS_BOARD_MASK, 0);
        }
    }
    dll_runos_addon_wddm_program(adapter, state == PowerDeviceD0 ? adapter->mode : 0, adapter->origin);
    return STATUS_SUCCESS;
}

static BOOLEAN dll_runos_addon_wddm_quiesce(PVOID context)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    WRITE_REGISTER_ULONG(adapter->control, 0);
    dll_runos_addon_wddm_cancel(&adapter->queue);
    return TRUE;
}

static NTSTATUS dll_runos_addon_wddm_timeout(HANDLE context)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    BOOLEAN stopped;
    return adapter->kernel.DxgkCbSynchronizeExecution(adapter->kernel.DeviceHandle,
        dll_runos_addon_wddm_quiesce, adapter, 0, &stopped);
}

static VOID dll_runos_addon_wddm_reset(PVOID context)
{
    dll_runos_addon_wddm_adapter *adapter = context;
    if (!adapter->control) return;
    WRITE_REGISTER_ULONG(adapter->control, 0);
    WRITE_PORT_ULONG(adapter->ports, 0);
}

/* The fixed output has no DDC channel. VidPN advertises its timings. */
static NTSTATUS dll_runos_addon_wddm_descriptor(PVOID context, ULONG child,
    PDXGK_DEVICE_DESCRIPTOR request)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(request);
    return child == 1 ? STATUS_MONITOR_NO_DESCRIPTOR : STATUS_INVALID_PARAMETER;
}

static NTSTATUS dll_runos_addon_wddm_dispatch(PVOID context, ULONG source,
    PVIDEO_REQUEST_PACKET request)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(source);
    UNREFERENCED_PARAMETER(request);
    return STATUS_NOT_SUPPORTED;
}

static NTSTATUS dll_runos_addon_wddm_interface(PVOID context, PQUERY_INTERFACE request)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(request);
    return STATUS_NOT_SUPPORTED;
}

static NTSTATUS dll_runos_addon_wddm_acpi(PVOID context, DXGK_EVENT_TYPE type,
    ULONG event, PVOID argument, PULONG flags)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(type);
    UNREFERENCED_PARAMETER(event);
    UNREFERENCED_PARAMETER(argument);
    *flags = 0;
    return STATUS_NOT_SUPPORTED;
}

#include "paging.h"
#include "allocation.h"
#include "device.h"
#include "present.h"
#include "output.h"

static NTSTATUS dll_runos_addon_wddm_one(const dll_runos_addon_wddm_device *device,
    DXGKARG_RENDER *args, dll_runos_addon_wddm_command command)
{
    NTSTATUS status;
    const UINT extra = args->CommandLength - sizeof(command);
    if ((command.operation == DLL_RUNOS_ADDON_WDDM_LINEAR || command.operation == DLL_RUNOS_ADDON_WDDM_LINEAR_XRGB) &&
        device->adapter->draw_revision < DLL_RUNOS_BOARD_LINEAR_REVISION) return STATUS_NOT_SUPPORTED;
    if (command.operation == DLL_RUNOS_ADDON_WDDM_DRAW) {
        if (extra != DLL_RUNOS_ADDON_WDDM_DRAW_BYTES && extra != DLL_RUNOS_BOARD_EXTENDED_BYTES &&
            extra != DLL_RUNOS_BOARD_WIDE_BYTES && extra != sizeof(dll_runos_board_strip) &&
            (device->adapter->draw_revision < DLL_RUNOS_BOARD_BATCH_REVISION || !dll_runos_board_batch_count(extra)) &&
            (device->adapter->draw_revision < DLL_RUNOS_BOARD_MESH_REVISION || !dll_runos_board_mesh_length(extra)))
            return STATUS_INVALID_PARAMETER;
    } else if (extra) return STATUS_INVALID_PARAMETER;
    if (args->DmaSize < sizeof(dll_runos_board_packet) + extra)
        return STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER;
    if (!extra) return dll_runos_addon_wddm_translate(args, &command);
    __try {
        RtlCopyMemory((PUCHAR)args->pDmaBuffer + sizeof(dll_runos_board_packet),
            (const BYTE *)args->pCommand + sizeof(command), extra);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return GetExceptionCode();
    }
    if (dll_runos_board_mesh_length(extra) && !dll_runos_board_mesh_valid(
            (const dll_runos_board_strip *)((PUCHAR)args->pDmaBuffer + sizeof(dll_runos_board_packet)), extra))
        return STATUS_INVALID_PARAMETER;
    /* Relocate the immutable DMA copy, including sparse texture sources. */
    status = dll_runos_addon_wddm_translate(args, &command);
    if (!NT_SUCCESS(status)) return status;
    args->pDmaBuffer = (PUCHAR)args->pDmaBuffer + extra;
    return STATUS_SUCCESS;
}

/* A list shares destination slot zero. Translate each immutable header
 * with its own source pair, then rebase patch locations to the DMA list. */
static NTSTATUS dll_runos_addon_wddm_render(HANDLE context, DXGKARG_RENDER *args)
{
    const dll_runos_addon_wddm_device *device = context;
    dll_runos_board_list list = {DLL_RUNOS_BOARD_PROTOCOL, sizeof(list), DLL_RUNOS_BOARD_DRAW_LIST};
    PUCHAR base = args->pDmaBuffer;
    UINT offset = 0, i = 0, used = sizeof(list);
    UINT transfer = 0;
    C_ASSERT(sizeof(list) == sizeof(dll_runos_board_packet));
    while (offset < args->CommandLength) {
        dll_runos_addon_wddm_command cmd;
        DXGK_ALLOCATIONLIST pair[2];
        D3DDDI_PATCHLOCATIONLIST *fix;
        UINT source, bytes;
        NTSTATUS status;
        if (args->CommandLength - offset < sizeof(cmd)) return STATUS_INVALID_PARAMETER;
        __try {
            RtlCopyMemory(&cmd, (PUCHAR)args->pCommand + offset, sizeof(cmd));
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return GetExceptionCode();
        }
        if (!offset && cmd.operation != DLL_RUNOS_ADDON_WDDM_LIST) {
            if (args->CommandLength == sizeof(cmd) || (cmd.operation != DLL_RUNOS_ADDON_WDDM_COPY &&
                cmd.operation != DLL_RUNOS_ADDON_WDDM_LINEAR))
                return dll_runos_addon_wddm_one(device, args, cmd);
            if (args->AllocationListSize != 2 || args->CommandLength % sizeof(cmd) ||
                args->CommandLength / sizeof(cmd) > DLL_RUNOS_BOARD_LIST_LIMIT) return STATUS_INVALID_PARAMETER;
            if (cmd.operation == DLL_RUNOS_ADDON_WDDM_LINEAR) {
                if (device->adapter->draw_revision < DLL_RUNOS_BOARD_FILTER_LIST_REVISION)
                    return STATUS_NOT_SUPPORTED;
                transfer = DLL_RUNOS_BOARD_LINEAR;
            } else {
                transfer = DLL_RUNOS_BOARD_BLIT;
                used = 0;
            }
        }
        if (i >= (UINT)(device->adapter->draw_revision >= DLL_RUNOS_BOARD_LONG_LIST_REVISION
                ? DLL_RUNOS_BOARD_LONG_LIMIT : DLL_RUNOS_BOARD_LIST_LIMIT)) return STATUS_INVALID_PARAMETER;
        if (transfer) {
            if (dll_runos_addon_wddm_operation(&cmd) != transfer)
                return STATUS_INVALID_PARAMETER;
            source = 1;
            bytes = 0;
        } else {
            source = cmd.color >> 16;
            bytes = cmd.color & 0xffffu;
            if (device->adapter->draw_revision < DLL_RUNOS_BOARD_LIST_REVISION ||
                cmd.operation != DLL_RUNOS_ADDON_WDDM_LIST ||
                source >= args->AllocationListSize || (source != 0) != (cmd.source_width != 0) ||
                !bytes || bytes > args->CommandLength - offset - sizeof(cmd))
                return STATUS_INVALID_PARAMETER;
            cmd.operation = DLL_RUNOS_ADDON_WDDM_DRAW;
        }
        if (used > args->DmaSize) return STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER;
        pair[0] = args->pAllocationList[0];
        if (source) pair[1] = args->pAllocationList[source];
        {
            DXGKARG_RENDER single = {(PUCHAR)args->pCommand + offset, sizeof(cmd) + bytes};
            single.pPatchLocationListOut = args->pPatchLocationListOut;
            single.PatchLocationListOutSize = args->PatchLocationListOutSize;
            single.pAllocationList = pair;
            single.AllocationListSize = source ? 2 : 1;
            single.pDmaBuffer = base + used;
            single.DmaSize = args->DmaSize - used;
            cmd.color = 0;
            status = dll_runos_addon_wddm_one(device, &single, cmd);
            if (!NT_SUCCESS(status)) return status;
            for (fix = args->pPatchLocationListOut; fix != single.pPatchLocationListOut; ++fix) {
                if (fix->AllocationIndex) fix->AllocationIndex = source;
                fix->PatchOffset += used;
            }
            args->PatchLocationListOutSize -= (UINT)(fix - args->pPatchLocationListOut);
            args->pPatchLocationListOut = fix;
        }
        list.length[i % DLL_RUNOS_BOARD_LIST_LIMIT] |= (1u + bytes / sizeof(dll_runos_board_packet))
            << (i < DLL_RUNOS_BOARD_LIST_LIMIT ? 0 : 16);
        ++i;
        used += sizeof(dll_runos_board_packet) + bytes;
        offset += sizeof(cmd) + bytes;
    }
    if (!i) return STATUS_INVALID_PARAMETER;
    if (transfer != DLL_RUNOS_BOARD_BLIT) RtlCopyMemory(base, &list, sizeof(list));
    args->pDmaBuffer = base + used;
    return STATUS_SUCCESS;
}

static VOID dll_runos_addon_wddm_unload(VOID)
{
}

NTSTATUS DriverEntry(PDRIVER_OBJECT driver, PUNICODE_STRING registry)
{
    DRIVER_INITIALIZATION_DATA ddi = {0};
    ddi.DxgkDdiSetPointerPosition = dll_runos_addon_wddm_position;
    ddi.DxgkDdiSetPointerShape = dll_runos_addon_wddm_shape;
    ddi.DxgkDdiEscape = dll_runos_addon_wddm_escape;
    ddi.DxgkDdiCollectDbgInfo = dll_runos_addon_wddm_collect;
    ddi.DxgkDdiRecommendFunctionalVidPn = dll_runos_addon_wddm_recommend;
    ddi.DxgkDdiRecommendVidPnTopology = dll_runos_addon_wddm_topology;
    ddi.DxgkDdiGetScanLine = dll_runos_addon_wddm_scanline;
    ddi.DxgkDdiControlInterrupt = dll_runos_addon_wddm_control_interrupt;
    ddi.DxgkDdiRender = dll_runos_addon_wddm_render;
    ddi.DxgkDdiSetPalette = dll_runos_addon_wddm_palette;
    ddi.Version = DXGKDDI_INTERFACE_VERSION;
    ddi.DxgkDdiAddDevice = dll_runos_addon_wddm_add;
    ddi.DxgkDdiStartDevice = dll_runos_addon_wddm_start;
    ddi.DxgkDdiStopDevice = dll_runos_addon_wddm_stop;
    ddi.DxgkDdiRemoveDevice = dll_runos_addon_wddm_remove;
    ddi.DxgkDdiQueryChildRelations = dll_runos_addon_wddm_children;
    ddi.DxgkDdiQueryChildStatus = dll_runos_addon_wddm_status;
    ddi.DxgkDdiQueryDeviceDescriptor = dll_runos_addon_wddm_descriptor;
    ddi.DxgkDdiDispatchIoRequest = dll_runos_addon_wddm_dispatch;
    ddi.DxgkDdiQueryInterface = dll_runos_addon_wddm_interface;
    ddi.DxgkDdiNotifyAcpiEvent = dll_runos_addon_wddm_acpi;
    ddi.DxgkDdiGetStandardAllocationDriverData = dll_runos_addon_wddm_standard;
    ddi.DxgkDdiCreateDevice = dll_runos_addon_wddm_create_device;
    ddi.DxgkDdiDestroyDevice = dll_runos_addon_wddm_destroy_device;
    ddi.DxgkDdiCreateContext = dll_runos_addon_wddm_create_context;
    ddi.DxgkDdiDestroyContext = dll_runos_addon_wddm_destroy_context;
    ddi.DxgkDdiOpenAllocation = dll_runos_addon_wddm_open_allocation;
    ddi.DxgkDdiCloseAllocation = dll_runos_addon_wddm_close_allocation;
    ddi.DxgkDdiCreateAllocation = dll_runos_addon_wddm_allocate;
    ddi.DxgkDdiDestroyAllocation = dll_runos_addon_wddm_free;
    ddi.DxgkDdiDescribeAllocation = dll_runos_addon_wddm_describe;
    ddi.DxgkDdiQueryAdapterInfo = dll_runos_addon_wddm_query;
    ddi.DxgkDdiInterruptRoutine = dll_runos_addon_wddm_interrupt;
    ddi.DxgkDdiDpcRoutine = dll_runos_addon_wddm_dpc;
    ddi.DxgkDdiBuildPagingBuffer = dll_runos_addon_wddm_paging;
    ddi.DxgkDdiPreemptCommand = dll_runos_addon_wddm_preempt;
    ddi.DxgkDdiPatch = dll_runos_addon_wddm_patch;
    ddi.DxgkDdiPresent = dll_runos_addon_wddm_present;
    ddi.DxgkDdiSubmitCommand = dll_runos_addon_wddm_submit;
    ddi.DxgkDdiQueryCurrentFence = dll_runos_addon_wddm_fence;
    ddi.DxgkDdiIsSupportedVidPn = dll_runos_addon_wddm_supported;
    ddi.DxgkDdiEnumVidPnCofuncModality = dll_runos_addon_wddm_enum;
    ddi.DxgkDdiRecommendMonitorModes = dll_runos_addon_wddm_monitor;
    ddi.DxgkDdiUpdateActiveVidPnPresentPath = dll_runos_addon_wddm_update;
#if DXGKDDI_INTERFACE_VERSION >= DXGKDDI_INTERFACE_VERSION_WIN7
    ddi.DxgkDdiQueryVidPnHWCapability = dll_runos_addon_wddm_capability;
#endif
    ddi.DxgkDdiCommitVidPn = dll_runos_addon_wddm_commit;
    ddi.DxgkDdiSetVidPnSourceAddress = dll_runos_addon_wddm_address;
    ddi.DxgkDdiSetVidPnSourceVisibility = dll_runos_addon_wddm_visibility;
    ddi.DxgkDdiSetPowerState = dll_runos_addon_wddm_power;
    ddi.DxgkDdiResetFromTimeout = dll_runos_addon_wddm_timeout;
    ddi.DxgkDdiRestartFromTimeout = dll_runos_addon_wddm_restart;
    ddi.DxgkDdiResetDevice = dll_runos_addon_wddm_reset;
    ddi.DxgkDdiUnload = dll_runos_addon_wddm_unload;
    dll_runos_addon_winnt_attach(driver);
    return DxgkInitialize(driver, registry, &ddi);
}
