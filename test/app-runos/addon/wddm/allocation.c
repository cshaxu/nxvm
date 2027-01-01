/* User-mode x86 DDI test with local pool and register storage. */
#include <ntddk.h>
#include <dispmprt.h>

__declspec(dllimport) VOID __stdcall ExitProcess(UINT code);
#define APP_RUNOS_TEST_ADDON_WDDM_CHECK(expr) do { if (!(expr)) ExitProcess(__LINE__); } while (0)

typedef struct app_runos_addon_wddm_adapter {
    ULONG capacity, draw_revision, dma_bytes, mode;
    DXGKRNL_INTERFACE kernel;
} app_runos_addon_wddm_adapter;

enum { APP_RUNOS_TEST_ADDON_WDDM_QUEUE_DEPTH = 16 };
static ULONG app_runos_test_addon_wddm_pool[APP_RUNOS_TEST_ADDON_WDDM_QUEUE_DEPTH * 3];
static BOOLEAN app_runos_test_addon_wddm_busy;

static PVOID app_runos_test_addon_wddm_reserve(SIZE_T bytes)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(bytes <= sizeof(app_runos_test_addon_wddm_pool));
    if (app_runos_test_addon_wddm_busy) return NULL;
    app_runos_test_addon_wddm_busy = TRUE;
    return app_runos_test_addon_wddm_pool;
}

static VOID app_runos_test_addon_wddm_release(PVOID block)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(block == app_runos_test_addon_wddm_pool && app_runos_test_addon_wddm_busy);
    app_runos_test_addon_wddm_busy = FALSE;
}

#define ExAllocatePoolWithTag(kind,bytes,tag) app_runos_test_addon_wddm_reserve(bytes)
#define ExFreePoolWithTag(block,tag) app_runos_test_addon_wddm_release(block)
#include "contract.h"
#include "allocation.h"
#undef READ_REGISTER_ULONG
#define READ_REGISTER_ULONG(address) (*(address))
#undef WRITE_REGISTER_ULONG
#define WRITE_REGISTER_ULONG(address, value) (*(address) = (value))
#include "queue.h"
#include "paging.h"
#include "device.h"
#include "present.h"

static VOID app_runos_test_addon_wddm_scaled_present(DXGK_ALLOCATIONLIST *list)
{
    static app_runos_addon_wddm_adapter adapter = {16u << 20, APP_RUNOS_BOARD_FOG_REVISION};
    static app_runos_addon_wddm_device device = {&adapter};
    static const RECT visible[] = {{0, 3, 9, 12}, {9, 3, 33, 12}};
    static struct {
        app_runos_board_packet packet;
        app_runos_board_stretch_clip clip;
    } dma;
    static DXGKARG_PRESENT present;
    static D3DDDI_PATCHLOCATIONLIST patches[2];
    present.Flags.Blt = 1;
    present.SrcRect.left = 2;
    present.SrcRect.right = 44;
    present.SrcRect.bottom = 24;
    present.DstRect.right = 33;
    present.DstRect.bottom = 18;
    present.pAllocationList = list;
    present.pDmaBuffer = &dma;
    present.DmaSize = sizeof(dma.packet);
    present.pPatchLocationListOut = patches;
    present.PatchLocationListOutSize = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &present) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(dma.packet.operation == APP_RUNOS_BOARD_STRETCH &&
        dma.packet.bytes == ((42u << 16) | 132) && dma.packet.rows == ((24u << 16) | 18));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(present.pDmaBuffer == &dma.clip && patches[1].AllocationOffset == 8);

    present.DstRect.left = -2;
    present.DstRect.top = -2;
    present.SubRectCnt = ARRAYSIZE(visible);
    present.pDstSubRects = visible;
    present.pDmaBuffer = &dma;
    present.pPatchLocationListOut = patches;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &present) == STATUS_NOT_SUPPORTED);
    adapter.draw_revision = APP_RUNOS_BOARD_STRETCH_CLIP_REVISION;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &present) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!present.MultipassOffset && present.pDmaBuffer == &dma);
    present.DmaSize = sizeof(dma);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &present) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(present.MultipassOffset == 1 && present.pDmaBuffer == &dma + 1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(dma.clip.width == 35 && dma.clip.height == 20 && dma.clip.x == 2 && dma.clip.y == 5);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(patches[0].AllocationOffset == 3 * 512 && patches[1].AllocationOffset == 8);
    present.pDmaBuffer = &dma;
    present.pPatchLocationListOut = patches;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &present) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(dma.clip.x == 11 && dma.clip.y == 5 &&
        patches[0].AllocationOffset == 3 * 512 + 36 && patches[1].AllocationOffset == 8);
    present.DstRect.right = 32;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &present) == STATUS_INVALID_PARAMETER);
}

static VOID app_runos_test_addon_wddm_check_present(VOID)
{
    static app_runos_addon_wddm_surface src = {64, 32, D3DDDIFMT_X8R8G8B8}, dst = {128, 48, D3DDDIFMT_X8R8G8B8};
    static DXGK_ALLOCATIONLIST list[3];
    static D3DDDI_PATCHLOCATIONLIST patches[2];
    static DXGKARG_PRESENT present;
    static DXGKARG_PATCH patch;
    static app_runos_board_packet packet;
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
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(NULL, &present) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    present.PatchLocationListOutSize = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(NULL, &present) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.operation == 4 && packet.bytes == 128 && packet.rows == 16);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.pitch == 512 && packet.source_pitch == 256);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.offset == 4 * PAGE_SIZE + 1028 && packet.source == PAGE_SIZE);
    list[1].PhysicalAddress.LowPart = 2 * PAGE_SIZE;
    patch.Flags.Paging = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_patch(NULL, &patch) == STATUS_SUCCESS);
    patch.Flags.Paging = 0;
    patch.Flags.Present = 1;
    patch.pPatchLocationList = patches;
    patch.PatchLocationListSize = patch.PatchLocationListSubmissionLength = 2;
    patch.pAllocationList = list;
    patch.AllocationListSize = 3;
    patch.pDmaBuffer = &packet;
    patch.DmaBufferSize = patch.DmaBufferSubmissionEndOffset = sizeof(packet);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_patch(NULL, &patch) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.offset == 4 * PAGE_SIZE + 1028 && packet.source == 2 * PAGE_SIZE);
    patch.Flags.Value = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_patch(NULL, &patch) == STATUS_SUCCESS);
    patches[1].PatchOffset = sizeof(packet) - 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_patch(NULL, &patch) == STATUS_INVALID_PARAMETER);
    app_runos_test_addon_wddm_scaled_present(list);
}


static VOID app_runos_test_addon_wddm_check_render(VOID)
{
    static app_runos_addon_wddm_surface dst = {32, 16, D3DDDIFMT_X8R8G8B8}, src = {64, 16, D3DDDIFMT_X8R8G8B8};
    static DXGK_ALLOCATIONLIST list[2];
    static D3DDDI_PATCHLOCATIONLIST patches[2];
    static app_runos_board_packet packet;
    static struct { app_runos_board_packet header; app_runos_board_strip strip; } dma;
    static app_runos_addon_wddm_command cmd = {APP_RUNOS_ADDON_WDDM_CLEAR, 0xffab0033, 4, 3, 2, 1, 8, 6};
    DXGKARG_RENDER fill = {&cmd, sizeof(cmd), &packet, sizeof(packet), NULL, 0, list, 1, NULL, 0, patches, 1};
    DXGKARG_RENDER copy = {&cmd, sizeof(cmd), &packet, sizeof(packet), NULL, 0, list, 2, NULL, 0, patches, 2};
    DXGKARG_RENDER solid = {&cmd, sizeof(cmd) + APP_RUNOS_BOARD_COMPACT_BYTES,
        &dma, sizeof(dma), NULL, 0, list, 1, NULL, 0, patches, 1};
    DXGKARG_RENDER sampled = {&cmd, sizeof(cmd) + APP_RUNOS_BOARD_COMPACT_BYTES,
        &dma, sizeof(dma), NULL, 0, list, 2, NULL, 0, patches, 2};
    list[0].hDeviceSpecificAllocation = &dst;
    list[1].hDeviceSpecificAllocation = &src;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&fill, &cmd) == STATUS_INVALID_PARAMETER);
    list[0].WriteOperation = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&fill, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.operation == 6 && packet.source == cmd.color && packet.pitch == 128);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(patches[0].AllocationOffset == 400 && fill.pPatchLocationListOut == patches + 1);
    cmd.operation = APP_RUNOS_ADDON_WDDM_DRAW;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&sampled, &cmd) == STATUS_INVALID_PARAMETER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&solid, &cmd) == STATUS_SUCCESS);
    packet = dma.header;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.operation == APP_RUNOS_BOARD_DRAW && !packet.source && !packet.source_pitch);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.bytes == cmd.width * 4 && packet.rows == cmd.height);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(solid.pPatchLocationListOut == patches + 1);
    cmd.source_width = cmd.width;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&sampled, &cmd) == STATUS_INVALID_PARAMETER);
    cmd.operation = APP_RUNOS_ADDON_WDDM_COPY;
    cmd.source_height = cmd.height;
    cmd.source_x = 57;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_INVALID_PARAMETER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(copy.pPatchLocationListOut == patches && copy.pDmaBuffer == &packet);
    cmd.source_x = 2;
    copy.DmaSize = sizeof(packet) - 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    copy.DmaSize = sizeof(packet);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.operation == 4 && packet.source_pitch == 256 && packet.bytes == 32);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(patches[1].AllocationOffset == 264 && copy.pPatchLocationListOut == patches + 2);
    copy.pPatchLocationListOut = patches;
    copy.pDmaBuffer = &packet;
    {
        DXGKARG_RENDER linear = copy;
        cmd.operation = APP_RUNOS_ADDON_WDDM_LINEAR;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&linear, &cmd) == STATUS_SUCCESS);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.operation == APP_RUNOS_BOARD_LINEAR);
        linear.pPatchLocationListOut = patches;
        linear.pDmaBuffer = &packet;
        cmd.operation = APP_RUNOS_ADDON_WDDM_LINEAR_XRGB;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&linear, &cmd) == STATUS_SUCCESS);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.operation == APP_RUNOS_BOARD_LINEAR_XRGB);
        cmd.operation = APP_RUNOS_ADDON_WDDM_COPY;
    }
    cmd.source_width = 63;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_INVALID_PARAMETER);
    cmd.source_width = 4;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.operation == 7 && packet.bytes == (4u << 16 | 32u) && packet.rows == (6u << 16 | 6u));
}

static VOID app_runos_test_addon_wddm_check_depth(VOID)
{
    static app_runos_addon_wddm_surface dst = {32, 16, D3DDDIFMT_X8R8G8B8}, depth = {33, 16, D3DDDIFMT_D16};
    static DXGK_ALLOCATIONLIST list[2];
    static D3DDDI_PATCHLOCATIONLIST patches[2];
    static struct { app_runos_board_packet packet; app_runos_board_strip strip; } dma;
    static app_runos_addon_wddm_command cmd = {APP_RUNOS_ADDON_WDDM_DRAW, 0, 0, 0, 0, 0, 32, 16};
    DXGKARG_RENDER draw = {&cmd, sizeof(cmd) + APP_RUNOS_BOARD_COMPACT_BYTES, &dma,
        sizeof(dma), NULL, 0, list, 2, NULL, 0, patches, 2};
    DXGKARG_RENDER wide = {&cmd, sizeof(cmd) + APP_RUNOS_BOARD_EXTENDED_BYTES, &dma,
        sizeof(dma), NULL, 0, list, 2, NULL, 0, patches, 2};
        list[0].hDeviceSpecificAllocation = &dst;
    list[0].WriteOperation = 1;
    list[1].hDeviceSpecificAllocation = &depth;
    list[1].SegmentId = 1;
    list[1].PhysicalAddress.LowPart = PAGE_SIZE;
    dma.strip.state.depth_func = 4;
    dma.strip.state.depth_write = 1;
    dma.strip.state.depth_offset = MAXULONG;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_INVALID_PARAMETER);
    list[1].WriteOperation = 1;
    ++cmd.height;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_INVALID_PARAMETER);
    --cmd.height;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(dma.strip.state.depth_offset == PAGE_SIZE &&
        dma.strip.state.depth_pitch == 68 && patches[1].AllocationIndex == 1);
    dma.strip.stencil.d24s8 = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&wide, &cmd) == STATUS_INVALID_PARAMETER);
    depth.format = D3DDDIFMT_D24S8;
    list[1].WriteOperation = dma.strip.state.depth_write = 0;
    dma.strip.stencil.enabled = dma.strip.stencil.write_mask = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&wide, &cmd) == STATUS_INVALID_PARAMETER);
    list[1].WriteOperation = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&wide, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(dma.strip.state.depth_pitch == 132);
    depth.format = D3DDDIFMT_D16;
    cmd.operation = APP_RUNOS_ADDON_WDDM_CLEAR;
    cmd.x = cmd.y = 1;
    cmd.height = 1;
    draw.pDmaBuffer = &dma;
    draw.pPatchLocationListOut = patches;
    draw.AllocationListSize = 1;
    ++draw.pAllocationList;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(dma.packet.operation == APP_RUNOS_BOARD_CLEAR_D16 &&
        dma.packet.offset == PAGE_SIZE + 70 && dma.packet.bytes == 64 && dma.packet.pitch == 68);
    draw.pDmaBuffer = &dma;
    draw.pPatchLocationListOut = patches;
    cmd.operation = APP_RUNOS_ADDON_WDDM_CLEAR_STENCIL;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_INVALID_PARAMETER);
    depth.format = D3DDDIFMT_D24S8;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(dma.packet.operation == APP_RUNOS_BOARD_CLEAR_STENCIL &&
        dma.packet.offset == PAGE_SIZE + 136 && dma.packet.bytes == 128 && dma.packet.pitch == 132);
}

static VOID app_runos_test_addon_wddm_check_textures(VOID)
{
    static app_runos_addon_wddm_surface dst = {32, 16, D3DDDIFMT_X8R8G8B8}, src = {64, 16, D3DDDIFMT_X8R8G8B8};
    static DXGK_ALLOCATIONLIST list[3];
    static D3DDDI_PATCHLOCATIONLIST patches[3];
    static struct { app_runos_board_packet packet; app_runos_board_strip strip; } dma;
    static app_runos_addon_wddm_command cmd = {APP_RUNOS_ADDON_WDDM_DRAW, 0, 0, 0, 0, 0, 32, 16};
    DXGKARG_RENDER draw = {&cmd, sizeof(cmd) + sizeof(dma.strip), &dma, sizeof(dma), NULL, 0, list, 2, NULL, 0, patches, 2};
    app_runos_board_texture *last = &dma.strip.textures[14];
    list[0].hDeviceSpecificAllocation = &dst;
    list[0].WriteOperation = 1;
    list[1].hDeviceSpecificAllocation = &src;
    last->width = 65;
    last->height = 16;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_INVALID_PARAMETER);
    last->width = 64;
    dma.strip.textures[0] = *last;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_INVALID_PARAMETER);
    draw.AllocationListSize = 3;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    draw.PatchLocationListOutSize = 3;
    list[2] = list[1];
    list[2].SegmentId = 1;
    list[2].PhysicalAddress.LowPart = 2 * PAGE_SIZE;
    last->offset = last->pitch = dma.strip.textures[0].offset = MAXULONG;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(draw.pPatchLocationListOut == patches + 3);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(patches[2].AllocationIndex == 2);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(patches[2].PatchOffset == (UINT)((PUCHAR)last - (PUCHAR)&dma));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!dma.strip.textures[0].offset);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(last->offset == 2 * PAGE_SIZE && last->pitch == 256 && last->xrgb);
    /* Two views of the same ARGB surface disagree only about alpha. */
    src.format = D3DDDIFMT_A8R8G8B8;
    last->xrgb = 1;
    dma.strip.textures[0].xrgb = 0;
    draw.pDmaBuffer = &dma;
    draw.pPatchLocationListOut = patches;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!dma.strip.textures[0].xrgb && last->xrgb);
    src.format = D3DDDIFMT_L8;
    draw.pDmaBuffer = &dma;
    draw.pPatchLocationListOut = patches;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&draw, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(last->pitch == 64 && last->xrgb == APP_RUNOS_BOARD_L8 &&
        dma.strip.textures[0].xrgb == APP_RUNOS_BOARD_L8);
}

static VOID app_runos_test_addon_wddm_check_luma(VOID)
{
    static app_runos_addon_wddm_surface src = {7, 4, D3DDDIFMT_L8}, dst = {5, 3, D3DDDIFMT_X8R8G8B8};
    static DXGK_ALLOCATIONLIST list[2];
    static D3DDDI_PATCHLOCATIONLIST patches[2];
    static app_runos_board_packet packet;
    static app_runos_addon_wddm_command cmd = {APP_RUNOS_ADDON_WDDM_COPY, 0, 2, 1, 4, 2, 3, 2, 3, 2};
    DXGKARG_RENDER copy = {&cmd, sizeof(cmd), &packet, sizeof(packet), NULL, 0, list, 2, NULL, 0, patches, 2};
    list[0].hDeviceSpecificAllocation = &dst;
    list[0].WriteOperation = 1;
    list[1].hDeviceSpecificAllocation = &src;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_INVALID_PARAMETER);
    dst.format = D3DDDIFMT_L8;
    ++cmd.source_x;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_INVALID_PARAMETER);
    --cmd.source_x;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.bytes == 3 && packet.pitch == 8 && packet.source_pitch == 8 &&
        patches[0].AllocationOffset == 10 && patches[1].AllocationOffset == 20);
    copy.pDmaBuffer = &packet;
    copy.pPatchLocationListOut = patches;
    dst.format = D3DDDIFMT_R5G6B5;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_INVALID_PARAMETER);
    src.format = dst.format;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.bytes == 6 && packet.pitch == 12 && packet.source_pitch == 16 &&
        patches[0].AllocationOffset == 16 && patches[1].AllocationOffset == 40);
    copy.pDmaBuffer = &packet;
    copy.pPatchLocationListOut = patches;
    copy.AllocationListSize = 1;
    cmd.operation = APP_RUNOS_ADDON_WDDM_CLEAR;
    cmd.color = 0xfff88008u;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.operation == APP_RUNOS_BOARD_CLEAR_D16 &&
        packet.source == 0xfc01 && packet.bytes == 6 && packet.pitch == 12);
    copy.AllocationListSize = 2;
    cmd.operation = APP_RUNOS_ADDON_WDDM_COPY;
    src.width = dst.width = 16;
    src.height = dst.height = 12;
    src.format = dst.format = D3DDDIFMT_DXT5;
    copy.pDmaBuffer = &packet;
    copy.pPatchLocationListOut = patches;
    cmd.x = cmd.y = cmd.source_y = 4;
    cmd.source_x = 7;
    cmd.width = cmd.source_width = 8;
    cmd.height = cmd.source_height = 4;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_INVALID_PARAMETER);
    ++cmd.source_x;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_translate(&copy, &cmd) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.bytes == 32 && packet.rows == 1 && packet.pitch == 64 &&
        patches[0].AllocationOffset == 80 && patches[1].AllocationOffset == 96);
}

static VOID app_runos_test_addon_wddm_check_paging(VOID)
{
    static app_runos_addon_wddm_adapter adapter = {16u << 20};
    static DXGKARG_BUILDPAGINGBUFFER request;
    static struct { MDL mdl; PFN_NUMBER pages[3]; } source;
    static app_runos_board_packet packet;
    static app_runos_board_packet pair[2];
    source.mdl.ByteCount = 3 * PAGE_SIZE;
    source.pages[0] = 10;
    source.pages[1] = 11;
    source.pages[2] = 5;
    request.Operation = DXGK_OPERATION_DISCARD_CONTENT;
    request.DiscardContent.SegmentId = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!request.pDmaBuffer && !request.DmaSize);
    request.DiscardContent.SegmentId = 0;
    request.Operation = DXGK_OPERATION_TRANSFER;
    request.Transfer.Source.pMdl = &source.mdl;
    request.Transfer.Destination.SegmentId = 1;
    request.Transfer.TransferOffset = PAGE_SIZE;
    request.Transfer.TransferSize = 3 * PAGE_SIZE;
    request.pDmaBuffer = pair;
    request.DmaSize = sizeof(pair);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!request.DmaSize && pair[0].bytes == 2 * PAGE_SIZE && pair[1].bytes == PAGE_SIZE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(pair[1].offset == 3 * PAGE_SIZE && pair[1].source == 5 * PAGE_SIZE);
    request.MultipassOffset = 0;
    request.pDmaBuffer = &packet;
    request.DmaSize = sizeof(packet);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.bytes == 2 * PAGE_SIZE && packet.source == 10 * PAGE_SIZE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.offset == PAGE_SIZE && request.MultipassOffset == packet.bytes);
    request.pDmaBuffer = &packet;
    request.DmaSize = sizeof(packet);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.bytes == PAGE_SIZE && packet.offset == 3 * PAGE_SIZE && packet.source == 5 * PAGE_SIZE);
    request.pDmaBuffer = &packet;
    request.DmaSize = sizeof(packet);
    request.Transfer.MdlOffset = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_INVALID_PARAMETER);
    request.Transfer.MdlOffset = 0;
    request.Transfer.Destination.SegmentAddress.LowPart = adapter.capacity - PAGE_SIZE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_INVALID_PARAMETER);

    request.MultipassOffset = 0;
    request.Transfer.MdlOffset = 0;
    request.Transfer.Source.SegmentId = 1;
    request.Transfer.Source.SegmentAddress.QuadPart = 0;
    request.Transfer.Destination.SegmentId = 0;
    request.Transfer.Destination.pMdl = &source.mdl;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.operation == 2 && packet.bytes == 2 * PAGE_SIZE && packet.source == 10 * PAGE_SIZE);
    request.MultipassOffset = 0;
    request.Fill.Destination.SegmentAddress.HighPart = 0;
    request.Operation = DXGK_OPERATION_FILL;
    request.Fill.Destination.SegmentId = 1;
    request.Fill.Destination.SegmentAddress.LowPart = adapter.capacity - PAGE_SIZE;
    request.Fill.FillSize = PAGE_SIZE;
    request.Fill.FillPattern = 0x10203040;
    request.pDmaBuffer = &packet;
    request.DmaSize = sizeof(packet);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet.operation == 3 && packet.bytes == PAGE_SIZE && packet.source == 0x10203040);
    request.pDmaBuffer = &packet;
    request.DmaSize = sizeof(packet);
    request.Fill.FillSize += 4;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_paging(&adapter, &request) == STATUS_INVALID_PARAMETER);
}

static VOID app_runos_test_addon_wddm_check_queue(VOID)
{
    static app_runos_addon_wddm_queue queue;
    app_runos_addon_wddm_submission item = {PAGE_SIZE, MAXULONG, 1};
    UINT i;
    static ULONG regs[APP_RUNOS_BOARD_PACKED_NEXT + 1];
    ULONG serial;
    app_runos_addon_wddm_issue(regs, &item, TRUE, FALSE);
    app_runos_addon_wddm_issue(regs, &item, TRUE, TRUE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(regs[APP_RUNOS_BOARD_PACKED_SUBMIT] == PAGE_SIZE + 1 &&
        regs[APP_RUNOS_BOARD_PACKED_NEXT] == PAGE_SIZE + 1 &&
        !regs[APP_RUNOS_BOARD_PACKET_COUNT] && !regs[APP_RUNOS_BOARD_NEXT_COUNT]);
    app_runos_addon_wddm_issue(regs, &item, FALSE, FALSE);
    item.physical += sizeof(app_runos_board_packet);
    app_runos_addon_wddm_issue(regs, &item, TRUE, TRUE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(regs[APP_RUNOS_BOARD_PACKET_COUNT] == 1 &&
        regs[APP_RUNOS_BOARD_SUBMIT] == PAGE_SIZE && regs[APP_RUNOS_BOARD_NEXT_COUNT] == 1 &&
        regs[APP_RUNOS_BOARD_NEXT_SUBMIT] == item.physical);
    item.physical = PAGE_SIZE;
    regs[APP_RUNOS_BOARD_PENDING] = APP_RUNOS_BOARD_COMPLETE | APP_RUNOS_BOARD_VIEWPORT;
    regs[APP_RUNOS_BOARD_MASK] = APP_RUNOS_BOARD_COMPLETE;
    regs[APP_RUNOS_BOARD_FENCE] = APP_RUNOS_BOARD_SERIAL_MAX + 2u;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_read_irq(regs, FALSE, &serial) ==
        APP_RUNOS_BOARD_COMPLETE && serial == APP_RUNOS_BOARD_SERIAL_MAX + 2u);
    regs[APP_RUNOS_BOARD_IRQ_SNAPSHOT] = APP_RUNOS_BOARD_SNAPSHOT_VALID;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_read_irq(regs, TRUE, &serial) && !serial);
    regs[APP_RUNOS_BOARD_IRQ_SNAPSHOT] |= APP_RUNOS_BOARD_COMPLETE | APP_RUNOS_BOARD_VSYNC;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_read_irq(regs, TRUE, &serial) ==
        (APP_RUNOS_BOARD_COMPLETE | APP_RUNOS_BOARD_VSYNC) && serial == APP_RUNOS_BOARD_SERIAL_MAX + 2u);
    regs[APP_RUNOS_BOARD_FENCE] = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_read_irq(regs, TRUE, &serial) && !serial);
    regs[APP_RUNOS_BOARD_IRQ_SNAPSHOT] |= APP_RUNOS_BOARD_SERIAL_MAX << APP_RUNOS_BOARD_SERIAL_SHIFT;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_read_irq(regs, TRUE, &serial) &&
        serial == APP_RUNOS_BOARD_SERIAL_MAX);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_reserve(&queue, 0) == STATUS_INVALID_PARAMETER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_reserve(&queue, MAXULONG) == STATUS_INVALID_PARAMETER);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_reserve(&queue, 16) == STATUS_SUCCESS);
    for (i = 0; i < 16; ++i) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_enqueue(&queue, item));
        ++item.fence;
        item.physical += PAGE_SIZE;
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_enqueue(&queue, item));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_retire(&queue, 0));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_retire(&queue, 1));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_retire(&queue, 1));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    for (i = 0; i < 16; ++i) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(queue.entries[queue.head].physical == (i + 2u) * PAGE_SIZE);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_retire(&queue, i + 2u));
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!queue.count && queue.completed == 15);
    queue.transfers = MAXULONG;
    item.packets = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_retire(&queue, 0));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!queue.count && queue.completed == item.fence);
    item.packets = 0;
    ++item.fence;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_retire(&queue, 1) && !queue.count);
    item.packets = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_request_preempt(&queue, 0));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_request_preempt(&queue, 1));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(queue.count == 1 && queue.preemption == 0);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_enqueue(&queue, item));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_retire(&queue, 2) && !queue.count);
    {
        ULONG completed = queue.completed;
        app_runos_addon_wddm_cancel(&queue);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_enqueue(&queue, item));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_request_preempt(&queue, 3));
        app_runos_addon_wddm_cancel(&queue);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!queue.preempting && !queue.transfers && !queue.count);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_addon_wddm_retire(&queue, 1));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(queue.completed == completed);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_enqueue(&queue, item));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_retire(&queue, 1));
    }
    for (i = 0; i < 3; ++i) {
        ++item.fence;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_enqueue(&queue, item));
    }
    queue.issued = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_request_preempt(&queue, 7));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(queue.count == 2 && !app_runos_addon_wddm_retire(&queue, 3));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_retire(&queue, 2) && queue.issued == 1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_retire(&queue, 3) && !queue.issued && !queue.count);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(queue.completed == item.fence - 1);
    app_runos_addon_wddm_release(&queue);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_reserve(&queue, 1) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_request_preempt(&queue, 9) && !queue.count);
    app_runos_addon_wddm_release(&queue);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_test_addon_wddm_busy && !queue.entries && !queue.limit);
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
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_standard(&adapter, &standard) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(standard.AllocationPrivateDriverDataSize == sizeof(data));
    standard.pAllocationPrivateDriverData = &data;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_standard(&adapter, &standard) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(shadow.Pitch == 5120);
    create.NumAllocations = 1;
    create.pAllocationInfo = &info;
    info.pPrivateDriverData = &data;
    info.PrivateDriverDataSize = sizeof(data);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(info.Size == ROUND_TO_PAGES(5120u * 649u) && info.Flags.CpuVisible);
    describe.hAllocation = info.hAllocation;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_describe(&adapter, &describe) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(describe.Width == 1280 && describe.Height == 649 && describe.Format == shadow.Format);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INSUFFICIENT_RESOURCES);
    destroy.NumAllocations = 1;
    destroy.pAllocationList = &describe.hAllocation;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS && !app_runos_test_addon_wddm_busy);
    data.width = MAXULONG;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.width = 2048;
    data.height = 2049;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.height = 2048;
    data.shared = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(info.Size == adapter.capacity && !info.Flags.CpuVisible);
    destroy.pAllocationList = &info.hAllocation;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS && !app_runos_test_addon_wddm_busy);
    data.format = D3DDDIFMT_DXT1;
    data.shared = 0;
    adapter.draw_revision = APP_RUNOS_BOARD_LUMA_REVISION;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_NOT_SUPPORTED);
    adapter.draw_revision = APP_RUNOS_BOARD_BC_REVISION;
    --data.width;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_NOT_SUPPORTED);
    ++data.width;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(info.Size == 512u * 512u * 8u && info.Flags.CpuVisible);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS);
    data.width = data.height = 128;
    data.extra_levels = 7;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_NOT_SUPPORTED);
    adapter.draw_revision = APP_RUNOS_BOARD_MIP_REVISION;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(info.Size == 12288 && app_runos_addon_wddm_sample_view(&data, 0) ==
        (APP_RUNOS_BOARD_BC1 | (7u << 4)));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS);
    ++data.extra_levels;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.cube = 1;
    --data.extra_levels;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_NOT_SUPPORTED);
    adapter.draw_revision = APP_RUNOS_BOARD_CUBE_REVISION;
    data.height = 64;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.height = 128;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    /* 10936 bytes per face, one page rounding for all six. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(info.Size == 17 * PAGE_SIZE && app_runos_addon_wddm_sample_view(&data, 0) ==
        (APP_RUNOS_BOARD_BC1 | APP_RUNOS_BOARD_CUBE | (7u << 4)));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS);
    data.width = data.height = 2048;
    data.format = D3DDDIFMT_A8R8G8B8;
    data.extra_levels = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.cube = 0;
    data.width = data.height = 4;
    data.extra_levels = 8;
    data.volume_depth = 256;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_NOT_SUPPORTED);
    adapter.draw_revision = APP_RUNOS_BOARD_VOLUME_REVISION;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    /* 16384 + 2048 + 508 bytes including every slice of the seven 1x1 levels. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(info.Size == 5 * PAGE_SIZE &&
        app_runos_addon_wddm_sample_view(&data, 0) == ((256u << 8) | (8u << 4)));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS);
    data.volume_depth = 257;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.volume_depth = data.width = data.height = 256;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.volume_depth = 0;
    data.extra_levels = 0;
    data.width = 3;
    data.height = 513;
    data.format = D3DDDIFMT_V8U8;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_NOT_SUPPORTED);
    adapter.draw_revision = APP_RUNOS_BOARD_FORMAT_REVISION;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(info.Size == 2 * PAGE_SIZE &&
        app_runos_addon_wddm_sample_view(&data, 0) == APP_RUNOS_BOARD_V8U8);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS);
    data.height = 3;
    data.cube = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.format = D3DDDIFMT_V16U16;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_NOT_SUPPORTED);
    adapter.draw_revision = APP_RUNOS_BOARD_RG16_REVISION;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_INVALID_PARAMETER);
    data.cube = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_sample_view(&data, 0) == APP_RUNOS_BOARD_V16U16);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS);
    data.cube = 1;
    data.format = D3DDDIFMT_Q8W8V8U8;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_allocate(&adapter, &create) == STATUS_SUCCESS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_sample_view(&data, 0) ==
        (APP_RUNOS_BOARD_Q8W8V8U8 | APP_RUNOS_BOARD_CUBE));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_free(&adapter, &destroy) == STATUS_SUCCESS);
    {
        static DXGKARG_PRESENT flip;
        static DXGK_ALLOCATIONLIST list[DXGK_PRESENT_MAX_INDEX + 1];
        static app_runos_addon_wddm_surface page = {640, 480, D3DDDIFMT_DXT1};
        static app_runos_addon_wddm_device device = {&adapter};
        adapter.draw_revision = APP_RUNOS_BOARD_FLIP_REVISION;
        adapter.mode = (32u << 24) | (480u << 12) | 640;
        list[DXGK_PRESENT_SOURCE_INDEX].hDeviceSpecificAllocation = &page;
        flip.Flags.Flip = 1;
        flip.pAllocationList = list;
        flip.FlipInterval = D3DDDI_FLIPINTERVAL_ONE;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &flip) == STATUS_INVALID_PARAMETER);
        page.format = D3DDDIFMT_R5G6B5;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &flip) == STATUS_INVALID_PARAMETER);
        adapter.mode = (16u << 24) | (480u << 12) | 640;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &flip) == STATUS_SUCCESS);
        adapter.mode = (32u << 24) | (480u << 12) | 640;
        page.format = D3DDDIFMT_X8R8G8B8;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &flip) == STATUS_SUCCESS);
        flip.Flags.FlipWithNoWait = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &flip) == STATUS_SUCCESS);
        flip.Flags.Blt = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &flip) == STATUS_NOT_SUPPORTED);
        flip.Flags.Blt = 0;
        flip.FlipInterval = D3DDDI_FLIPINTERVAL_TWO;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &flip) == STATUS_NOT_SUPPORTED);
        flip.FlipInterval = D3DDDI_FLIPINTERVAL_ONE;
        --page.height;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_addon_wddm_present(&device, &flip) == STATUS_INVALID_PARAMETER);
    }
    app_runos_test_addon_wddm_check_render();
    app_runos_test_addon_wddm_check_depth();
    app_runos_test_addon_wddm_check_textures();
    app_runos_test_addon_wddm_check_queue();
    app_runos_test_addon_wddm_check_luma();
    app_runos_test_addon_wddm_check_paging();
    app_runos_test_addon_wddm_check_present();
    ExitProcess(0);
}
