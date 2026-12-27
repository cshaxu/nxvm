/* User-mode x86 DDI test. Only the pool boundary is substituted. */
#include <ntddk.h>
#include <dispmprt.h>

__declspec(dllimport) VOID __stdcall ExitProcess(UINT code);
#define CHECK(expr) do { if (!(expr)) ExitProcess(__LINE__); } while (0)

typedef struct app_runos_addon_wddm_adapter {
    ULONG capacity;
} app_runos_addon_wddm_adapter;

enum { queue_depth = 16 };
static ULONG pool[queue_depth * 3];
static BOOLEAN busy;

static PVOID reserve(SIZE_T bytes)
{
    CHECK(bytes <= sizeof(pool));
    if (busy) return NULL;
    busy = TRUE;
    return pool;
}

static VOID release(PVOID block)
{
    CHECK(block == pool && busy);
    busy = FALSE;
}

#define ExAllocatePoolWithTag(kind,bytes,tag) reserve(bytes)
#define ExFreePoolWithTag(block,tag) release(block)
#include "contract.h"
#include "allocation.h"
#include "queue.h"
#include "paging.h"
#include "present.h"

static VOID check_present(VOID)
{
    static app_runos_addon_wddm_surface src = {64, 32}, dst = {128, 48};
    static DXGK_ALLOCATIONLIST list[3];
    static D3DDDI_PATCHLOCATIONLIST patches[2];
    static DXGKARG_PRESENT present;
    static DXGKARG_PATCH patch;
    static app_runos_addon_wddm_upload packet;
    list[1].hDeviceSpecificAllocation = &src;
    list[1].SegmentId = 1;
    list[1].PhysicalAddress.LowPart = PAGE_SIZE;
    list[2].hDeviceSpecificAllocation = &dst;
    list[2].SegmentId = 1;
    list[2].PhysicalAddress.LowPart = 4 * PAGE_SIZE;
    present.Flags.Blt = 1;
    present.SrcRect.right = 32;
    present.SrcRect.bottom = 16;
    present.DstRect.left = 1;
    present.DstRect.right = 33;
    present.DstRect.top = 2;
    present.DstRect.bottom = 18;
    present.pAllocationList = list;
    present.pDmaBuffer = &packet;
    present.DmaSize = sizeof(packet);
    present.pPatchLocationListOut = patches;
    present.PatchLocationListOutSize = 1;
    CHECK(app_runos_addon_wddm_present(NULL, &present) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    present.PatchLocationListOutSize = 2;
    CHECK(app_runos_addon_wddm_present(NULL, &present) == STATUS_SUCCESS);
    CHECK(packet.operation == 4 && packet.bytes == 128 && packet.rows == 16);
    CHECK(packet.pitch == 512 && packet.source_pitch == 256);
    CHECK(packet.offset == 4 * PAGE_SIZE + 1028 && packet.source == PAGE_SIZE);
    list[1].PhysicalAddress.LowPart = 2 * PAGE_SIZE;
    patch.Flags.Paging = 1;
    CHECK(app_runos_addon_wddm_patch(NULL, &patch) == STATUS_SUCCESS);
    patch.Flags.Paging = 0;
    patch.Flags.Present = 1;
    patch.pPatchLocationList = patches;
    patch.PatchLocationListSize = patch.PatchLocationListSubmissionLength = 2;
    patch.pAllocationList = list;
    patch.AllocationListSize = 3;
    patch.pDmaBuffer = &packet;
    patch.DmaBufferSize = patch.DmaBufferSubmissionEndOffset = sizeof(packet);
    CHECK(app_runos_addon_wddm_patch(NULL, &patch) == STATUS_SUCCESS);
    CHECK(packet.offset == 4 * PAGE_SIZE + 1028 && packet.source == 2 * PAGE_SIZE);
    patch.Flags.Value = 0;
    CHECK(app_runos_addon_wddm_patch(NULL, &patch) == STATUS_SUCCESS);
    patches[1].PatchOffset = sizeof(packet) - 1;
    CHECK(app_runos_addon_wddm_patch(NULL, &patch) == STATUS_INVALID_PARAMETER);
}


static VOID check_render(VOID)
{
    static app_runos_addon_wddm_surface dst = {32, 16}, src = {64, 16};
    static DXGK_ALLOCATIONLIST list[2];
    static D3DDDI_PATCHLOCATIONLIST patches[2];
    static app_runos_addon_wddm_upload packet;
    static app_runos_addon_wddm_command cmd = {APP_RUNOS_WDDM_CLEAR, 0xffab0033, 4, 3, 2, 1, 8, 6};
    DXGKARG_RENDER fill = {&cmd, sizeof(cmd), &packet, sizeof(packet), NULL, 0, list, 1, NULL, 0, patches, 1};
    DXGKARG_RENDER copy = {&cmd, sizeof(cmd), &packet, sizeof(packet), NULL, 0, list, 2, NULL, 0, patches, 2};
    list[0].hDeviceSpecificAllocation = &dst;
    list[1].hDeviceSpecificAllocation = &src;
    CHECK(app_runos_addon_wddm_translate(&fill, &cmd) == STATUS_INVALID_PARAMETER);
    list[0].WriteOperation = 1;
    CHECK(app_runos_addon_wddm_translate(&fill, &cmd) == STATUS_SUCCESS);
    CHECK(packet.operation == 6 && packet.source == cmd.color && packet.pitch == 128);
    CHECK(patches[0].AllocationOffset == 400 && fill.pPatchLocationListOut == patches + 1);
    cmd.operation = APP_RUNOS_WDDM_COPY;
    cmd.source_width = cmd.width;
    cmd.source_height = cmd.height;
    cmd.source_x = 57;
    CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_INVALID_PARAMETER);
    CHECK(copy.pPatchLocationListOut == patches && copy.pDmaBuffer == &packet);
    cmd.source_x = 2;
    copy.DmaSize = sizeof(packet) - 1;
    CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    copy.DmaSize = sizeof(packet);
    CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_SUCCESS);
    CHECK(packet.operation == 4 && packet.source_pitch == 256 && packet.bytes == 32);
    CHECK(patches[1].AllocationOffset == 264 && copy.pPatchLocationListOut == patches + 2);
    copy.pPatchLocationListOut = patches;
    copy.pDmaBuffer = &packet;
    cmd.source_width = 63;
    CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_INVALID_PARAMETER);
    cmd.source_width = 4;
    CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_SUCCESS);
    CHECK(packet.operation == 7 && packet.bytes == (4u << 16 | 32u) && packet.rows == (6u << 16 | 6u));
}

static VOID check_paging(VOID)
{
    static app_runos_addon_wddm_adapter adapter = {16u << 20};
    static DXGKARG_BUILDPAGINGBUFFER request;
    static struct { MDL mdl; PFN_NUMBER pages[3]; } source;
    static app_runos_addon_wddm_upload packet;
    static app_runos_addon_wddm_upload pair[2];
    source.mdl.ByteCount = 3 * PAGE_SIZE;
    source.pages[0] = 10;
    source.pages[1] = 11;
    source.pages[2] = 5;
    request.Operation = DXGK_OPERATION_DISCARD_CONTENT;
    request.DiscardContent.SegmentId = 1;
    CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_SUCCESS);
    CHECK(!request.pDmaBuffer && !request.DmaSize);
    request.DiscardContent.SegmentId = 0;
    request.Operation = DXGK_OPERATION_TRANSFER;
    request.Transfer.Source.pMdl = &source.mdl;
    request.Transfer.Destination.SegmentId = 1;
    request.Transfer.TransferOffset = PAGE_SIZE;
    request.Transfer.TransferSize = 3 * PAGE_SIZE;
    request.pDmaBuffer = pair;
    request.DmaSize = sizeof(pair);
    CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_SUCCESS);
    CHECK(!request.DmaSize && pair[0].bytes == 2 * PAGE_SIZE && pair[1].bytes == PAGE_SIZE);
    CHECK(pair[1].offset == 3 * PAGE_SIZE && pair[1].source == 5 * PAGE_SIZE);
    request.MultipassOffset = 0;
    request.pDmaBuffer = &packet;
    request.DmaSize = sizeof(packet);
    CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    CHECK(packet.bytes == 2 * PAGE_SIZE && packet.source == 10 * PAGE_SIZE);
    CHECK(packet.offset == PAGE_SIZE && request.MultipassOffset == packet.bytes);
    request.pDmaBuffer = &packet;
    request.DmaSize = sizeof(packet);
    CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_SUCCESS);
    CHECK(packet.bytes == PAGE_SIZE && packet.offset == 3 * PAGE_SIZE && packet.source == 5 * PAGE_SIZE);
    request.pDmaBuffer = &packet;
    request.DmaSize = sizeof(packet);
    request.Transfer.MdlOffset = 1;
    CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_INVALID_PARAMETER);
    request.Transfer.MdlOffset = 0;
    request.Transfer.Destination.SegmentAddress.LowPart = adapter.capacity - PAGE_SIZE;
    CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_INVALID_PARAMETER);

    request.MultipassOffset = 0;
    request.Transfer.MdlOffset = 0;
    request.Transfer.Source.SegmentId = 1;
    request.Transfer.Source.SegmentAddress.QuadPart = 0;
    request.Transfer.Destination.SegmentId = 0;
    request.Transfer.Destination.pMdl = &source.mdl;
    CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    CHECK(packet.operation == 2 && packet.bytes == 2 * PAGE_SIZE && packet.source == 10 * PAGE_SIZE);
    request.MultipassOffset = 0;
    request.Fill.Destination.SegmentAddress.HighPart = 0;
    request.Operation = DXGK_OPERATION_FILL;
    request.Fill.Destination.SegmentId = 1;
    request.Fill.Destination.SegmentAddress.LowPart = adapter.capacity - PAGE_SIZE;
    request.Fill.FillSize = PAGE_SIZE;
    request.Fill.FillPattern = 0x10203040;
    request.pDmaBuffer = &packet;
    request.DmaSize = sizeof(packet);
    CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_SUCCESS);
    CHECK(packet.operation == 3 && packet.bytes == PAGE_SIZE && packet.source == 0x10203040);
    request.pDmaBuffer = &packet;
    request.DmaSize = sizeof(packet);
    request.Fill.FillSize += 4;
    CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_INVALID_PARAMETER);
}

static VOID check_queue(VOID)
{
    static app_runos_addon_wddm_queue queue;
    app_runos_addon_wddm_submission item = {PAGE_SIZE, MAXULONG, 1};
    UINT i;
    CHECK(app_runos_addon_wddm_reserve(&queue, 0) == STATUS_INVALID_PARAMETER);
    CHECK(app_runos_addon_wddm_reserve(&queue, MAXULONG) == STATUS_INVALID_PARAMETER);
    CHECK(app_runos_addon_wddm_reserve(&queue, 16) == STATUS_SUCCESS);
    for (i = 0; i < 16; ++i) {
        CHECK(app_runos_addon_wddm_enqueue(&queue, item));
        ++item.fence;
        item.physical += PAGE_SIZE;
    }
    CHECK(!app_runos_addon_wddm_enqueue(&queue, item));
    CHECK(!app_runos_addon_wddm_retire(&queue, 0));
    CHECK(app_runos_addon_wddm_retire(&queue, 1));
    CHECK(!app_runos_addon_wddm_retire(&queue, 1));
    CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    for (i = 0; i < 16; ++i) {
        CHECK(queue.entries[queue.head].physical == (i + 2u) * PAGE_SIZE);
        CHECK(app_runos_addon_wddm_retire(&queue, i + 2u));
    }
    CHECK(!queue.count && queue.completed == 15);
    queue.transfers = MAXULONG;
    item.packets = 2;
    CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    CHECK(app_runos_addon_wddm_retire(&queue, 0));
    CHECK(!queue.count && queue.completed == item.fence);
    item.packets = 0;
    ++item.fence;
    CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    CHECK(app_runos_addon_wddm_retire(&queue, 1) && !queue.count);
    item.packets = 1;
    CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    CHECK(app_runos_addon_wddm_request_preempt(&queue, 0));
    CHECK(!app_runos_addon_wddm_request_preempt(&queue, 1));
    CHECK(queue.count == 1 && queue.preemption == 0);
    CHECK(!app_runos_addon_wddm_enqueue(&queue, item));
    CHECK(app_runos_addon_wddm_retire(&queue, 2) && !queue.count);
    {
        ULONG completed = queue.completed;
        app_runos_addon_wddm_cancel(&queue);
        CHECK(app_runos_addon_wddm_enqueue(&queue, item));
        CHECK(app_runos_addon_wddm_request_preempt(&queue, 3));
        app_runos_addon_wddm_cancel(&queue);
        CHECK(!queue.preempting && !queue.transfers && !queue.count);
        CHECK(!app_runos_addon_wddm_retire(&queue, 1));
        CHECK(queue.completed == completed);
        CHECK(app_runos_addon_wddm_enqueue(&queue, item));
        CHECK(app_runos_addon_wddm_retire(&queue, 1));
    }
    app_runos_addon_wddm_release(&queue);
    CHECK(app_runos_addon_wddm_reserve(&queue, 1) == STATUS_SUCCESS);
    CHECK(app_runos_addon_wddm_request_preempt(&queue, 9) && !queue.count);
    app_runos_addon_wddm_release(&queue);
    CHECK(!busy && !queue.entries && !queue.limit);
}

VOID __stdcall entry(VOID)
{
    static app_runos_addon_wddm_adapter adapter = {16u << 20};
    static DXGKARG_GETSTANDARDALLOCATIONDRIVERDATA standard = {0};
    static D3DKMDT_SHADOWSURFACEDATA shadow = {1280, 649, D3DDDIFMT_X8R8G8B8};
    static app_runos_addon_wddm_surface data;
    static DXGKARG_CREATEALLOCATION create = {0};
    static DXGKARG_DESTROYALLOCATION destroy = {0};
    static DXGKARG_DESCRIBEALLOCATION describe = {0};
    static DXGK_ALLOCATIONINFO info = {0};
    standard.StandardAllocationType = D3DKMDT_STANDARDALLOCATION_SHADOWSURFACE;
    standard.pCreateShadowSurfaceData = &shadow;
    CHECK(app_runos_addon_wddm_standard(&adapter, &standard) == STATUS_SUCCESS);
    CHECK(standard.AllocationPrivateDriverDataSize == sizeof(data));
    standard.pAllocationPrivateDriverData = &data;
    CHECK(app_runos_addon_wddm_standard(&adapter, &standard) == STATUS_SUCCESS);
    CHECK(shadow.Pitch == 5120);
    create.NumAllocations = 1;
    create.pAllocationInfo = &info;
    info.pPrivateDriverData = &data;
    info.PrivateDriverDataSize = sizeof(data);
    CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    CHECK(info.Size == ROUND_TO_PAGES(5120u * 649u) && info.Flags.CpuVisible);
    describe.hAllocation = info.hAllocation;
    CHECK(app_runos_addon_wddm_describe(&adapter, &describe) == STATUS_SUCCESS);
    CHECK(describe.Width == 1280 && describe.Height == 649 && describe.Format == shadow.Format);
    CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INSUFFICIENT_RESOURCES);
    destroy.NumAllocations = 1;
    destroy.pAllocationList = &describe.hAllocation;
    CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS && !busy);
    data.width = MAXULONG;
    CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.width = 2048;
    data.height = 2049;
    CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.height = 2048;
    CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    CHECK(info.Size == adapter.capacity);
    destroy.pAllocationList = &info.hAllocation;
    CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS && !busy);
    check_render();
    check_queue();
    check_paging();
    check_present();
    ExitProcess(0);
}
