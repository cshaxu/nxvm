/* x86 UMD ABI tests. No kernel device or display installation required. */
#include <windows.h>
#include <d3d9.h>
#include <d3dumddi.h>
#include "contract.h"
#include "program.h"

#define APP_RUNOS_TEST_ADDON_WDDM_CHECK(expr) do { if (!(expr)) ExitProcess(__LINE__); } while (0)

static HRESULT APIENTRY app_runos_test_addon_wddm_query(HANDLE handle, const D3DDDICB_QUERYADAPTERINFO *args)
{
    app_runos_addon_wddm_info *info = args->pPrivateDriverData;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(handle && args->PrivateDriverDataSize == sizeof(*info));
    info->version = *(const BYTE *)handle;
    info->capacity = 16u << 20;
    return S_OK;
}

static BYTE app_runos_test_addon_wddm_buffer[APP_RUNOS_BOARD_DMA_BYTES];
static UINT app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
static D3DDDI_ALLOCATIONLIST app_runos_test_addon_wddm_allocations[3];
static UINT app_runos_test_addon_wddm_submitted;
static UINT app_runos_test_addon_wddm_copies = 1;

static HRESULT APIENTRY app_runos_test_addon_wddm_submit(HANDLE handle, D3DDDICB_RENDER *args)
{
    const app_runos_addon_wddm_command *cmd = (const app_runos_addon_wddm_command *)app_runos_test_addon_wddm_buffer;
    const app_runos_board_strip *strip = (const app_runos_board_strip *)(cmd + 1);
    const D3DDDI_ALLOCATIONLIST *list = app_runos_test_addon_wddm_allocations;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(handle && list[0].Value == 1);
    if (cmd->operation == APP_RUNOS_ADDON_WDDM_LIST && args->NumAllocations == 1) {
        UINT bytes = app_runos_board_mesh_bytes(3 * 16 * 3);
        const app_runos_addon_wddm_command *next = (const app_runos_addon_wddm_command *)
            ((const BYTE *)strip + bytes);
        const UINT *vectors = (const UINT *)((const BYTE *)strip + APP_RUNOS_BOARD_COMPACT_BYTES);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->CommandLength == 2 * sizeof(*cmd) + bytes + APP_RUNOS_BOARD_WIDE_BYTES);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd->color == bytes && app_runos_board_mesh_valid(strip, bytes));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[0][0][0] == 3 && strip->inputs[0][0][1] == 16);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[0][0][2] == 0x80402010u);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!vectors[15 * 4] && vectors[(3 * 16 + 15) * 4] == 0xbf800000 &&
            !vectors[(6 * 16 + 15) * 4]);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(next->operation == cmd->operation && next->color == APP_RUNOS_BOARD_WIDE_BYTES);
    } else if (cmd->operation == APP_RUNOS_ADDON_WDDM_LIST) {
        UINT stride = sizeof(*cmd) + (cmd->color & 0xffffu);
        const app_runos_addon_wddm_command *next;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->NumAllocations == 2 && args->CommandLength == 2 * stride);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(list[0].hAllocation == 18 && list[1].hAllocation == 19);
        next = (const app_runos_addon_wddm_command *)(app_runos_test_addon_wddm_buffer + stride);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(next->operation == cmd->operation && next->color == cmd->color &&
            (cmd->color >> 16) == 1);
    } else if (cmd->operation == APP_RUNOS_ADDON_WDDM_MARKER) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->NumAllocations == 1 && list[0].hAllocation == 17);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->CommandLength == sizeof(*cmd));
    } else if (cmd->operation == APP_RUNOS_ADDON_WDDM_LINEAR) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->CommandLength == 2 * sizeof(*cmd) && args->NumAllocations == 2);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(list[0].hAllocation == 21 && list[1].hAllocation == 17);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd[1].operation == cmd->operation && cmd->source_width == 64 &&
            cmd->width == 32 && cmd[1].x == 1 && cmd[1].width == 31);
    } else if (cmd->operation == APP_RUNOS_ADDON_WDDM_COPY) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->CommandLength == app_runos_test_addon_wddm_copies * sizeof(*cmd) && args->NumAllocations == 2);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(list[0].hAllocation == 21 && list[1].hAllocation == 17 && !list[1].Value);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd->source_x == 1 && !cmd->x && cmd->source_width == 64 && cmd->width == 64);
        if (app_runos_test_addon_wddm_copies == 2)
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd[1].operation == cmd->operation && cmd[1].x == 1 && cmd[1].width == 64);
    } else if (cmd->operation == APP_RUNOS_ADDON_WDDM_CLEAR || cmd->operation == APP_RUNOS_ADDON_WDDM_CLEAR_DEPTH ||
        cmd->operation == APP_RUNOS_ADDON_WDDM_CLEAR_STENCIL) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->CommandLength == sizeof(*cmd) && args->NumAllocations == 1);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd->width == 64 && cmd->height == 32);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(list[0].hAllocation == 17 ||
            (list[0].hAllocation == 18 && cmd->color == 0x112233));
    } else {
        UINT inputs = args->NumAllocations;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd->operation == APP_RUNOS_ADDON_WDDM_DRAW && list[0].hAllocation == 18);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->CommandLength == sizeof(*cmd) + app_runos_test_addon_wddm_bytes);
        if (app_runos_board_mesh_length(app_runos_test_addon_wddm_bytes))
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_board_mesh_valid(strip, app_runos_test_addon_wddm_bytes));
        if (strip->state.depth_func) {
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(inputs > 1);
            --inputs;
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(list[inputs].hAllocation == 17);
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(list[inputs].Value == (strip->state.depth_write ||
                (app_runos_test_addon_wddm_bytes >= APP_RUNOS_BOARD_EXTENDED_BYTES &&
                    strip->stencil.enabled && strip->stencil.write_mask)));
        }
        if (app_runos_test_addon_wddm_bytes == sizeof(app_runos_board_strip)) {
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd->source_width == 64 && inputs == 3 &&
                list[1].hAllocation == 19 &&
                list[2].hAllocation == (strip->textures[14].xrgb == APP_RUNOS_BOARD_ARGB ? 20u : 17u));
        } else if (cmd->source_width) {
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(inputs == 2 && list[1].hAllocation == 19);
        } else {
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(inputs == 1 && !cmd->source_height);
        }
    }
    args->pNewCommandBuffer = app_runos_test_addon_wddm_buffer;
    args->NewCommandBufferSize = sizeof(app_runos_test_addon_wddm_buffer);
    args->pNewAllocationList = app_runos_test_addon_wddm_allocations;
    args->NewAllocationListSize = ARRAYSIZE(app_runos_test_addon_wddm_allocations);
    ++app_runos_test_addon_wddm_submitted;
    return S_OK;
}

static HRESULT APIENTRY app_runos_test_addon_wddm_create(HANDLE handle, D3DDDICB_CREATECONTEXT *args)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->EngineAffinity == 1);
    args->hContext = handle;
    args->pCommandBuffer = app_runos_test_addon_wddm_buffer;
    args->CommandBufferSize = sizeof(app_runos_test_addon_wddm_buffer);
    args->pAllocationList = app_runos_test_addon_wddm_allocations;
    args->AllocationListSize = ARRAYSIZE(app_runos_test_addon_wddm_allocations);
    return S_OK;
}

static HRESULT APIENTRY app_runos_test_addon_wddm_destroy(HANDLE handle, const D3DDDICB_DESTROYCONTEXT *args)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->hContext == handle);
    return S_OK;
}

#include "shared_view.h"

static UINT app_runos_test_addon_wddm_released;
static UINT app_runos_test_addon_wddm_view_id;
static HRESULT app_runos_test_addon_wddm_allocation_result;
static D3DDDI_RATIONAL app_runos_test_addon_wddm_refresh;

static UINT app_runos_test_addon_wddm_pages, app_runos_test_addon_wddm_pages_limit;

static HRESULT APIENTRY app_runos_test_addon_wddm_release_view(HANDLE handle, const D3DDDICB_DEALLOCATE *args)
{
    if (app_runos_test_addon_wddm_pages_limit) {
        UINT i;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!args->hResource && args->NumAllocations == app_runos_test_addon_wddm_pages);
        for (i = 0; i < app_runos_test_addon_wddm_pages; ++i) APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->HandleList[i] == 17 + i);
        app_runos_test_addon_wddm_pages = 0;
        return S_OK;
    }
    if (!args->hResource) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->NumAllocations == 1 && args->HandleList[0] == 17);
        return S_OK;
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(handle && args->hResource == &app_runos_test_addon_wddm_view_id && !args->NumAllocations && !args->HandleList);
    ++app_runos_test_addon_wddm_released;
    return S_OK;
}

static HRESULT APIENTRY app_runos_test_addon_wddm_allocate(HANDLE device, D3DDDICB_ALLOCATE *args)
{
    const D3DDDI_ALLOCATIONINFO *info = args->pAllocationInfo;
    const app_runos_addon_wddm_surface *surface = info->pPrivateDriverData;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(device && args->NumAllocations == 1 &&
        (!args->hResource || args->hResource == &app_runos_test_addon_wddm_view_id));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(info->PrivateDriverDataSize == sizeof(*surface));
    if (surface->format == D3DDDIFMT_DXT1 && surface->width == 8)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(surface->extra_levels == 3 && !surface->shared);
    if (surface->format == D3DDDIFMT_L8 && surface->width == 4)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK((surface->cube ? !surface->volume_depth : surface->volume_depth == 4) &&
            surface->extra_levels == 2 && !surface->shared);
    if (app_runos_test_addon_wddm_pages_limit) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!args->hResource && info->Flags.Primary && !info->VidPnSourceId &&
            !surface->extra_levels && surface->refresh.Numerator == 60);
        if (app_runos_test_addon_wddm_pages == app_runos_test_addon_wddm_pages_limit) return E_OUTOFMEMORY;
        args->pAllocationInfo->hAllocation = 17 + app_runos_test_addon_wddm_pages++;
        return S_OK;
    }
    app_runos_test_addon_wddm_refresh = surface->refresh;
    args->pAllocationInfo->hAllocation = args->hResource ? 21 : 17;
    return app_runos_test_addon_wddm_allocation_result;
}

static HRESULT APIENTRY app_runos_test_addon_wddm_present(HANDLE device, const D3DDDICB_PRESENT *args)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->hContext == device);
    if (!args->hSrcAllocation) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!args->hDstAllocation || args->hDstAllocation == 17);
        return args->hDstAllocation ? E_OUTOFMEMORY : S_OK;
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->hSrcAllocation == (app_runos_test_addon_wddm_pages ? 18 : 17) && !args->hDstAllocation);
    return D3DERR_DEVICELOST;
}

static HRESULT APIENTRY app_runos_test_addon_wddm_display_mode(HANDLE device, D3DDDICB_SETDISPLAYMODE *mode)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(device && mode->hPrimaryAllocation == (app_runos_test_addon_wddm_pages ? 18 : 17));
    return D3DERR_DEVICELOST;
}

static HRESULT APIENTRY app_runos_test_addon_wddm_priority(HANDLE device, D3DDDICB_SETPRIORITY *args)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(device && !args->hResource && args->NumAllocations == 1 &&
        *args->HandleList == 17 && *args->pPriorities == 42);
    return E_INVALIDARG;
}

static D3DDDI_RESIDENCYSTATUS app_runos_test_addon_wddm_location;

static HRESULT APIENTRY app_runos_test_addon_wddm_residency(HANDLE device, const D3DDDICB_QUERYRESIDENCY *args)
{
    if (args->hResource) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->hResource == &app_runos_test_addon_wddm_view_id &&
            !args->NumAllocations && !args->HandleList);
        *args->pResidencyStatus = D3DDDI_RESIDENCYSTATUS_RESIDENTINGPUMEMORY;
        return S_OK;
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(device && args->NumAllocations == 1 && *args->HandleList == 17);
    if (!app_runos_test_addon_wddm_location) return E_OUTOFMEMORY;
    *args->pResidencyStatus = app_runos_test_addon_wddm_location;
    return S_OK;
}

static void app_runos_test_addon_wddm_primary(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    D3DDDI_SURFACEINFO surface = {800, 600, 1};
    D3DDDIARG_CREATERESOURCE create;
    D3DDDIARG_SETDISPLAYMODE mode = {0};
    SecureZeroMemory(&create, sizeof(create));
    create.Format = D3DDDIFMT_X8R8G8B8;
    create.Pool = D3DDDIPOOL_VIDEOMEMORY;
    create.SurfCount = 1;
    create.pSurfList = &surface;
    create.MipLevels = MAXDWORD; /* Reserved on a non-texture. */
    create.RefreshRate.Numerator = 60;
    create.RefreshRate.Denominator = 1;
    create.Flags.RenderTarget = create.Flags.NotLockable = 1;
    create.MultisampleType = D3DDDIMULTISAMPLE_2_SAMPLES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == D3DERR_NOTAVAILABLE);
    create.MultisampleType = D3DDDIMULTISAMPLE_NONE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_test_addon_wddm_refresh.Numerator &&
        !app_runos_test_addon_wddm_refresh.Denominator);
    mode.hResource = create.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetDisplayMode(device, &mode) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, create.hResource) == S_OK);
    create.hResource = NULL;
    create.Flags.Primary = 1;
    create.Flags.MatchGdiPrimary = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_test_addon_wddm_refresh.Numerator &&
        !app_runos_test_addon_wddm_refresh.Denominator);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, create.hResource) == S_OK);
    create.hResource = NULL;
    create.Flags.MatchGdiPrimary = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_refresh.Numerator == 60 &&
        app_runos_test_addon_wddm_refresh.Denominator == 1);
    {
        D3DDDIARG_SETPRIORITY priority = {create.hResource, 42};
        D3DDDIARG_QUERYRESOURCERESIDENCY query = {&create.hResource, 1};
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPriority(device, &priority) == E_INVALIDARG);
        app_runos_test_addon_wddm_location = 0;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnQueryResourceResidency(device, &query) == E_OUTOFMEMORY);
        app_runos_test_addon_wddm_location = D3DDDI_RESIDENCYSTATUS_RESIDENTINGPUMEMORY;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnQueryResourceResidency(device, &query) == S_OK);
        app_runos_test_addon_wddm_location = D3DDDI_RESIDENCYSTATUS_RESIDENTINSHAREDMEMORY;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnQueryResourceResidency(device, &query) == S_RESIDENT_IN_SHARED_MEMORY);
        app_runos_test_addon_wddm_location = D3DDDI_RESIDENCYSTATUS_NOTRESIDENT;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnQueryResourceResidency(device, &query) == S_NOT_RESIDENT);
    }
    {
        D3DDDIARG_PRESENT fill = {0};
        fill.Flags.ColorFill = 1;
        fill.SrcSubResourceIndex = fill.DstSubResourceIndex = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &fill) == S_OK);
        fill.hDstResource = create.hResource;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &fill) == D3DERR_INVALIDCALL);
        fill.DstSubResourceIndex = 0;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &fill) == E_OUTOFMEMORY);
        fill.Flags.ColorFill = 0;
        fill.Flags.Blt = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &fill) == D3DERR_INVALIDCALL);
    }
    {
        D3DDDIARG_PRESENT flip = {0};
        flip.Flags.Flip = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &flip) == D3DERR_INVALIDCALL);
        flip.hSrcResource = create.hResource;
        flip.DstSubResourceIndex = 1;
        flip.FlipInterval = D3DDDI_FLIPINTERVAL_IMMEDIATE;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &flip) == D3DERR_DEVICELOST);
        flip.FlipInterval = D3DDDI_FLIPINTERVAL_ONE;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &flip) == D3DERR_DEVICELOST);
        flip.FlipInterval = D3DDDI_FLIPINTERVAL_TWO;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &flip) == D3DERR_INVALIDCALL);
    }
    mode.hResource = create.hResource;
    mode.SubResourceIndex = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetDisplayMode(device, &mode) == D3DERR_INVALIDCALL);
    mode.SubResourceIndex = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetDisplayMode(device, &mode) == D3DERR_DEVICELOST);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, create.hResource) == S_OK);
    {
        D3DDDI_SURFACEINFO pair[2] = {surface, surface};
        D3DDDIARG_PRESENT flip = {0};
        D3DDDIARG_SETRENDERTARGET target = {0};
        create.hResource = &app_runos_test_addon_wddm_view_id;
        create.SurfCount = 2;
        create.pSurfList = pair;
        app_runos_test_addon_wddm_pages_limit = 1;
        pair[1].Width /= 2;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == D3DERR_INVALIDCALL);
        pair[1] = surface;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == E_OUTOFMEMORY);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_test_addon_wddm_pages && create.hResource == &app_runos_test_addon_wddm_view_id);
        app_runos_test_addon_wddm_pages_limit = 2;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK && app_runos_test_addon_wddm_pages == 2);
        mode.hResource = target.hRenderTarget = flip.hSrcResource = create.hResource;
        mode.SubResourceIndex = target.SubResourceIndex = flip.SrcSubResourceIndex = 1;
        flip.Flags.Flip = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderTarget(device, &target) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetDisplayMode(device, &mode) == D3DERR_DEVICELOST);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &flip) == D3DERR_DEVICELOST);
        flip.SrcSubResourceIndex = 2;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &flip) == D3DERR_INVALIDCALL);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, create.hResource) == S_OK && !app_runos_test_addon_wddm_pages);
        app_runos_test_addon_wddm_pages_limit = 0;
    }
}

static UINT app_runos_test_addon_wddm_pixels[8][16];
static D3DKMT_HANDLE app_runos_test_addon_wddm_unlocked;
static HRESULT app_runos_test_addon_wddm_marker_lock = D3DDDIERR_WASSTILLDRAWING;
static HRESULT app_runos_test_addon_wddm_marker_unlock;

static HRESULT APIENTRY app_runos_test_addon_wddm_lock(HANDLE handle, D3DDDICB_LOCK *args)
{
    if (args->hAllocation == 23 && args->Flags.ReadOnly) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->Flags.LockEntire && !args->Flags.WriteOnly);
        args->pData = app_runos_test_addon_wddm_pixels;
        return S_OK;
    }
    if (args->hAllocation == 23 || (args->hAllocation == 17 && args->Flags.WriteOnly)) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(args->Flags.WriteOnly && args->Flags.LockEntire);
        args->pData = app_runos_test_addon_wddm_pixels;
        return S_OK;
    }
    if (args->hAllocation == 21) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(handle && args->Flags.LockEntire && args->Flags.Discard &&
            args->Flags.NoExistingReference && args->Flags.WriteOnly && !args->Flags.ReadOnly);
        /* Failure must not publish the callback's replacement handle. */
        args->hAllocation = args->Flags.DonotWait ? 22 : 23;
        if (args->Flags.DonotWait) return D3DDDIERR_WASSTILLDRAWING;
        args->pData = app_runos_test_addon_wddm_pixels;
        return S_OK;
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(handle && args->hAllocation == 17 && args->Flags.ReadOnly && args->Flags.DonotWait);
    if (SUCCEEDED(app_runos_test_addon_wddm_marker_lock)) args->pData = app_runos_test_addon_wddm_pixels;
    return app_runos_test_addon_wddm_marker_lock;
}

static HRESULT APIENTRY app_runos_test_addon_wddm_unlock(HANDLE handle, const D3DDDICB_UNLOCK *args)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(handle && args->NumAllocations == 1);
    app_runos_test_addon_wddm_unlocked = args->phAllocations[0];
    return app_runos_test_addon_wddm_marker_unlock;
}

static void app_runos_test_addon_wddm_upload(HANDLE device, const D3DDDI_DEVICEFUNCS *ops, HANDLE target)
{
    UINT pixels[3][4] = {{0}, {1, 2, 3, 99}, {4, 5, 6, 99}};
    D3DDDI_SURFACEINFO surface = {3, 3, 1, pixels, 8};
    D3DDDIARG_CREATERESOURCE texture;
    D3DDDIARG_TEXBLT upload = {target, NULL, 0, {15, 3}, {1, 1, 3, 3}};
    SecureZeroMemory(&texture, sizeof(texture));
    texture.Format = D3DDDIFMT_A8R8G8B8;
    texture.Pool = D3DDDIPOOL_SYSTEMMEM;
    texture.Flags.Texture = 1;
    texture.pSurfList = &surface;
    texture.MipLevels = texture.SurfCount = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_INVALIDCALL);
    surface.SysMemPitch = sizeof(pixels[0]);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    upload.hSrcResource = texture.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnTexBlt(device, &upload) == D3DERR_INVALIDCALL);
    upload.DstPoint.x = 2;
    SecureZeroMemory(app_runos_test_addon_wddm_pixels, sizeof(app_runos_test_addon_wddm_pixels));
    pixels[1][1] = 8;
    app_runos_test_addon_wddm_unlocked = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnTexBlt(device, &upload) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_pixels[3][2] == 8 &&
        app_runos_test_addon_wddm_pixels[3][3] == 3 && !app_runos_test_addon_wddm_pixels[3][4] &&
        app_runos_test_addon_wddm_pixels[4][2] == 5 && app_runos_test_addon_wddm_pixels[4][3] == 6 &&
        app_runos_test_addon_wddm_unlocked == 23);
    {
        D3DDDIARG_BLT read = {0};
        read.hSrcResource = target;
        read.hDstResource = texture.hResource;
        read.DstRect = upload.SrcRect;
        read.SrcRect.left = 2;
        read.SrcRect.top = 3;
        read.SrcRect.right = 4;
        read.SrcRect.bottom = 5;
        read.Flags.BeginPresentToDwm = read.Flags.EndPresentToDwm = 1;
        read.Flags.ContinuePresentToDwm = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &read) == D3DERR_INVALIDCALL);
        read.Flags.ContinuePresentToDwm = 0;
        pixels[1][1] = pixels[2][2] = app_runos_test_addon_wddm_unlocked = 0;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &read) == S_OK &&
            pixels[1][1] == 8 && pixels[2][2] == 6 && pixels[1][3] == 99 &&
            pixels[2][0] == 4 && app_runos_test_addon_wddm_unlocked == 23);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, texture.hResource) == S_OK);
        texture.hResource = NULL;
        texture.Flags.Texture = 0;
        texture.Flags.RenderTarget = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_NOTAVAILABLE);
        texture.Flags.RenderTarget = 0;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
        read.hDstResource = texture.hResource;
        read.Flags.Value = 0;
        pixels[1][1] = pixels[2][2] = 0;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &read) == S_OK &&
            pixels[1][1] == 8 && pixels[2][2] == 6 && pixels[1][3] == 99);
        --read.SrcRect.right;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &read) == D3DERR_NOTAVAILABLE);
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, texture.hResource) == S_OK);
}

static void app_runos_test_addon_wddm_rgb565(HANDLE device, const D3DDDI_DEVICEFUNCS *ops, BOOL batch)
{
    D3DDDI_SURFACEINFO surface = {65, 32, 1};
    D3DDDIARG_CREATERESOURCE create = {0};
    D3DDDIARG_SETRENDERTARGET target = {0};
    D3DDDIARG_LOCK lock = {0};
    D3DDDIARG_UNLOCK unlock = {0};
    D3DDDIARG_COLORFILL fill = {0};
    D3DDDIARG_BLT copy = {0};
    D3DDDIARG_PRESENT present = {0};
    const app_runos_addon_wddm_command *cmd = (const app_runos_addon_wddm_command *)app_runos_test_addon_wddm_buffer;
    UINT before = app_runos_test_addon_wddm_submitted;
    create.Format = D3DDDIFMT_R5G6B5;
    create.Pool = D3DDDIPOOL_VIDEOMEMORY;
    create.SurfCount = 1;
    create.pSurfList = &surface;
    create.Flags.Texture = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == D3DERR_NOTAVAILABLE);
    create.Flags.Texture = 0;
    create.Flags.RenderTarget = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == D3DERR_NOTAVAILABLE);
    create.Flags.RenderTarget = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK);
    target.hRenderTarget = copy.hSrcResource = fill.hResource = present.hSrcResource = create.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderTarget(device, &target) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 0, create.hResource) == D3DERR_INVALIDCALL);
    lock.hResource = unlock.hResource = create.hResource;
    lock.Flags.AreaValid = lock.Flags.WriteOnly = 1;
    lock.Area.left = lock.Area.top = 1;
    lock.Area.right = 66;
    lock.Area.bottom = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    lock.Area.right = 65;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(lock.Pitch == 132 && lock.SlicePitch == 132 * 32 &&
        lock.pSurfData == (BYTE *)app_runos_test_addon_wddm_pixels + 134);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUnlock(device, &unlock) == S_OK);
    fill.Color = 0xff123456;
    fill.DstRect.left = 1;
    fill.DstRect.right = 65;
    fill.DstRect.bottom = 32;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnColorFill(device, &fill) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd->operation == APP_RUNOS_ADDON_WDDM_CLEAR && cmd->color == fill.Color);
    create.hResource = &app_runos_test_addon_wddm_view_id;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK);
    copy.hDstResource = create.hResource;
    copy.SrcRect = fill.DstRect;
    copy.DstRect.bottom = 32;
    copy.DstRect.right = 64;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &copy) == S_OK);
    if (batch) {
        ++copy.DstRect.left;
        ++copy.DstRect.right;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &copy) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 1);
        app_runos_test_addon_wddm_copies = 2;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnFlush(device) == S_OK);
        app_runos_test_addon_wddm_copies = 1;
        --copy.DstRect.left;
        --copy.DstRect.right;
    }
    --copy.DstRect.right;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &copy) == D3DERR_NOTAVAILABLE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, copy.hDstResource) == S_OK);
    create.hResource = &app_runos_test_addon_wddm_view_id;
    create.Format = D3DDDIFMT_X8R8G8B8;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK);
    copy.hDstResource = create.hResource;
    ++copy.DstRect.right;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &copy) == D3DERR_NOTAVAILABLE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 2);
    present.Flags.Blt = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnPresent(device, &present) == D3DERR_DEVICELOST);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, copy.hDstResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, copy.hSrcResource) == S_OK);
    if (batch) {
        create.hResource = NULL;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK);
        copy.hSrcResource = create.hResource;
        create.hResource = &app_runos_test_addon_wddm_view_id;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK);
        copy.hDstResource = create.hResource;
        copy.Flags.Linear = 1;
        copy.DstRect.right = 32;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &copy) == S_OK);
        ++copy.DstRect.left;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &copy) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnFlush(device) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 3);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, copy.hDstResource) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, copy.hSrcResource) == S_OK);
    }
}

static void app_runos_test_addon_wddm_ps11(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    UINT words[] = {D3DPS_VERSION(1, 1), D3DSIO_TEX, 0xb00f0000,
        D3DSIO_MOV, 0x800f0000, 0xb0e40000, D3DSIO_END};
    D3DDDIARG_CREATEPIXELSHADER ps = {sizeof(words)};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &ps, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, ps.ShaderHandle) == S_OK);
    ++words[5];
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &ps, words) == D3DERR_INVALIDCALL);
    ++words[2];
    ps.CodeSize -= sizeof(UINT);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &ps, words) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_vs11(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    UINT words[] = {D3DVS_VERSION(1, 1), 0x0001fffe, 0,
        D3DSIO_DCL, 0x80000000, 0x900f0000,
        D3DSIO_M4x4, 0xc00f0000, 0x90e40000, 0xa0e40000,
        D3DSIO_MOV, 0xe00f0000, 0x90e40000, D3DSIO_END};
    D3DDDIARG_CREATEVERTEXSHADERFUNC vs = {sizeof(words)};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vs, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vs.ShaderHandle) == S_OK);
    words[6] |= 0x03000000;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vs, words) == D3DERR_INVALIDCALL);
    words[6] = D3DSIO_M4x4;
    vs.Size -= 2 * sizeof(UINT);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vs, words) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_dynamic(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    D3DDDI_SURFACEINFO surface = {16, 8, 1};
    D3DDDIARG_CREATERESOURCE texture;
    D3DDDIARG_LOCK lock;
    D3DDDIARG_UNLOCK unlock = {0};
    SecureZeroMemory(&texture, sizeof(texture));
    SecureZeroMemory(&lock, sizeof(lock));
    texture.hResource = &app_runos_test_addon_wddm_view_id;
    texture.Format = D3DDDIFMT_A8R8G8B8;
    texture.Pool = D3DDDIPOOL_VIDEOMEMORY;
    texture.Flags.Texture = texture.Flags.Dynamic = 1;
    texture.pSurfList = &surface;
    texture.MultisampleType = D3DDDIMULTISAMPLE_2_SAMPLES; /* Reserved on a texture alone. */
    texture.SurfCount = 1;
    texture.MipLevels = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_NOTAVAILABLE);
    texture.MipLevels = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    lock.hResource = unlock.hResource = texture.hResource;
    lock.Flags.Discard = lock.Flags.ReadOnly = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    lock.Flags.ReadOnly = 0;
    lock.Flags.NoOverwrite = lock.Flags.WriteOnly = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    lock.Flags.NoOverwrite = 0;
    lock.Flags.AreaValid = 1;
    lock.Area.right = 15;
    lock.Area.bottom = 8;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    lock.Flags.AreaValid = 0;
    lock.Flags.DoNotWait = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DDDIERR_WASSTILLDRAWING);
    lock.Flags.DoNotWait = 0;
    lock.Flags.AreaValid = 1;
    lock.Area.right = 16;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(lock.pSurfData == app_runos_test_addon_wddm_pixels &&
        lock.Pitch == sizeof(app_runos_test_addon_wddm_pixels[0]) && lock.SlicePitch == sizeof(app_runos_test_addon_wddm_pixels));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUnlock(device, &unlock) == S_OK && app_runos_test_addon_wddm_unlocked == 23);
    app_runos_test_addon_wddm_upload(device, ops, texture.hResource);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, texture.hResource) == S_OK);
}

/* Every marker starts busy. A failed lock must not unlock, and a
 * failed unlock must not publish completion. Use a fresh query after loss. */
static void app_runos_test_addon_wddm_event_completion(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    static const struct {
        HRESULT lock;
        HRESULT unlock;
        HRESULT result;
    } cases[] = {
        {D3DDDIERR_WASSTILLDRAWING, S_OK, S_FALSE},
        {D3DERR_DEVICELOST, S_OK, D3DERR_DEVICELOST},
        {S_OK, D3DERR_DEVICEREMOVED, D3DERR_DEVICEREMOVED},
        {S_OK, S_OK, S_OK}
    };
    D3DDDIARG_CREATEQUERY unsupported = {D3DDDIQUERYTYPE_OCCLUSION};
    UINT i;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateQuery(device, &unsupported) == D3DERR_NOTAVAILABLE);
    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        D3DDDIARG_CREATEQUERY event = {D3DDDIQUERYTYPE_EVENT};
        D3DDDIARG_ISSUEQUERY issue = {0};
        D3DDDIARG_GETQUERYDATA read = {0};
        BOOL complete = FALSE;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateQuery(device, &event) == S_OK);
        read.hQuery = issue.hQuery = event.hQuery;
        read.pData = &complete;
        issue.Flags.Begin = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnIssueQuery(device, &issue) == D3DERR_INVALIDCALL);
        issue.Flags.Begin = 0;
        issue.Flags.End = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnIssueQuery(device, &issue) == S_OK);
        app_runos_test_addon_wddm_unlocked = 0;
        app_runos_test_addon_wddm_marker_lock = D3DDDIERR_WASSTILLDRAWING;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnGetQueryData(device, &read) == S_FALSE && !complete);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!app_runos_test_addon_wddm_unlocked);
        app_runos_test_addon_wddm_marker_lock = cases[i].lock;
        app_runos_test_addon_wddm_marker_unlock = cases[i].unlock;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnGetQueryData(device, &read) == cases[i].result);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(complete == (cases[i].result == S_OK));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_unlocked == (SUCCEEDED(cases[i].lock) ? 17 : 0));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyQuery(device, event.hQuery) == S_OK);
    }
    app_runos_test_addon_wddm_marker_lock = D3DDDIERR_WASSTILLDRAWING;
    app_runos_test_addon_wddm_marker_unlock = S_OK;
}

static void app_runos_test_addon_wddm_shared_retry(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    D3DDDI_SURFACEINFO surface = {16, 16, 1};
    D3DDDIARG_CREATERESOURCE args;
    UINT before = app_runos_test_addon_wddm_released;
    SecureZeroMemory(&args, sizeof(args));
    args.Flags.SharedResource = args.Flags.RenderTarget = args.Flags.Texture = 1;
    args.Pool = D3DDDIPOOL_VIDEOMEMORY;
    args.Format = D3DDDIFMT_A8R8G8B8;
    args.SurfCount = args.MipLevels = 1;
    args.pSurfList = &surface;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &args) == D3DERR_INVALIDCALL);
    args.hResource = &app_runos_test_addon_wddm_view_id;
    /* A callback can fill the allocation slot before refusing publication. */
    app_runos_test_addon_wddm_allocation_result = E_INVALIDARG;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &args) == E_INVALIDARG);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(args.hResource == &app_runos_test_addon_wddm_view_id &&
        app_runos_test_addon_wddm_released == before);
    app_runos_test_addon_wddm_allocation_result = S_OK;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &args) == S_OK);
    {
        D3DDDIARG_QUERYRESOURCERESIDENCY query = {&args.hResource, 1};
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnQueryResourceResidency(device, &query) == S_OK);
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, args.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_released == before + 1);
}

static void app_runos_test_addon_wddm_shared_view(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    app_runos_addon_wddm_surface data = {64, 32, D3DDDIFMT_X8R8G8B8};
    D3DDDI_OPENALLOCATIONINFO info = {17, &data, sizeof(data)};
    D3DDDIARG_OPENRESOURCE args = {0};
    D3DDDIARG_SETDISPLAYMODE mode = {0};
    D3DDDIARG_LOCK lock;
    SecureZeroMemory(&lock, sizeof(lock));
    args.NumAllocations = 1;
    args.pOpenAllocationInfo = &info;
    args.hResource = &app_runos_test_addon_wddm_view_id;
    args.hKMResource = 2;
    --info.PrivateDriverDataSize;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnOpenResource(device, &args) == D3DERR_NOTAVAILABLE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(args.hResource == &app_runos_test_addon_wddm_view_id && !app_runos_test_addon_wddm_released);
    ++info.PrivateDriverDataSize;
    data.format = D3DDDIFMT_UNKNOWN;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnOpenResource(device, &args) == D3DERR_NOTAVAILABLE);
    data.format = D3DDDIFMT_X8R8G8B8;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnOpenResource(device, &args) == S_OK);
    mode.hResource = args.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetDisplayMode(device, &mode) == D3DERR_INVALIDCALL);
    lock.hResource = args.hResource;
    lock.Flags.Discard = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    lock.Flags.Discard = 0;
    lock.Flags.AreaValid = lock.Flags.ReadOnly = lock.Flags.DoNotWait = 1;
    lock.Area.bottom = data.height;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    lock.Area.right = data.width + 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    lock.Area.right = data.width;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DDDIERR_WASSTILLDRAWING);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, args.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_released == 1);
    args.hResource = &app_runos_test_addon_wddm_view_id;
    args.Flags.Fullscreen = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnOpenResource(device, &args) == S_OK);
    mode.hResource = args.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetDisplayMode(device, &mode) == D3DERR_DEVICELOST);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, args.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_released == 2);
}

static void app_runos_test_addon_wddm_index_buffers(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    static const WORD indices16[] = {0, 3, 1, 2};
    static const UINT indices32[] = {0, 65538, 65536, 65537};
    D3DDDI_SURFACEINFO surface = {sizeof(indices16), 1, 1};
    D3DDDIARG_CREATERESOURCE resource;
    D3DDDIARG_LOCK lock;
    D3DDDIARG_UNLOCK unlock = {0};
    D3DDDIARG_SETINDICES bind = {NULL, 4};
    D3DDDIARG_SETRENDERTARGET target = {0};
    D3DDDIARG_SETSTREAMSOURCE stream = {0};
    D3DDDIARG_DRAWINDEXEDPRIMITIVE draw = {D3DPT_TRIANGLELIST, -1, 1, 3, 1, 1};
    UINT before = app_runos_test_addon_wddm_submitted;
    SecureZeroMemory(&resource, sizeof(resource));
    SecureZeroMemory(&lock, sizeof(lock));
    resource.Pool = D3DDDIPOOL_VIDEOMEMORY;
    resource.Flags.IndexBuffer = 1;
    resource.SurfCount = 1;
    resource.pSurfList = &surface;
    resource.Format = D3DDDIFMT_VERTEXDATA;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &resource) == D3DERR_NOTAVAILABLE);
    resource.Format = D3DDDIFMT_INDEX16;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &resource) == S_OK);
    bind.hIndexBuffer = stream.hVertexBuffer = lock.hResource = unlock.hResource = resource.hResource;
    target.hRenderTarget = resource.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderTarget(device, &target) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 0, resource.hResource) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &stream) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == S_OK);
    CopyMemory(lock.pSurfData, indices16, sizeof(indices16));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUnlock(device, &unlock) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetIndices(device, &bind) == D3DERR_INVALIDCALL);
    bind.Stride = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetIndices(device, &bind) == S_OK);
    draw.PrimitiveCount = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before);
    draw.PrimitiveCount = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[0][0][0] == 0x3f800000u && strip->inputs[1][0][0] == 0xbf800000u);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, resource.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == D3DERR_INVALIDCALL);

    /* A borrowed buffer has genuinely 32-bit indices. The signed base
     * selects the same vertices without a large stream allocation. */
    resource.hResource = NULL;
    resource.Format = D3DDDIFMT_INDEX32;
    resource.Pool = D3DDDIPOOL_SYSTEMMEM;
    surface.Width = sizeof(indices32);
    surface.pSysMem = indices32;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &resource) == S_OK);
    bind.hIndexBuffer = resource.hResource;
    bind.Stride = 4;
    draw.MinIndex = 65536;
    draw.BaseVertexIndex = -65536;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetIndices(device, &bind) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[2][0][1] == 0x3f800000u);
    bind.hIndexBuffer = NULL;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetIndices(device, &bind) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, resource.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 2);
}

static void app_runos_test_addon_wddm_pairs(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    static const WORD triangles[] = {1, 2, 3, 3, 4, 1, 1, 2, 3, 2, 3, 4, 1, 2, 3, 4, 5, 6};
    static const FLOAT points[6][4] = {{1}, {2}, {3}, {4}, {5}, {6}};
    D3DDDIARG_SETSTREAMSOURCEUM stream = {0, sizeof(points[0])};
    D3DDDIARG_DRAWINDEXEDPRIMITIVE draw = {D3DPT_TRIANGLELIST, -1, 1, 6, 0, 2};
    UINT before = app_runos_test_addon_wddm_submitted;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &stream, points) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetIndicesUm(device, 2, triangles) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->count == 4 && app_runos_test_addon_wddm_submitted == before + 1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[0][0][0] == 0x40000000u && strip->inputs[1][0][0] == 0x40400000u &&
        strip->inputs[2][0][0] == 0x3f800000u && strip->inputs[3][0][0] == 0x40800000u);
    app_runos_test_addon_wddm_bytes = app_runos_board_mesh_bytes(12);
    draw.StartIndex = 6;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->count == 3 && app_runos_test_addon_wddm_submitted == before + 2);
    draw.StartIndex = 12;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->count == 3 && app_runos_test_addon_wddm_submitted == before + 3);
    {
        const UINT *tail = (const UINT *)((const BYTE *)strip + APP_RUNOS_BOARD_COMPACT_BYTES);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(tail[24] == 0x40800000u && tail[32] == 0x40a00000u && tail[40] == 0x40c00000u);
    }
    {
        D3DDDIARG_DRAWPRIMITIVE group = {D3DPT_TRIANGLESTRIP, 0, 4};
        const UINT *second = (const UINT *)((const BYTE *)strip +
            APP_RUNOS_BOARD_COMPACT_BYTES + 4 * 2 * 16);
        app_runos_test_addon_wddm_bytes = app_runos_board_mesh_bytes(16);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &group, NULL) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 4);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->count == 4 && second[0] == 0x40400000u && second[24] == 0x40c00000u);
        app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    }
}

static void app_runos_test_addon_wddm_stream_offset(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    static const FLOAT points[3][4] = {{1, 2}, {3, 4}, {5, 6}};
    static BYTE packet[sizeof(app_runos_addon_wddm_command) + APP_RUNOS_ADDON_WDDM_DRAW_BYTES];
    D3DDDI_SURFACEINFO surface = {sizeof(points) + 4, 1, 1};
    D3DDDIARG_CREATERESOURCE resource = {0};
    D3DDDIARG_LOCK lock = {0};
    D3DDDIARG_UNLOCK unlock = {0};
    D3DDDIARG_SETSTREAMSOURCE source = {0, NULL, 4, sizeof(points[0])};
    D3DDDIARG_SETSTREAMSOURCEUM user = {0, sizeof(points[0])};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    UINT i;
    resource.Format = D3DDDIFMT_VERTEXDATA;
    resource.Pool = D3DDDIPOOL_VIDEOMEMORY;
    resource.Flags.VertexBuffer = 1;
    resource.SurfCount = 1;
    resource.pSurfList = &surface;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &resource) == S_OK);
    source.hVertexBuffer = lock.hResource = unlock.hResource = resource.hResource;
    lock.Flags.RangeValid = 1;
    lock.Range.Offset = source.Offset;
    lock.Range.Size = sizeof(points) + 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    --lock.Range.Size;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == S_OK);
    CopyMemory(lock.pSurfData, points, sizeof(points));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUnlock(device, &unlock) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &user, points) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    for (i = 0; i < sizeof(packet); ++i) packet[i] = app_runos_test_addon_wddm_buffer[i];
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &source) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    for (i = 0; i < sizeof(packet); ++i) APP_RUNOS_TEST_ADDON_WDDM_CHECK(packet[i] == app_runos_test_addon_wddm_buffer[i]);
    source.Offset = MAXDWORD;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &source) == D3DERR_INVALIDCALL);
    draw.VStart = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    {
        const app_runos_board_strip *strip = (const app_runos_board_strip *)
            (app_runos_test_addon_wddm_buffer + sizeof(app_runos_addon_wddm_command));
        D3DDDIARG_DRAWINDEXEDPRIMITIVE indexed = {D3DPT_TRIANGLELIST, 0, 1, 3, 0, 1};
        source.Stride = 0;
        source.Offset = surface.Width - sizeof(points[0]);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &source) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
        for (i = 0; i < 3; ++i)
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[i][0][0] == 0x40a00000u); /* 5.0f */
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &indexed) == S_OK);
        for (i = 0; i < 3; ++i)
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[i][0][1] == 0x40c00000u); /* 6.0f */
        ++source.Offset;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &source) == D3DERR_INVALIDCALL);
        source.Offset += 3;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &source) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, resource.hResource) == S_OK);
    draw.VStart = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == 8);
}

static void app_runos_test_addon_wddm_raster(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    D3DDDIARG_RENDERSTATE fill = {D3DDDIRS_FILLMODE, D3DFILL_SOLID};
    D3DDDIARG_RENDERSTATE shade = {D3DDDIRS_SHADEMODE, D3DSHADE_GOURAUD};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &fill) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &shade) == S_OK);
    fill.Value = D3DFILL_WIREFRAME;
    shade.Value = D3DSHADE_FLAT;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &fill) == D3DERR_NOTAVAILABLE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &shade) == D3DERR_NOTAVAILABLE);
}

static void app_runos_test_addon_wddm_points_lines(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    D3DDDIARG_RENDERSTATE size = {D3DDDIRS_POINTSIZE, 0x3f800000u};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_POINTLIST, 0, 3};
    UINT before = app_runos_test_addon_wddm_submitted;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &size) == S_OK);
    size.Value = 0x40000000u;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &size) == D3DERR_NOTAVAILABLE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->count == 1 && strip->inputs[0][0][0] == 0x3f800000u);
    draw.PrimitiveType = D3DPT_LINESTRIP;
    draw.PrimitiveCount = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->count == 2 && !strip->inputs[0][0][0] && strip->inputs[1][0][0] == 0x3f800000u);
    draw.PrimitiveType = D3DPT_LINELIST;
    draw.PrimitiveCount = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->count == 2 && strip->inputs[0][0][0] == 0xbf800000u);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 6);
}

/* A sparse c255 binding above fits in the original packet. Force the
 * full register bank and both instruction tails in the same draw. */
static void app_runos_test_addon_wddm_extended(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    static UINT vs[2 + 256 * 3], ps[2 + 97 * 3];
    UINT i;
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(vs)};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(ps)};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    vs[0] = D3DVS_VERSION(2, 0);
    for (i = 0; i < 256; ++i) {
        vs[1 + i * 3] = 0x02000001;
        vs[2 + i * 3] = i == 255 ? 0xc00f0000 : 0x800f0000;
        vs[3 + i * 3] = 0xa0e40000u | i;
    }
    vs[ARRAYSIZE(vs) - 1] = D3DSIO_END;
    ps[0] = D3DPS_VERSION(2, 0);
    for (i = 0; i < 97; ++i) {
        ps[1 + i * 3] = 0x02000001;
        ps[2 + i * 3] = i == 95 ? 0x800f0800 : 0x800f0000;
        ps[3 + i * 3] = 0xa0e40000u;
    }
    ps[ARRAYSIZE(ps) - 1] = D3DSIO_END;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    ps[ARRAYSIZE(ps) - 4] = D3DSIO_END;
    pixel.CodeSize -= 3 * sizeof(UINT);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, pixel.ShaderHandle) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_EXTENDED_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.count == 256 && strip->pixel.count == 96);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex_tail[191].source[0].slot_hi == 1 &&
        strip->vertex_tail[191].source[0].slot == 15 && strip->vertex_constants[223][0] == 0x40000000u);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->pixel_tail[31].destination == 48);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    /* Packed c240 starts at slot 256, distinct from the r0 destination. */
    i = 1 + 240 * 3;
    vs[i++] = 0x03000000 | D3DSIO_M4x4;
    vs[i++] = 0x800f0000;
    vs[i++] = 0x90e40000;
    vs[i++] = 0xa0e400f0;
    /* oPos and packed c32 share number 48 but use distinct banks. */
    vs[i++] = 0x03000000 | D3DSIO_M4x4;
    vs[i++] = 0xc00f0000;
    vs[i++] = 0x80e40000;
    vs[i++] = 0xa0e40020;
    vs[i++] = D3DSIO_END;
    vertex.Size = i * sizeof(UINT);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    vs[3] = 0xa0e40100u;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_relative(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    /* DEF c240, MOVA a0.yw, c240, MOV r0, c[a0.w+254],
     * M4x4 oPos, r0, c[a0.y+239]. Row 1 crosses selector 255. */
    UINT words[] = {
        D3DVS_VERSION(2, 0),
        0x05000051, 0xa00f00f0, 0, 0x3f800000, 0, 0x3f800000,
        0x02000000 | D3DSIO_MOVA, 0xb00a0000, 0xa0e400f0,
        0x03000001, 0x800f0000, 0xa0e420fe, 0xb0ff0000,
        0x04000014, 0xc00f0000, 0x80e40000, 0xa0e420ef, 0xb0550000, D3DSIO_END
    };
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(words)};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    const app_runos_board_instruction *op = strip->vertex.code;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_EXTENDED_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.count == 6 && op[0].opcode == D3DSIO_MOVA &&
        op[0].destination == 50 && op[0].mask == 10 && op[0].source[0].slot_hi == 1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(op[1].source[0].slot == 14 && op[1].source[0].slot_hi == 9);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(op[2].source[1].slot == 255 && op[2].source[1].slot_hi == 4 &&
        op[3].source[1].slot == 0 && op[3].source[1].slot_hi == 5);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex_constants[240 - 32][1] == 0x3f800000u &&
        strip->vertex_constants[255 - 32][0] == 0x40000000u);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    words[18] = 0xb0000000; /* a0.x unwritten */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[18] = 0xb0e40000; /* non-scalar */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[18] = 0xb0550000;
    words[8] = 0xb01a0000; /* MOVA_sat */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[8] = 0xb00a0000;
    words[14] = 0x03000014; /* missing a0 token, END immediately after c239 */
    words[18] = D3DSIO_END;
    vertex.Size -= sizeof(UINT);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_loops(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    /* Local i0 shadows the device. Three nested REP blocks keep the outer aL. */
    UINT words[] = {
        D3DVS_VERSION(2, 0),
        0x05000000 | D3DSIO_DEFI, 0xf00f0000, 2, 0, 0, 0,
        0x02000001, 0xc00f0000, 0x90e40000,
        0x02000000 | D3DSIO_LOOP, 0xf0e40800, 0xf0e4000f,
        0x01000000 | D3DSIO_REP, 0xf0e40000,
        0x01000000 | D3DSIO_REP, 0xf0e40000,
        0x01000000 | D3DSIO_REP, 0xf0e40000,
        D3DSIO_NOP, D3DSIO_NOP,
        0x03000001, 0x800f0000, 0xa0e420f0, 0xf0000800,
        D3DSIO_NOP,
        D3DSIO_ENDREP, D3DSIO_ENDREP, D3DSIO_ENDREP, D3DSIO_ENDLOOP, D3DSIO_END
    };
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(words)};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    D3DDDIARG_SETVERTEXSHADERCONSTI high = {15, 2}, first = {0, 1};
    INT values[8] = {3, 4, -2, 0};
    const app_runos_board_instruction *op = strip->vertex.code;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConstI(device, &high, values) == D3DERR_INVALIDCALL);
    high.Count = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConstI(device, &first, values) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConstI(device, &high, values) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_EXTENDED_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.count == 10 && op[1].opcode == D3DSIO_LOOP &&
        op[1].destination == 7 && op[1].mask == 3 && op[1].saturate == 4 &&
        op[1].source[0].slot == 254 && op[1].source[0].swizzle == 1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(op[2].opcode == D3DSIO_LOOP && !op[2].source[0].swizzle &&
        op[2].mask == 2 && op[2].destination == 5 && op[4].destination == 1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(op[5].source[0].slot == 0 && op[5].source[0].slot_hi == 11 &&
        op[6].opcode == D3DSIO_ENDLOOP && op[9].opcode == D3DSIO_ENDLOOP);
    values[0] = 256;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConstI(device, &high, values) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    words[2] = 0xf00f0010; /* i16 */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[2] = 0xf00f0000;
    words[19] = 0x01000000 | D3DSIO_REP;
    words[20] = 0xf0e40000;
    words[25] = D3DSIO_ENDREP; /* fifth nesting level */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[19] = words[20] = words[25] = D3DSIO_NOP;
    words[29] = D3DSIO_ENDREP;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[10] = D3DSIO_NOP;
    words[11] = 0x01000000 | D3DSIO_REP; /* REP alone does not define aL. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_branch(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    /* Bind once. Test !b0 from the device and local b15 shadowing FALSE. */
    static const UINT words[] = {
        D3DVS_VERSION(2, 0), 0x02000000 | D3DSIO_DEFB, 0xe00f080f, TRUE,
        0x01000000 | D3DSIO_IF, 0xe0e40800 | D3DSPSM_NOT,
            0x01000000 | D3DSIO_IF, 0xe000080f,
                0x02000000 | D3DSIO_MOV, 0xc00f0000, 0x90e40000,
            D3DSIO_ELSE,
                0x02000000 | D3DSIO_FRC, 0xc00f0000, 0x90e40000,
            D3DSIO_ENDIF,
        D3DSIO_ELSE,
            0x02000000 | D3DSIO_ABS, 0x800f0000, 0x90e40000,
            0x02000000 | D3DSIO_MOV, 0xc00f0000, 0x80e40000,
        D3DSIO_ENDIF, D3DSIO_END
    };
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(words)};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    D3DDDIARG_SETVERTEXSHADERCONSTB high = {15, 2}, first = {0, 1};
    const BOOL values[] = {FALSE, TRUE};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConstB(device, &high, values) == D3DERR_INVALIDCALL);
    high.Count = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConstB(device, &high, values) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConstB(device, &first, values + 1) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.count == 2 && strip->vertex.code[0].opcode == D3DSIO_ABS &&
        strip->vertex.code[1].source[0].slot == 0);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConstB(device, &first, values) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.count == 1 && strip->vertex.code[0].opcode == D3DSIO_MOV &&
        strip->vertex.code[0].source[0].slot == 12);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
}

static void app_runos_test_addon_wddm_calls(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    UINT words[] = {
        D3DVS_VERSION(2, 0),
        0x01000000 | D3DSIO_CALL, 0xa0e41000,
        0x02000000 | D3DSIO_CALLNZ, 0xa0e4100f, 0xe0e40800,
        D3DSIO_RET, D3DSHADER_COMMENT(1), D3DSIO_RET,
        0x01000000 | D3DSIO_LABEL, 0xa0e41000,
        0x02000000 | D3DSIO_MOV, 0xc00f0000, 0x90e40000, D3DSIO_RET,
        0x01000000 | D3DSIO_LABEL, 0xa0e4100f,
        0x02000000 | D3DSIO_ABS, 0x800f0000, 0x90e40000, D3DSIO_RET,
        D3DSIO_END
    };
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(words)};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    D3DDDIARG_SETVERTEXSHADERCONSTB first = {0, 1};
    BOOL value;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    for (value = 0; value <= 1; ++value) {
        const app_runos_board_instruction *code = strip->vertex.code;
        UINT body = 2u + (UINT)value;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConstB(device, &first, &value) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.count == body + 4 &&
            code[0].opcode == D3DSIO_CALL && code[0].destination == body && code[body - 1].opcode == D3DSIO_RET);
        if (value) APP_RUNOS_TEST_ADDON_WDDM_CHECK(code[1].opcode == D3DSIO_CALL && code[1].destination == body + 2);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(code[body].opcode == D3DSIO_MOV && code[body + 1].opcode == D3DSIO_RET &&
            code[body + 2].opcode == D3DSIO_ABS && code[body + 3].opcode == D3DSIO_RET);
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    words[2] = 0xa0e41001; /* undefined */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[2] = 0xa0e41000;
    words[16] = words[4] = words[2]; /* duplicate with both calls resolved */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[16] = words[4] = 0xa0e4100f;
    words[20] = D3DSIO_NOP; /* missing return */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[20] = D3DSIO_RET;
    words[17] = 0x02000000 | D3DSIO_CALLNZ; /* nested */
    words[18] = words[2];
    words[19] = words[5];
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_shared_call(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    /* Inlining both calls would exceed 256 instructions. */
    enum { moves = 130 };
    static UINT words[8 + moves * 3 + 2] = {
        D3DVS_VERSION(2, 0),
        0x01000000 | D3DSIO_CALL, 0xa0e41000,
        0x01000000 | D3DSIO_CALL, 0xa0e41000,
        D3DSIO_RET, 0x01000000 | D3DSIO_LABEL, 0xa0e41000
    };
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(words)};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    const app_runos_board_instruction *code = strip->vertex.code;
    UINT i, n = 8;
    for (i = 0; i < moves; ++i) {
        words[n++] = 0x02000000 | D3DSIO_MOV;
        words[n++] = i == moves - 1 ? 0xc00f0000 : 0x800f0000;
        words[n++] = i ? 0x80e40000 : 0x90e40000;
    }
    words[n++] = D3DSIO_RET;
    words[n] = D3DSIO_END;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_EXTENDED_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.count == moves + 4 && code[2].opcode == D3DSIO_RET &&
        code[0].opcode == D3DSIO_CALL && code[1].opcode == D3DSIO_CALL &&
        code[0].destination == 3 && code[1].destination == 3 && code[3].opcode == D3DSIO_MOV);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex_tail[moves + 3 - APP_RUNOS_BOARD_INSTRUCTIONS].opcode == D3DSIO_RET);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
}

static void app_runos_test_addon_wddm_branch_limit(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    /* Eight IF/ELSE pairs consume all sixteen static flow slots. */
    UINT words[1 + 8 * 4 + 3 + 3 + 1], i, n = 0;
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(words)};
    words[n++] = D3DVS_VERSION(2, 0);
    for (i = 0; i < 8; ++i) {
        words[n++] = 0x01000000 | D3DSIO_IF;
        words[n++] = 0xe0e40800 | i;
        words[n++] = D3DSIO_ELSE;
        words[n++] = D3DSIO_ENDIF;
    }
    words[n++] = 0x02000000 | D3DSIO_MOV;
    words[n++] = 0xc00f0000;
    words[n++] = 0x90e40000;
    words[n++] = D3DSIO_NOP;
    words[n++] = D3DSIO_NOP;
    words[n++] = D3DSIO_NOP;
    words[n] = D3DSIO_END;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    words[n - 3] = 0x01000000 | D3DSIO_REP;
    words[n - 2] = 0xf0e40000;
    words[n - 1] = D3DSIO_ENDREP;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[n - 3] = 0x01000000 | D3DSIO_IF;
    words[n - 2] = 0xe0e40800;
    words[n - 1] = D3DSIO_ENDIF;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[n - 3] = words[n - 2] = D3DSIO_NOP;
    words[n - 1] = D3DSIO_MOV;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_invalid_branch(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    UINT words[] = {
        D3DVS_VERSION(2, 0), 0x01000000 | D3DSIO_IF, 0xe0e40800,
        0x02000000 | D3DSIO_MOV, 0xc00f0000, 0x90e40000,
        D3DSIO_ELSE, D3DSIO_ELSE, D3DSIO_ENDIF,
        0x02000000 | D3DSIO_MOV, 0xc00f0000, 0x90e40000, D3DSIO_END
    };
    static const UINT address[] = {
        D3DVS_VERSION(2, 0), 0x01000000 | D3DSIO_IF, 0xe0e40800,
        0x02000000 | D3DSIO_MOVA, 0xb0010000, 0x90e40000, D3DSIO_ENDIF,
        0x03000001, 0xc00f0000, 0xa0e42000, 0xb0000000, D3DSIO_END
    };
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(words)};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[6] = D3DSIO_NOP;
    words[7] = D3DSIO_NOP;
    words[2] = 0xe0e40810; /* b16 is out of range. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[2] = 0xe0e40800;
    words[9] = D3DSIO_END; /* No output when b0 is false. */
    vertex.Size -= 3 * sizeof(UINT);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[8] = D3DSIO_NOP; /* Missing ENDIF. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[1] = D3DSIO_NOP;
    words[2] = D3DSIO_NOP;
    words[8] = D3DSIO_ENDIF; /* Unmatched ENDIF after an unconditional write. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    vertex.Size = sizeof(address);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, address) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_texture_controls(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, HANDLE texture)
{
    UINT words[] = {
        D3DPS_VERSION(2, 0),
        0x0200001f, 0x80000000, 0xb00f0000,
        0x0200001f, 0x90000000, 0xa00f0800,
        0x03000042 | D3DSI_TEXLD_PROJECT, 0x800f0000, 0xb0e40000, 0xa0e40800,
        0x03000042 | D3DSI_TEXLD_BIAS, 0x800f0001, 0x80e40000, 0xa0e40800,
        0x02000001, 0x800f0800, 0x80e40001, D3DSIO_END
    };
    UINT kill[] = {
        D3DPS_VERSION(2, 0), 0x0200001f, 0x80000000, 0xb00f0000,
        0x01000000 | D3DSIO_TEXKILL, 0xb00f0000,
        0x02000001, 0x800f000b, 0xb0e40000,
        0x01000000 | D3DSIO_TEXKILL, 0x800f000b,
        0x02000001, 0x800f0800, 0x80e4000b, D3DSIO_END
    };
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(words)};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    const app_runos_board_instruction *op = strip->pixel.code;
    /* The preceding plain TEX requires a texture. TEXKILL alone does not. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(op[0].opcode == D3DSIO_TEX && !op[0].source[1].slot);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 0, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, pixel.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 0, texture) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.source_xrgb && op[0].source[1].slot == 1 &&
        op[1].source[1].slot == 2 && op[0].source[0].slot == 12 && !op[1].source[0].slot);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    words[7] |= D3DSI_TEXLD_BIAS; /* Projection and bias cannot combine. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == D3DERR_INVALIDCALL);
    words[7] = 0x03000042;
    words[13] = 0xa0e40000; /* c0 cannot supply the biased coordinates. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == D3DERR_INVALIDCALL);
    pixel.CodeSize = sizeof(kill);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 0, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, kill) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, pixel.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!strip->state.source_xrgb && op[0].opcode == D3DSIO_TEXKILL &&
        op[0].destination == 12 && op[2].opcode == D3DSIO_TEXKILL && op[2].destination == 11);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    kill[5] = 0xb0070000;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, kill) == D3DERR_INVALIDCALL);
    kill[5] = 0x800f0800; /* Cannot kill from oC0. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, kill) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_depth(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    D3DDDI_SURFACEINFO surface = {64, 32, 1};
    D3DDDIARG_CREATERESOURCE create = {0};
    D3DDDIARG_SETDEPTHSTENCIL depth;
    D3DDDIARG_RENDERSTATE enable = {D3DDDIRS_ZENABLE, D3DZB_TRUE};
    D3DDDIARG_RENDERSTATE compare = {D3DDDIRS_ZFUNC, D3DCMP_GREATER};
    D3DDDIARG_RENDERSTATE bias = {D3DDDIRS_DEPTHBIAS, 0x3e800000u}; /* 0.25 */
    D3DDDIARG_RENDERSTATE slope = {D3DDDIRS_SLOPESCALEDEPTHBIAS, 0xbf800000u}; /* -1 */
    UINT ordinary = app_runos_test_addon_wddm_bytes;
    D3DDDIARG_RENDERSTATE write = {D3DDDIRS_ZWRITEENABLE, FALSE};
    D3DDDIARG_CLEAR clear = {D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0x112233, 0.5f};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    UINT before = app_runos_test_addon_wddm_submitted;
    create.Format = D3DDDIFMT_D16;
    create.Pool = D3DDDIPOOL_VIDEOMEMORY;
    create.SurfCount = 1;
    create.pSurfList = &surface;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == D3DERR_NOTAVAILABLE);
    create.Flags.ZBuffer = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK);
    depth.hZBuffer = create.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 0, depth.hZBuffer) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetDepthStencil(device, &depth) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnClear(device, &clear, 0, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(((const app_runos_addon_wddm_command *)
        app_runos_test_addon_wddm_buffer)->color == 32768);
    clear.Flags |= D3DCLEAR_STENCIL;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnClear(device, &clear, 0, NULL) == D3DERR_INVALIDCALL);
    clear.Flags &= ~D3DCLEAR_STENCIL;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 2);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &enable) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.depth_func == D3DCMP_LESSEQUAL && strip->state.depth_write);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &compare) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &bias) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &slope) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_EXTENDED_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &write) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.depth_func == D3DCMP_GREATER && !strip->state.depth_write);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->depth_bias == 0.25f && strip->slope_bias == -1.0f);
    app_runos_test_addon_wddm_bytes = ordinary;
    bias.Value = slope.Value = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &bias) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &slope) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, depth.hZBuffer) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnClear(device, &clear, 0, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 4);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!strip->state.depth_func && !strip->state.depth_write);
}

static void app_runos_test_addon_wddm_stencil(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    static const D3DDDIARG_RENDERSTATE states[] = {
        {D3DDDIRS_ZENABLE, D3DZB_FALSE}, {D3DDDIRS_ZWRITEENABLE, TRUE},
        {D3DDDIRS_STENCILENABLE, TRUE}, {D3DDDIRS_STENCILREF, 0x123}, {D3DDDIRS_STENCILMASK, 0x7f},
        {D3DDDIRS_STENCILWRITEMASK, 0x81}, {D3DDDIRS_TWOSIDEDSTENCILMODE, TRUE},
        {D3DDDIRS_STENCILFAIL, D3DSTENCILOP_REPLACE}, {D3DDDIRS_STENCILZFAIL, D3DSTENCILOP_ZERO},
        {D3DDDIRS_STENCILPASS, D3DSTENCILOP_INCRSAT}, {D3DDDIRS_STENCILFUNC, D3DCMP_EQUAL},
        {D3DDDIRS_CCW_STENCILFAIL, D3DSTENCILOP_INVERT}, {D3DDDIRS_CCW_STENCILZFAIL, D3DSTENCILOP_DECRSAT},
        {D3DDDIRS_CCW_STENCILPASS, D3DSTENCILOP_INCR}, {D3DDDIRS_CCW_STENCILFUNC, D3DCMP_NOTEQUAL}
    };
    const app_runos_addon_wddm_command *cmd = (const app_runos_addon_wddm_command *)app_runos_test_addon_wddm_buffer;
    const app_runos_board_stencil *s = &strip->stencil;
    D3DDDI_SURFACEINFO surface = {64, 32, 1};
    D3DDDIARG_CREATERESOURCE create = {0};
    D3DDDIARG_SETDEPTHSTENCIL depth;
    D3DDDIARG_CLEAR clear = {D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 1.0f, 0x15a};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    D3DDDIARG_RENDERSTATE mask = {D3DDDIRS_STENCILWRITEMASK, 0};
    UINT i, ordinary = app_runos_test_addon_wddm_bytes;
    create.Format = D3DDDIFMT_D24S8;
    create.Pool = D3DDDIPOOL_VIDEOMEMORY;
    create.SurfCount = 1;
    create.pSurfList = &surface;
    create.Flags.ZBuffer = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &create) == S_OK);
    depth.hZBuffer = create.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetDepthStencil(device, &depth) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnClear(device, &clear, 0, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd->operation == APP_RUNOS_ADDON_WDDM_CLEAR && cmd->color == 0x5affffff);
    clear.Flags = D3DCLEAR_STENCIL;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnClear(device, &clear, 0, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd->operation == APP_RUNOS_ADDON_WDDM_CLEAR_STENCIL && cmd->color == 0x5a000000);
    clear.Flags = D3DCLEAR_ZBUFFER;
    clear.FillDepth = 0.5f;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnClear(device, &clear, 0, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(cmd->operation == APP_RUNOS_ADDON_WDDM_CLEAR_DEPTH && cmd->color == 0x800000);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_EXTENDED_BYTES;
    for (i = 0; i < ARRAYSIZE(states); ++i)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &states[i]) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.depth_func == D3DCMP_ALWAYS && !strip->state.depth_write);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(s->d24s8 && s->enabled && s->two_sided &&
        s->reference == 0x23 && s->read_mask == 0x7f && s->write_mask == 0x81);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(s->front.fail == D3DSTENCILOP_REPLACE && s->front.zfail == D3DSTENCILOP_ZERO &&
        s->front.pass == D3DSTENCILOP_INCRSAT && s->front.func == D3DCMP_EQUAL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(s->back.fail == D3DSTENCILOP_INVERT && s->back.zfail == D3DSTENCILOP_DECRSAT &&
        s->back.pass == D3DSTENCILOP_INCR && s->back.func == D3DCMP_NOTEQUAL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &mask) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK && !s->write_mask);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, depth.hZBuffer) == S_OK);
    app_runos_test_addon_wddm_bytes = ordinary;
}

static void app_runos_test_addon_wddm_invalid_positiont(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    static const D3DDDIVERTEXELEMENT invalid[] = {
        {1, 20, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0},
        {0, 22, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0},
        {0, 0, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_COLOR, 0},
        {0, 20, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0},
        {0, 20, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_FOG, 1}
    };
    D3DDDIVERTEXELEMENT fields[2] = {{0, 4, D3DDECLTYPE_FLOAT4, 0, D3DDECLUSAGE_POSITIONT, 0}};
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {2};
    UINT i;
    for (i = 0; i < ARRAYSIZE(invalid); ++i) {
        fields[1] = invalid[i];
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == D3DERR_INVALIDCALL);
    }
    layout.NumVertexElements = 1;
    fields[0].Type = D3DDECLTYPE_FLOAT3;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_positiont(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    HANDLE vertex, const app_runos_board_strip *strip)
{
    static const D3DDDIVERTEXELEMENT fields[] = {
        {0, 0, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_COLOR, 0},
        {0, 4, D3DDECLTYPE_FLOAT4, 0, D3DDECLUSAGE_POSITIONT, 0},
        {0, 20, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 1},
        {0, 28, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0},
        {0, 36, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_COLOR, 1},
        {0, 40, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 2},
        {0, 44, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 3},
        {0, 48, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 4},
        {0, 52, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 5},
        {0, 56, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 6},
        {0, 60, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 7},
        {0, 64, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_PSIZE, 0},
        {0, 68, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_FOG, 0}
    };
    static struct {
        DWORD color;
        FLOAT x, y, z, rhw, u1, v1, u0, v0;
        DWORD specular;
        FLOAT uv[6], size, fog;
    } points[] = {
        {0xffff0000u, 16, 8, 0.375f, 0.5f, 1, 0, 0, 1},
        {0xff00ff00u, 32, 8, 0.5f, 1},
        {0xff0000ffu, 16, 16, 0.5f, 2}
    };
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {1};
    D3DDDIARG_SETSTREAMSOURCEUM stream = {0, sizeof(points[0])};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    D3DDDIARG_DRAWINDEXEDPRIMITIVE indexed = {D3DPT_TRIANGLELIST, -1, 1, 3, 0, 1};
    D3DDDIARG_VIEWPORTINFO viewport = {8, 4, 32, 16}, reset = {0};
    D3DDDIARG_ZRANGE range = {0.25f, 0.75f}, normal = {0, 1};
    static const DWORD invalid_rhw[] = {0, 0x7f800000u, 0x7fc00000u, 1};
    UINT i, before = app_runos_test_addon_wddm_submitted;
    app_runos_test_addon_wddm_invalid_positiont(device, ops);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_COMPACT_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &stream, points) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields + 1) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    for (i = 0; i < ARRAYSIZE(invalid_rhw); ++i) {
        CopyMemory(&points[2].rhw, invalid_rhw + i, sizeof(FLOAT));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before);
    points[2].rhw = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    /* Target-sized viewport, no declaration color. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.width == 64 && strip->state.height == 32);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.code[1].destination == 58 &&
        strip->vertex.code[1].source[0].slot == 16);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->constants[0][0][0] == 0x3f800000u &&
        strip->constants[0][0][3] == 0x3f800000u);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);

    /* Bypass the bound VS. The caller next draws with that same VS. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, vertex) == S_OK);
    layout.NumVertexElements = ARRAYSIZE(fields);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetViewport(device, &viewport) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetZRange(device, &range) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_WIDE_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &indexed) == S_OK);
    /* Screen (16,8,3/8) at RHW 1/2 maps to clip (-1,1,3/4,2). */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[0][0][0] == 0xbf800000u &&
        strip->inputs[0][0][1] == 0x3f800000u && strip->inputs[0][0][2] == 0x3f400000u &&
        strip->inputs[0][0][3] == 0x40000000u && strip->inputs[2][0][3] == 0x3f000000u);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.near_z == 0 && strip->state.far_z == 1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.code[1].destination == 58 &&
        strip->inputs[0][1][0] == 0x3f800000u && !strip->inputs[0][1][2]);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.count == 13 &&
        strip->vertex.code[10].destination == 57 && strip->vertex.code[10].source[0].slot_hi == 1 &&
        strip->vertex.code[11].destination == 61 && strip->vertex.code[11].mask == 1 &&
        strip->vertex.code[12].destination == 60 && strip->vertex.code[12].mask == 1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.code[2].destination == 51 &&
        strip->vertex.code[3].destination == 49);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->extra_inputs[0][0][0] == 0x3f800000u &&
        strip->extra_inputs[0][1][1] == 0x3f800000u);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetViewport(device, &reset) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetZRange(device, &normal) == S_OK);
}

static void app_runos_test_addon_wddm_solid(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    UINT before;
    static const D3DDDIVERTEXELEMENT position = {0, 0, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_POSITION, 0};
    static const FLOAT points[3][2] = {{-1, -1}, {0, 1}, {1, -1}};
    static const UINT transform[] = {
        D3DVS_VERSION(2, 0), 0x0200001f, 0x80000000, 0x900f0000,
        0x05000051, 0xa00f0080, 0x3f800000, 0, 0, 0,
        0x03000005, 0x800f0000, 0x90e40000, 0xa0e400ff,
        0x04000004, 0x800f0001, 0x80e40000, 0xa0e40080, 0xa0e400ff,
        0x03000014, 0xc00f0000, 0x80e40001, 0xa0e400fc,
        0x02000000 | D3DSIO_LIT, 0xe00f0000, 0x80e40001, D3DSIO_END
    };
    static const UINT words[] = {
        D3DPS_VERSION(2, 0), 0x02000001, 0x800f0800, 0xa0e40000, D3DSIO_END
    };
    const app_runos_addon_wddm_command *cmd = (const app_runos_addon_wddm_command *)app_runos_test_addon_wddm_buffer;
    const app_runos_board_strip *strip = (const app_runos_board_strip *)(cmd + 1);
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {1};
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(transform)};
    D3DDDIARG_SETVERTEXSHADERCONST high = {255, 2};
    const FLOAT scale[4] = {2, 2, 2, 2};
    D3DDDIARG_SETSTREAMSOURCEUM stream = {0, sizeof(points[0])};
    D3DDDIARG_CREATEPIXELSHADER solid = {sizeof(words)};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLELIST, 0, 1};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &solid, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, solid.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &stream, points) == S_OK);
    /* The old POSITION + TEXCOORD layout cannot fit this stride. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, &position) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConst(device, &high, scale) == D3DERR_INVALIDCALL);
    high.Count = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderConst(device, &high, scale) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, transform) == S_OK);
    app_runos_test_addon_wddm_positiont(device, ops, vertex.ShaderHandle, strip);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &stream, points) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    before = app_runos_test_addon_wddm_submitted;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!cmd->source_width && app_runos_test_addon_wddm_submitted == before + 1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->constants[0][0][0] == 0x3f800000u &&
        strip->constants[0][1][0] == 0x40000000u && !strip->constants[0][2][0]);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.code[0].source[1].slot ==
        strip->vertex.code[1].source[2].slot);
    /* M4x4 rows c252..255. c255 already occupies packed slot 1. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.count == 7 && strip->vertex.code[6].opcode == D3DSIO_LIT &&
        strip->vertex.code[2].opcode == D3DSIO_DP4 && strip->vertex.code[2].mask == 1 &&
        strip->vertex.code[5].mask == 8 && strip->vertex.code[5].source[1].slot ==
        strip->vertex.code[0].source[1].slot);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[2][0][0] == 0x3f800000u && strip->inputs[2][0][1] == 0xbf800000u);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[2][0][3] == 0x3f800000u && !strip->inputs[2][1][3]);
    app_runos_test_addon_wddm_depth(device, ops, strip);
    app_runos_test_addon_wddm_stencil(device, ops, strip);
    app_runos_test_addon_wddm_index_buffers(device, ops, strip);
    app_runos_test_addon_wddm_raster(device, ops);
    app_runos_test_addon_wddm_points_lines(device, ops, strip);
    app_runos_test_addon_wddm_branch(device, ops, strip);
    app_runos_test_addon_wddm_invalid_branch(device, ops);
    app_runos_test_addon_wddm_calls(device, ops, strip);
    app_runos_test_addon_wddm_shared_call(device, ops, strip);
    app_runos_test_addon_wddm_branch_limit(device, ops);
    app_runos_test_addon_wddm_relative(device, ops, strip);
    app_runos_test_addon_wddm_loops(device, ops, strip);
    app_runos_test_addon_wddm_extended(device, ops, strip);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, solid.ShaderHandle) == S_OK);
}

static void app_runos_test_addon_wddm_invalid_semantics(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    UINT vs[] = {
        D3DVS_VERSION(2, 0),
        0x0200001f, 0x80000000, 0x900f000f,
        0x0200001f, 0x8000000a, 0x900f0010,
        0x02000001, 0xc00f0000, 0x90e4000f, D3DSIO_END
    };
    UINT ps[] = {D3DPS_VERSION(2, 0), 0x0200001f, 0x80000000, 0xb00f0008,
        0x02000001, 0x800f0800, 0xa0e40000, D3DSIO_END};
    D3DDDIVERTEXELEMENT fields[] = {
        {0, 0, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_COLOR, 0},
        {0, 8, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_COLOR, 0}
    };
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {2};
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(vs)};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(ps)};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == D3DERR_INVALIDCALL);
    fields[1].UsageIndex = 1;
    fields[1].Stream = 16;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == D3DERR_INVALIDCALL);
    vs[6] = vs[3]; /* v15 declared twice. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == D3DERR_INVALIDCALL);
    vs[6] = 0x900f0002;
    vs[5] = vs[2]; /* Duplicate POSITION0 across two registers. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == D3DERR_INVALIDCALL);
    vs[5] = 0x8000000a;
    vs[9] = 0x90e40000; /* Explicit declarations disable implicit v0. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == D3DERR_INVALIDCALL);
    vs[9] = 0x90e4000f;
    vs[8] |= D3DSPDM_PARTIALPRECISION;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    ps[3] = 0x900f0002;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    ps[3] = 0xb00f0000;
    ps[5] |= D3DSPDM_MSAMPCENTROID;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_packed(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, const D3DDDIVERTEXELEMENT *original, const D3DDDIARG_DRAWPRIMITIVE *draw)
{
    static const struct { BYTE type; UINT data[2], expected[4]; } tests[] = {
        {D3DDECLTYPE_UBYTE4, {0x04030201}, {0x3f800000,0x40000000,0x40400000,0x40800000}},
        {D3DDECLTYPE_UBYTE4N, {0xff0000ff}, {0x3f800000,0,0,0x3f800000}},
        {D3DDECLTYPE_SHORT2, {0x0002ffff}, {0xbf800000,0x40000000,0,0x3f800000}},
        {D3DDECLTYPE_SHORT2N, {0x7fff8000}, {0xbf800000,0x3f800000,0,0x3f800000}},
        {D3DDECLTYPE_SHORT4, {0x0002ffff,0x00040003}, {0xbf800000,0x40000000,0x40400000,0x40800000}},
        {D3DDECLTYPE_SHORT4N, {0x7fff8000,0x00008001}, {0xbf800000,0x3f800000,0xbf800000,0}}
    };
    D3DDDIVERTEXELEMENT fields[8];
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {ARRAYSIZE(fields)};
    D3DDDIARG_SETSTREAMSOURCEUM stream = {0, 8};
    UINT i, j;
    __movsb((BYTE *)fields, (const BYTE *)original, sizeof(fields));
    for (i = 0; i < ARRAYSIZE(tests); ++i) {
        UINT data[4];
        data[2] = tests[i].data[0];
        data[3] = tests[i].data[1];
        fields[0].Type = tests[i].type;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &stream, data) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, draw, NULL) == S_OK);
        for (j = 0; j < 4; ++j)
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->extra_inputs[0][13][j] == tests[i].expected[j]);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    }
}

/* Stream zero uses user memory. Seven views of the same buffer have
 * independent strides and offsets. VStart selects the second record. */
static void app_runos_test_addon_wddm_streams(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip)
{
    static const D3DDDIVERTEXELEMENT fields[] = {
        {0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0},
        {1, 0, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_COLOR, 0},
        {2, 0, D3DDECLTYPE_FLOAT4, 0, D3DDECLUSAGE_TEXCOORD, 7},
        {3, 0, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 1},
        {4, 0, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_FOG, 0},
        {5, 0, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_COLOR, 1},
        {6, 0, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 2},
        {15, 4, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 3}
    };
    static UINT data[8][8] = {
        {0, 0, 0, 0x3f800000}, {0, 0xffff0000}, {0, 0, 0, 0, 0x40400000},
        {0, 0x40800000}, {0x40a00000}, {0, 0, 0x40c00000}, {0, 0x40e00000},
        {0, 0, 0, 0, 0, 0, 0, 0x41000000}
    };
    static const UINT strides[] = {12, 4, 16, 4, 0, 8, 4};
    D3DDDI_SURFACEINFO surface = {sizeof(data), 1, 1};
    D3DDDIARG_CREATERESOURCE resource = {0};
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {ARRAYSIZE(fields)};
    D3DDDIARG_SETSTREAMSOURCE source = {16, NULL, 4, 8};
    D3DDDIARG_SETSTREAMSOURCEUM user = {16, 4};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_POINTLIST, 1, 1};
    UINT i, before = app_runos_test_addon_wddm_submitted;
    surface.pSysMem = data;
    resource.Format = D3DDDIFMT_VERTEXDATA;
    resource.Pool = D3DDDIPOOL_SYSTEMMEM;
    resource.Flags.VertexBuffer = 1;
    resource.SurfCount = 1;
    resource.pSurfList = &surface;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &resource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &user, data[0]) == D3DERR_INVALIDCALL);
    user.Stream = 0;
    user.Stride = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &user, data[0]) == D3DERR_INVALIDCALL);
    user.Stride = strides[0];
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &user, data[0]) == S_OK);
    user.Stream = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &user, data[1]) == D3DERR_INVALIDCALL);
    source.hVertexBuffer = resource.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &source) == D3DERR_INVALIDCALL);
    for (i = 1; i < ARRAYSIZE(strides); ++i) {
        source.Stream = i;
        source.Offset = i * sizeof(data[0]);
        source.Stride = strides[i];
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &source) == S_OK);
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    source.Stream = 15;
    source.Stride = 8;
    source.Offset = sizeof(data) - 16;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &source) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_WIDE_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->extra_inputs[0][13][0] == data[0][3] &&
        strip->extra_inputs[0][0][0] == 0x3f800000 && !strip->extra_inputs[0][0][1] &&
        strip->extra_inputs[0][3][0] == data[2][4] && strip->inputs[0][0][0] == data[3][1]);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->extra_inputs[0][1][0] == data[4][0] &&
        strip->inputs[0][1][0] == data[5][2] && strip->extra_inputs[0][4][0] == data[6][1] &&
        strip->extra_inputs[0][5][0] == data[7][7]);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_WIDE_BYTES;
    app_runos_test_addon_wddm_packed(device, ops, strip, fields, &draw);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 7);
    before = app_runos_test_addon_wddm_submitted;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    user.Stream = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &user, data[0]) == S_OK);
    source.Offset += 4;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &source) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, resource.hResource) == S_OK);
    draw.VStart = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
}

/* Neither stream order nor shader declaration order determines the register. */
static void app_runos_test_addon_wddm_semantics(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, BOOL deferred)
{
    static const D3DDDIVERTEXELEMENT fields[] = {
        {0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0},
        {0, 12, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_COLOR, 0},
        {0, 16, D3DDECLTYPE_FLOAT4, 0, D3DDECLUSAGE_TEXCOORD, 7},
        {0, 32, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 1},
        {0, 36, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_FOG, 0},
        {0, 40, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 2},
        {0, 44, D3DDECLTYPE_FLOAT1, 0, D3DDECLUSAGE_TEXCOORD, 3},
        {0, 48, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_COLOR, 1}
    };
    static const struct {
        FLOAT position[3];
        DWORD color;
        FLOAT uv[4], u, fog, extra[2], secondary[2];
    } points[4] = {
        {{0}}, {{-1, 2, 3}, 0x55ff0000u, {4, 5, 6, 7}, 8, .25f, {0, 0}, {9, 10}}
    };
    static const FLOAT expected[][4] = {
        {8, 0, 0, 1}, {9, 10, 0, 1}, {1, 0, 0, 1.0f / 3}, {4, 5, 6, 7}, {-1, 2, 3, 1}, {.25f, 0, 0, 1}
    };
    const UINT *actual[] = {strip->inputs[0][0], strip->inputs[0][1], strip->extra_inputs[0][0],
        strip->extra_inputs[0][3], strip->extra_inputs[0][13], strip->extra_inputs[0][1]};
    static const UINT vs[] = {
        D3DVS_VERSION(2, 0),
        0x0200001f, 0x80070005, 0x900f0005, /* texcoord7 v5 */
        0x0200001f, 0x8000000b, 0x900f0003, /* fog v3 */
        0x0200001f, 0x80000000, 0x900f000f, /* position v15 */
        0x0200001f, 0x8001000a, 0x900f0001, /* color1 v1 */
        0x0200001f, 0x80010005, 0x900f0000, /* texcoord1 v0 */
        0x0200001f, 0x8000000a, 0x900f0002, /* color0 v2 */
        0x0200001f, 0x80020005, 0x900f0006, /* texcoord2 v6 */
        0x0200001f, 0x80030005, 0x900f0007, /* texcoord3 v7 */
        0x02000001, 0xc00f0000, 0x90e4000f,
        0x02000001, 0xe00f0007, 0x90e40005,
        0x02000001, 0xe00f0001, 0x90e40000,
        0x02000001, 0xd00f0000, 0x90e40002,
        0x02000001, 0xd00f0001, 0x90e40001,
        0x02000001, 0xc0010001, 0x90000003,
        0x02000001, 0xe00f0002, 0x90e40006,
        0x02000001, 0xe00f0003, 0x90e40007, D3DSIO_END
    };
    static const UINT ps[] = {
        D3DPS_VERSION(2, 0),
        0x0200001f, 0x80000000, 0xb00f0007,
        0x0200001f, 0x80000000, 0x900f0000,
        0x0200001f, 0x80000000, 0x900f0001,
        0x01000000 | D3DSIO_TEXKILL, 0xb00f0007,
        0x02000001, 0x800f0000, 0xb0e40007,
        0x02000001, 0x800f0001, 0x90e40000,
        0x02000001, 0x800f0800, 0x90e40001, D3DSIO_END
    };
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(vs)};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(ps)};
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {ARRAYSIZE(fields) - 1};
    D3DDDIARG_SETSTREAMSOURCEUM stream = {0, sizeof(points[0])};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_POINTLIST, 1, 1};
    const app_runos_board_instruction *v = strip->vertex.code, *p = strip->pixel.code;
    UINT i, j, before = app_runos_test_addon_wddm_submitted;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, pixel.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &stream, points) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    /* COLOR0 must not substitute for missing COLOR1. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    ++layout.NumVertexElements;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    if (deferred) {
        D3DDDIARG_RENDERSTATE blend = {D3DDDIRS_SRCBLEND, D3DBLEND_BLENDFACTOR};
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &blend) == S_OK);
        blend.State = D3DDDIRS_BLENDFACTOR;
        blend.Value = 0x80402010u;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &blend) == S_OK);
        draw.PrimitiveType = D3DPT_TRIANGLELIST;
        for (i = 0; i < 3; ++i) {
            draw.VStart = i & 1;
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
        }
        blend.Value = 0xffffffffu;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &blend) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnFlush(device) == S_OK && app_runos_test_addon_wddm_submitted == before + 1);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
        return;
    }
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_WIDE_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 1);
    for (i = 0; i < ARRAYSIZE(actual); ++i) {
        UINT value[4];
        CopyMemory(value, expected[i], sizeof(value));
        for (j = 0; j < 4; ++j) APP_RUNOS_TEST_ADDON_WDDM_CHECK(actual[i][j] == value[j]);
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(v[0].source[0].slot_hi == 1 && v[0].source[0].slot == 29);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(v[1].destination == 57 && v[2].destination == 51);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(v[3].destination == 58 && v[4].destination == 59);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(v[5].destination == 60 && v[5].source[0].slot == 17);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(p[0].destination == 19);
    for (i = 1; i <= 3; ++i) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(p[i].source[0].slot_hi == 1);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(p[i].source[0].slot == 21 + i);
    }
    app_runos_test_addon_wddm_streams(device, ops, strip);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
}

static void app_runos_test_addon_wddm_channels(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, UINT count, int rgb, int rgb2, int alpha, int alpha2)
{
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_POINTLIST, 0, 1};
    const app_runos_board_instruction *op = strip->pixel.code;
    const int slots[][2] = {{rgb, rgb2}, {alpha, alpha2}};
    UINT i, j;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->pixel.count == count);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.source_xrgb == (count == 3));
    if (count == 3) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(op->opcode == D3DSIO_TEX);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!op->destination);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(op->source[0].slot == 12);
        ++op;
    }
    for (i = 0; i < (count == 1 ? 1u : 2u); ++i, ++op) {
        UINT args = slots[i][1] < 0 ? 1 : 2;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(op->opcode == (args == 1 ? D3DSIO_MOV : D3DSIO_MUL));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(op->destination == 48);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(op->mask == (count == 1 ? 15 : i ? 8 : 7));
        for (j = 0; j < args; ++j)
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(op->source[j].slot + 256 * op->source[j].slot_hi == slots[i][j]);
    }
}

static void app_runos_test_addon_wddm_fixed_stage(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, HANDLE texture)
{
    static const D3DDDIARG_TEXTURESTAGESTATE selectors[] = {
        {0, D3DDDITSS_COLOROP, D3DTOP_SELECTARG1},
        {0, D3DDDITSS_COLORARG1, D3DTA_DIFFUSE},
        {0, D3DDDITSS_COLORARG2, D3DTA_TEXTURE},
        {0, D3DDDITSS_ALPHAOP, D3DTOP_SELECTARG2},
        {0, D3DDDITSS_ALPHAARG1, D3DTA_CURRENT},
        {0, D3DDDITSS_ALPHAARG2, D3DTA_TEXTURE}
    };
    D3DDDIARG_TEXTURESTAGESTATE stage = {8, D3DDDITSS_COLOROP, D3DTOP_MODULATE};
    enum { sampled = 0, diffuse = 279 };
    UINT i;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 0, texture) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &stage) == D3DERR_INVALIDCALL);
    stage.Stage = 0;
    stage.Value = D3DTOP_ADD;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &stage) == D3DERR_NOTAVAILABLE);
    stage.State = D3DDDITSS_ALPHAARG1;
    stage.Value = D3DTA_SPECULAR;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &stage) == D3DERR_NOTAVAILABLE);
    /* Rejected states leave the default texture * diffuse RGB and texture alpha intact. */
    app_runos_test_addon_wddm_channels(device, ops, strip, 3, sampled, diffuse, sampled, -1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 0, NULL) == S_OK);
    app_runos_test_addon_wddm_channels(device, ops, strip, 1, diffuse, -1, 0, -1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 0, texture) == S_OK);
    for (i = 0; i < ARRAYSIZE(selectors); ++i)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &selectors[i]) == S_OK);
    app_runos_test_addon_wddm_channels(device, ops, strip, 3, diffuse, -1, sampled, -1);
    stage.State = D3DDDITSS_ALPHAOP;
    stage.Value = D3DTOP_MODULATE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &stage) == S_OK);
    app_runos_test_addon_wddm_channels(device, ops, strip, 3, diffuse, -1, diffuse, sampled);
    stage.Value = D3DTOP_DISABLE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &stage) == S_OK);
    /* Both components now ignore the bound texture. Omit sampling and its allocation. */
    app_runos_test_addon_wddm_channels(device, ops, strip, 2, diffuse, -1, diffuse, -1);
    stage.State = D3DDDITSS_COLOROP;
    stage.Value = D3DTOP_SELECTARG2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &stage) == S_OK);
    app_runos_test_addon_wddm_channels(device, ops, strip, 3, sampled, -1, diffuse, -1);
    stage.Value = D3DTOP_DISABLE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &stage) == S_OK);
    app_runos_test_addon_wddm_channels(device, ops, strip, 1, diffuse, -1, 0, -1);
}

static void app_runos_test_addon_wddm_chain(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, HANDLE last)
{
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_POINTLIST, 0, 1};
    D3DDDIARG_TEXTURESTAGESTATE state = {0};
    const app_runos_board_instruction *code = strip->pixel.code;
    UINT i;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 7, last) == S_OK);
    for (i = 0; i < 8; ++i) {
        state.Stage = i;
        state.State = D3DDDITSS_COLORARG1;
        state.Value = i && i < 7 ? D3DTA_CURRENT : D3DTA_TEXTURE;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &state) == S_OK);
        state.State = D3DDDITSS_COLOROP;
        state.Value = i == 7 ? D3DTOP_MODULATE : D3DTOP_SELECTARG1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &state) == S_OK);
    }
    app_runos_test_addon_wddm_bytes = sizeof(*strip);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->pixel.count == 18 && code[1].destination == 1 &&
        code[15].opcode == D3DSIO_TEX && code[15].source[1].swizzle == 7 &&
        code[15].source[0].slot + 256 * code[15].source[0].slot_hi == 278 &&
        code[16].opcode == D3DSIO_MUL && code[16].source[1].slot == 1 &&
        code[16].destination == 48 && code[17].source[0].slot == 1);
    state.Stage = 1;
    state.Value = D3DTOP_DISABLE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &state) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    app_runos_test_addon_wddm_channels(device, ops, strip, 3, 0, -1, 279, -1);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 7, NULL) == S_OK);
}

/* Left and top count pixels in the DDI. All pitches and pointers count bytes. */
static void app_runos_test_addon_wddm_block_lock(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    HANDLE resource, UINT pitch, UINT bytes)
{
    D3DDDIARG_LOCK lock = {0};
    D3DDDIARG_UNLOCK unlock = {0};
    RECT area = {3, 4, 8, 8};
    lock.hResource = unlock.hResource = resource;
    lock.Flags.AreaValid = lock.Flags.WriteOnly = 1;
    lock.Area = area;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    lock.Area.left = 4;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == S_OK && lock.Pitch == pitch &&
        lock.SlicePitch == 3 * pitch && lock.pSurfData == (BYTE *)app_runos_test_addon_wddm_pixels + pitch + bytes);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUnlock(device, &unlock) == S_OK);
}

/* Copy two blocks per row from a padded system texture. Reuse the sparse
 * shader, with the uploaded texture at s15 and XRGB at s0. */
static void app_runos_test_addon_wddm_sample(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, const D3DDDIARG_DRAWPRIMITIVE *draw,
    D3DDDIFORMAT format, UINT encoding, UINT bytes)
{
    BYTE pixels[3 * 4 * 16];
    BYTE *mapped = (BYTE *)app_runos_test_addon_wddm_pixels;
    LONG side = bytes <= 4 ? 1 : 4;
    UINT row, i, pitch = (5 * bytes + 3u) & ~3u;
    D3DDDI_SURFACEINFO surface = {5 * side, 3 * side, 1};
    D3DDDIARG_CREATERESOURCE texture = {0};
    D3DDDIARG_TEXBLT upload = {NULL, NULL, 0, {3 * side, side}, {side, side, 3 * side, 3 * side}};
    D3DDDIARG_SETRENDERTARGET target = {0};
    texture.Format = format;
    texture.Pool = D3DDDIPOOL_VIDEOMEMORY;
    texture.SurfCount = texture.MipLevels = 1;
    texture.pSurfList = &surface;
    texture.Flags.Texture = texture.Flags.RenderTarget = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_NOTAVAILABLE);
    texture.Flags.RenderTarget = 0;
    if (side == 4) {
        --surface.Width;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_NOTAVAILABLE);
        ++surface.Width;
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    target.hRenderTarget = upload.hDstResource = texture.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderTarget(device, &target) == D3DERR_INVALIDCALL);
    if (side == 4) app_runos_test_addon_wddm_block_lock(device, ops, texture.hResource, pitch, bytes);
    texture.hResource = NULL;
    texture.Pool = D3DDDIPOOL_SYSTEMMEM;
    surface.Width = 3 * side;
    for (i = 0; i < sizeof(pixels); ++i) pixels[i] = (BYTE)(i + 1);
    surface.pSysMem = pixels;
    surface.SysMemPitch = 4 * bytes;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    upload.hSrcResource = texture.hResource;
    if (side == 4) {
        --upload.DstPoint.y;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnTexBlt(device, &upload) == D3DERR_INVALIDCALL);
        ++upload.DstPoint.y;
    }
    SecureZeroMemory(mapped, sizeof(app_runos_test_addon_wddm_pixels));
    app_runos_test_addon_wddm_unlocked = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnTexBlt(device, &upload) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_unlocked == 17);
    for (row = 1; row <= 2; ++row) {
        BYTE *start = mapped + row * pitch + 3 * bytes;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!start[-1] && !start[2 * bytes]);
        for (i = 0; i < 2 * bytes; ++i)
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(start[i] == pixels[row * surface.SysMemPitch + bytes + i]);
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, upload.hSrcResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 15, upload.hDstResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.source_xrgb == APP_RUNOS_BOARD_XRGB &&
        strip->textures[14].xrgb == encoding && strip->textures[14].width == 5u * side);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.address_v == (APP_RUNOS_BOARD_SRGB_READ | D3DTADDRESS_WRAP) &&
        strip->textures[14].address_v == (D3DTADDRESS_CLAMP | (side == 4 ? APP_RUNOS_BOARD_SRGB_READ : 0)));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, upload.hDstResource) == S_OK);
}

/* The last two DXT1 levels still consume one complete block each. */
static void app_runos_test_addon_wddm_mips(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, const D3DDDIARG_DRAWPRIMITIVE *draw)
{
    static const D3DDDIARG_TEXTURESTAGESTATE filters[] = {
        {15, D3DDDITSS_MIPFILTER, D3DTEXF_LINEAR}, {15, D3DDDITSS_MINFILTER, D3DTEXF_ANISOTROPIC},
        {15, D3DDDITSS_MAXANISOTROPY, 2}, {15, D3DDDITSS_MAGFILTER, D3DTEXF_ANISOTROPIC},
        {15, D3DDDITSS_MAXMIPLEVEL, 1}, {15, D3DDDITSS_ADDRESSU, D3DTADDRESS_CLAMP}
    };
    BYTE pixels[64], *mapped = (BYTE *)app_runos_test_addon_wddm_pixels;
    D3DDDI_SURFACEINFO levels[4];
    D3DDDIARG_CREATERESOURCE texture;
    D3DDDIARG_TEXBLT upload = {NULL, NULL, 0, {0,0}, {0,0,8,8}};
    D3DDDIARG_BLT blt = {NULL, 2, {0,0,2,2}, NULL, 2, {0,0,2,2}};
    D3DDDIARG_LOCK lock;
    D3DDDIARG_UNLOCK unlock = {0};
    UINT i;
    SecureZeroMemory(&lock, sizeof(lock));
    SecureZeroMemory(&texture, sizeof(texture));
    texture.Format = D3DDDIFMT_DXT1;
    texture.Flags.Texture = 1;
    texture.Pool = D3DDDIPOOL_VIDEOMEMORY;
    texture.MipLevels = texture.SurfCount = ARRAYSIZE(levels);
    SecureZeroMemory(levels, sizeof(levels));
    for (i = 0; i < ARRAYSIZE(levels); ++i) {
        levels[i].Width = levels[i].Height = 8u >> i;
        levels[i].Depth = 1;
    }
    texture.pSurfList = levels;
    levels[2].Width = 3;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_INVALIDCALL);
    levels[2].Width = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    lock.hResource = unlock.hResource = upload.hDstResource = blt.hDstResource = texture.hResource;
    texture.hResource = NULL;
    texture.Pool = D3DDDIPOOL_SYSTEMMEM;
    for (i = 0; i < sizeof(pixels); ++i) pixels[i] = (BYTE)(i + 1);
    levels[0].pSysMem = pixels;
    levels[0].SysMemPitch = 20;
    for (i = 1; i < ARRAYSIZE(levels); ++i) {
        levels[i].pSysMem = pixels + 32 + i * 8;
        levels[i].SysMemPitch = 8;
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    upload.hSrcResource = blt.hSrcResource = texture.hResource;
    SecureZeroMemory(levels, sizeof(levels));
    SecureZeroMemory(mapped, sizeof(app_runos_test_addon_wddm_pixels));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnTexBlt(device, &upload) == S_OK);
    for (i = 0; i < 56; ++i)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(mapped[i] == pixels[i + (i < 16 ? 0 : i < 32 ? 4 : 8)]);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!mapped[56]);
    pixels[48] = 113;
    pixels[56] = 115;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnBlt(device, &blt) == S_OK && mapped[40] == 113 && mapped[48] == 57);
    lock.Flags.WriteOnly = 1;
    lock.SubResourceIndex = unlock.SubResourceIndex = 4;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUnlock(device, &unlock) == D3DERR_INVALIDCALL);
    lock.SubResourceIndex = unlock.SubResourceIndex = 3;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == S_OK && lock.pSurfData == mapped + 48 &&
        lock.Pitch == 8 && lock.SlicePitch == 8);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUnlock(device, &unlock) == S_OK);
    for (i = 0; i < ARRAYSIZE(filters); ++i)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, filters + i) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 15, upload.hDstResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->textures[14].xrgb == APP_RUNOS_BOARD_BC1 &&
        strip->textures[14].address_u == 0x13 && strip->textures[14].min_filter == 0x23 &&
        strip->textures[14].mag_filter == 0x13);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, upload.hSrcResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, upload.hDstResource) == S_OK);
}

/* Six independent L8 chains. Each face occupies 4 + 2 + 1 DWORD rows. */
static HANDLE app_runos_test_addon_wddm_cube(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    enum { chain = 3, stride = 28, count = APP_RUNOS_BOARD_CUBE_FACES * chain };
    D3DDDI_SURFACEINFO levels[count];
    D3DDDIARG_CREATERESOURCE texture;
    D3DDDIARG_TEXBLT upload = {NULL, NULL, 0, {0,0}, {0,0,4,4}};
    D3DDDIARG_LOCK lock;
    D3DDDIARG_UNLOCK unlock = {0};
    BYTE pixels[count][16], *mapped = (BYTE *)app_runos_test_addon_wddm_pixels;
    UINT i, face;
    SecureZeroMemory(&lock, sizeof(lock));
    SecureZeroMemory(&texture, sizeof(texture));
    SecureZeroMemory(levels, sizeof(levels));
    for (i = 0; i < count; ++i) levels[i].Width = levels[i].Height = 4u >> (i % chain);
    texture.Format = D3DDDIFMT_L8;
    texture.Flags.CubeMap = 1;
    texture.Pool = D3DDDIPOOL_VIDEOMEMORY;
    texture.MipLevels = chain;
    texture.pSurfList = levels;
    texture.SurfCount = count - 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_NOTAVAILABLE);
    texture.SurfCount = count;
    levels[0].Height = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_NOTAVAILABLE);
    levels[0].Height = 4;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    lock.hResource = unlock.hResource = upload.hDstResource = texture.hResource;
    texture.hResource = NULL;
    texture.Pool = D3DDDIPOOL_SYSTEMMEM;
    texture.Flags.Texture = 1;
    for (i = 0; i < count; ++i) {
        levels[i].pSysMem = pixels[i];
        levels[i].SysMemPitch = levels[i].Width;
        SecureZeroMemory(pixels[i], sizeof(pixels[i]));
        pixels[i][0] = (BYTE)(i + 1);
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    upload.hSrcResource = texture.hResource;
    SecureZeroMemory(mapped, sizeof(app_runos_test_addon_wddm_pixels));
    for (face = 0; face < APP_RUNOS_BOARD_CUBE_FACES; ++face) {
        const BYTE *base = mapped + face * stride;
        upload.CubeMapFace = face;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnTexBlt(device, &upload) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(base[0] == chain * face + 1 && base[16] == chain * face + 2 &&
            base[24] == chain * face + 3 && !base[stride]);
    }
    upload.CubeMapFace = APP_RUNOS_BOARD_CUBE_FACES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnTexBlt(device, &upload) == D3DERR_INVALIDCALL);
    lock.Flags.WriteOnly = 1;
    lock.SubResourceIndex = unlock.SubResourceIndex = count - 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == S_OK && lock.Pitch == 4 &&
        lock.SlicePitch == 4 && lock.pSurfData == mapped + APP_RUNOS_BOARD_CUBE_FACES * stride - 4);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUnlock(device, &unlock) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, upload.hSrcResource) == S_OK);
    return upload.hDstResource;
}

static HANDLE app_runos_test_addon_wddm_volume(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    D3DDDI_SURFACEINFO levels[3];
    D3DDDIARG_CREATERESOURCE texture;
    D3DDDIARG_VOLUMEBLT upload = {NULL, NULL, 0, 0, 0, {0,0,4,4,0,4}};
    D3DDDIARG_LOCK lock;
    D3DDDIARG_UNLOCK unlock = {0};
    BYTE pixels[3][96], *mapped = (BYTE *)app_runos_test_addon_wddm_pixels;
    UINT i;
    SecureZeroMemory(&lock, sizeof(lock));
    SecureZeroMemory(&texture, sizeof(texture));
    SecureZeroMemory(levels, sizeof(levels));
    for (i = 0; i < ARRAYSIZE(levels); ++i)
        levels[i].Width = levels[i].Height = levels[i].Depth = 4u >> i;
    texture.Format = D3DDDIFMT_L8;
    texture.Flags.Volume = 1;
    texture.Pool = D3DDDIPOOL_VIDEOMEMORY;
    texture.MipLevels = texture.SurfCount = ARRAYSIZE(levels);
    texture.pSurfList = levels;
    levels[1].Depth = 3;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_INVALIDCALL);
    levels[1].Depth = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    lock.hResource = unlock.hResource = upload.hDstResource = texture.hResource;
    texture.hResource = NULL;
    texture.Pool = D3DDDIPOOL_SYSTEMMEM;
    texture.Flags.Texture = 1;
    SecureZeroMemory(pixels, sizeof(pixels));
    for (i = 0; i < ARRAYSIZE(levels); ++i) {
        levels[i].pSysMem = pixels[i];
        levels[i].SysMemPitch = 5;
        levels[i].SysMemSlicePitch = 24;
    }
    pixels[0][3 * 24 + 3 * 5 + 3] = 31;
    pixels[1][24 + 5 + 1] = 47;
    pixels[2][0] = 63;
    levels[0].SysMemSlicePitch = 19;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_INVALIDCALL);
    levels[0].SysMemSlicePitch = 24;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    upload.hSrcResource = texture.hResource;
    upload.DstZ = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnVolBlt(device, &upload) == D3DERR_INVALIDCALL);
    upload.DstZ = 0;
    SecureZeroMemory(mapped, sizeof(app_runos_test_addon_wddm_pixels));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnVolBlt(device, &upload) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(mapped[63] == 31 && mapped[77] == 47 && mapped[80] == 63 && !mapped[81]);
    lock.Flags.WriteOnly = lock.Flags.BoxValid = 1;
    lock.SubResourceIndex = unlock.SubResourceIndex = 1;
    lock.Box.Left = lock.Box.Top = lock.Box.Front = 1;
    lock.Box.Right = lock.Box.Bottom = 2;
    lock.Box.Back = 3;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    lock.Box.Back = 2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == S_OK && lock.Pitch == 4 &&
        lock.SlicePitch == 8 && lock.pSurfData == mapped + 77);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUnlock(device, &unlock) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, upload.hSrcResource) == S_OK);
    return upload.hDstResource;
}

static void app_runos_test_addon_wddm_autogen(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, const D3DDDIARG_DRAWPRIMITIVE *draw, UINT faces)
{
    D3DDDI_SURFACEINFO surfaces[APP_RUNOS_BOARD_CUBE_FACES];
    D3DDDIARG_CREATERESOURCE texture;
    D3DDDIARG_LOCK lock;
    D3DDDIARG_UNLOCK unlock = {0};
    D3DDDIARG_GENERATEMIPSUBLEVELS generate = {NULL, D3DDDITEXF_POINT};
    D3DDDIARG_RENDERSTATE write = {D3DDDIRS_SRGBWRITEENABLE, TRUE};
    D3DDDIARG_RENDERSTATE mask = {D3DDDIRS_COLORWRITEENABLE, 5};
    D3DDDIARG_TEXTURESTAGESTATE sampler = {15, D3DDDITSS_SRGBTEXTURE, TRUE};
    UINT i;
    SecureZeroMemory(&texture, sizeof(texture));
    SecureZeroMemory(&lock, sizeof(lock));
    SecureZeroMemory(surfaces, sizeof(surfaces));
    for (i = 0; i < faces; ++i) surfaces[i].Width = surfaces[i].Height = 4;
    texture.Pool = D3DDDIPOOL_VIDEOMEMORY;
    texture.Flags.AutogenMipmap = 1;
    texture.Flags.Texture = 1;
    texture.Flags.CubeMap = faces > 1;
    texture.MipLevels = 1;
    texture.SurfCount = faces;
    texture.pSurfList = surfaces;
    texture.Format = D3DDDIFMT_L8;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == D3DERR_NOTAVAILABLE);
    texture.Format = D3DDDIFMT_X8R8G8B8;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateResource(device, &texture) == S_OK);
    lock.hResource = unlock.hResource = generate.hResource = texture.hResource;
    lock.Flags.WriteOnly = 1;
    lock.SubResourceIndex = faces;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    for (i = 0; i < faces; ++i) {
        lock.SubResourceIndex = unlock.SubResourceIndex = i;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnLock(device, &lock) == S_OK && lock.SlicePitch == 64 &&
            lock.pSurfData == (BYTE *)app_runos_test_addon_wddm_pixels + i * 64);
        SecureZeroMemory(lock.pSurfData, lock.SlicePitch);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUnlock(device, &unlock) == S_OK);
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnGenerateMipSubLevels(device, &generate) == D3DERR_NOTAVAILABLE);
    generate.Filter = D3DDDITEXF_LINEAR;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnGenerateMipSubLevels(device, &generate) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 15, texture.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &write) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &mask) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &sampler) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, draw, NULL) == S_OK &&
        strip->state.write_mask == (APP_RUNOS_BOARD_SRGB_WRITE | 5) &&
        strip->textures[14].address_v == (APP_RUNOS_BOARD_SRGB_READ | APP_RUNOS_BOARD_AUTOGEN | D3DTADDRESS_CLAMP));
    write.Value = sampler.Value = FALSE;
    mask.Value = 15;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &write) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &mask) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &sampler) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, texture.hResource) == S_OK);
}

static void app_runos_test_addon_wddm_sparse(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, HANDLE target)
{
    /* Sample s15 before s0. The allocation list must still follow slot order. */
    UINT ps[] = {D3DPS_VERSION(2, 0),
        0x0200001f, 0x80000000, 0xb00f0000,
        0x0200001f, 0x90000000, 0xa00f080f,
        0x0200001f, 0x90000000, 0xa00f0800,
        0x03000042, 0x800f0000, 0xb0e40000, 0xa0e4080f,
        0x03000042, 0x800f0001, 0xb0e40000, 0xa0e40800,
        0x03000002, 0x800f0800, 0x80e40000, 0x80e40001, D3DSIO_END};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(ps)};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_POINTLIST, 0, 1};
    D3DDDIARG_TEXTURESTAGESTATE sampler = {15, D3DDDITSS_ADDRESSV, D3DTADDRESS_CLAMP};
    app_runos_addon_wddm_surface data = {16, 32, D3DDDIFMT_A8R8G8B8};
    D3DDDI_OPENALLOCATIONINFO info = {20, &data, sizeof(data)};
    D3DDDIARG_OPENRESOURCE args = {0};
    UINT i, before = app_runos_test_addon_wddm_submitted;
    args.NumAllocations = 1;
    args.pOpenAllocationInfo = &info;
    args.hResource = &app_runos_test_addon_wddm_view_id;
    args.hKMResource = 5;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnOpenResource(device, &args) == S_OK);
    app_runos_test_addon_wddm_chain(device, ops, strip, args.hResource);
    before = app_runos_test_addon_wddm_submitted;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, pixel.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 15, target) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 16, args.hResource) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 15, args.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &sampler) == S_OK);
    sampler.Stage = 16;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &sampler) == D3DERR_INVALIDCALL);
    app_runos_test_addon_wddm_bytes = sizeof(*strip);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 1 &&
        strip->pixel.code[0].source[1].swizzle == 15 && !strip->pixel.code[1].source[1].swizzle);
    for (i = 0; i < 14; ++i) APP_RUNOS_TEST_ADDON_WDDM_CHECK(!strip->textures[i].width);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.source_xrgb && strip->state.address_v == D3DTADDRESS_WRAP &&
        strip->textures[14].width == 16 && strip->textures[14].height == 32 && !strip->textures[14].xrgb &&
        strip->textures[14].address_v == D3DTADDRESS_CLAMP && !strip->textures[14].pitch && !strip->textures[14].offset);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, args.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    sampler.Stage = 0;
    sampler.State = D3DDDITSS_SRGBTEXTURE;
    sampler.Value = TRUE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &sampler) == S_OK);
    sampler.Stage = 15;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &sampler) == S_OK);
    app_runos_test_addon_wddm_sample(device, ops, strip, &draw, D3DDDIFMT_L8, APP_RUNOS_BOARD_L8, 1);
    app_runos_test_addon_wddm_sample(device, ops, strip, &draw, D3DDDIFMT_V16U16, APP_RUNOS_BOARD_V16U16, 4);
    app_runos_test_addon_wddm_sample(device, ops, strip, &draw, D3DDDIFMT_V8U8, APP_RUNOS_BOARD_V8U8, 2);
    app_runos_test_addon_wddm_sample(device, ops, strip, &draw, D3DDDIFMT_Q8W8V8U8, APP_RUNOS_BOARD_Q8W8V8U8, 4);
    app_runos_test_addon_wddm_sample(device, ops, strip, &draw, D3DDDIFMT_DXT1, APP_RUNOS_BOARD_BC1, 8);
    app_runos_test_addon_wddm_sample(device, ops, strip, &draw, D3DDDIFMT_DXT2, APP_RUNOS_BOARD_BC2, 16);
    app_runos_test_addon_wddm_sample(device, ops, strip, &draw, D3DDDIFMT_DXT3, APP_RUNOS_BOARD_BC2, 16);
    app_runos_test_addon_wddm_sample(device, ops, strip, &draw, D3DDDIFMT_DXT4, APP_RUNOS_BOARD_BC3, 16);
    app_runos_test_addon_wddm_sample(device, ops, strip, &draw, D3DDDIFMT_DXT5, APP_RUNOS_BOARD_BC3, 16);
    sampler.Value = FALSE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &sampler) == S_OK);
    sampler.Stage = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &sampler) == S_OK);
    app_runos_test_addon_wddm_mips(device, ops, strip, &draw);
    app_runos_test_addon_wddm_autogen(device, ops, strip, &draw, 1);
    args.hResource = app_runos_test_addon_wddm_cube(device, ops);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 15, args.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    ps[5] = 0x80000000u | D3DSTT_CUBE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, pixel.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK &&
        strip->textures[14].xrgb == APP_RUNOS_BOARD_L8 && strip->textures[14].width == 4);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, args.hResource) == S_OK);
    app_runos_test_addon_wddm_autogen(device, ops, strip, &draw, APP_RUNOS_BOARD_CUBE_FACES);
    args.hResource = app_runos_test_addon_wddm_volume(device, ops);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 15, args.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    ps[5] = 0x80000000u | D3DSTT_VOLUME;
    sampler.Stage = 15;
    sampler.State = D3DDDITSS_ADDRESSW;
    sampler.Value = D3DTADDRESS_MIRROR;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &sampler) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, pixel.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK &&
        strip->textures[14].xrgb == APP_RUNOS_BOARD_L8 &&
        strip->textures[14].address_v == ((D3DTADDRESS_MIRROR << 4) | D3DTADDRESS_CLAMP));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, args.hResource) == S_OK);
    ps[5] = 0x80000000u | D3DSTT_2D;
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    ps[13] = 0xa0e40810; /* s16 */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    ps[13] = 0xa0e4080f;
    ps[6] = 0xa00f0810;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_blend(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, const D3DDDIARG_DRAWPRIMITIVE *draw)
{
    static const D3DDDIARG_RENDERSTATE setup[] = {
        {D3DDDIRS_SRCBLENDALPHA, D3DBLEND_SRCALPHA}, {D3DDDIRS_DESTBLENDALPHA, D3DBLEND_DESTALPHA},
        {D3DDDIRS_BLENDOPALPHA, D3DBLENDOP_REVSUBTRACT}, {D3DDDIRS_MULTISAMPLEMASK, 0},
        {D3DDDIRS_SEPARATEALPHABLENDENABLE, TRUE}, {D3DDDIRS_ALPHABLENDENABLE, TRUE}
    };
    D3DDDIARG_RENDERSTATE change = {D3DDDIRS_SRCBLENDALPHA, D3DBLEND_SRCALPHASAT};
    UINT i;
    for (i = 0; i < ARRAYSIZE(setup); ++i)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, setup + i) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &change) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, draw, NULL) == S_OK &&
        strip->state.blend == (APP_RUNOS_BOARD_BLEND | APP_RUNOS_BOARD_SEPARATE_ALPHA | APP_RUNOS_BOARD_MASK_SAMPLE) &&
        strip->state.source == (D3DBLEND_ONE | (D3DBLEND_SRCALPHA << 4)) &&
        strip->state.destination == (D3DBLEND_ZERO | (D3DBLEND_ONE << 4)) &&
        strip->state.operation == (D3DBLENDOP_ADD | (D3DBLENDOP_REVSUBTRACT << 4)));
    change.Value = D3DBLEND_BLENDFACTOR;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &change) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_BOARD_EXTENDED_BYTES;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, draw, NULL) == S_OK &&
        strip->blend_factor == 0xffffffffu && strip->state.source == (D3DBLEND_ONE | (D3DBLEND_BLENDFACTOR << 4)));
    change.State = D3DDDIRS_BLENDFACTOR;
    change.Value = 0x80402010u;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &change) == S_OK);
    change.State = D3DDDIRS_DESTBLEND;
    change.Value = D3DBLEND_INVBLENDFACTOR;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &change) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, draw, NULL) == S_OK &&
        strip->blend_factor == 0x80402010u && strip->state.destination == (D3DBLEND_INVBLENDFACTOR | (D3DBLEND_ONE << 4)));
    change.Value = D3DBLEND_ZERO;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &change) == S_OK);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    change.State = D3DDDIRS_MULTISAMPLEMASK;
    change.Value = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &change) == S_OK);
    change.State = D3DDDIRS_SEPARATEALPHABLENDENABLE;
    change.Value = FALSE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &change) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, draw, NULL) == S_OK &&
        strip->state.blend == APP_RUNOS_BOARD_BLEND && strip->state.source == D3DBLEND_ONE &&
        strip->state.destination == D3DBLEND_ZERO && strip->state.operation == D3DBLENDOP_ADD);
    change.State = D3DDDIRS_ALPHABLENDENABLE;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &change) == S_OK);
}

static void app_runos_test_addon_wddm_fog(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, const D3DDDIARG_DRAWPRIMITIVE *draw)
{
    static const struct { D3DDDIARG_RENDERSTATE state; UINT fog; } steps[] = {
        {{D3DDDIRS_FOGENABLE, TRUE}, 0xff000000u},
        {{D3DDDIRS_FOGCOLOR, 0x80112233u}, 0xff112233u},
        {{D3DDDIRS_FOGENABLE, FALSE}, 0},
        {{D3DDDIRS_FOGENABLE, TRUE}, 0xff112233u},
        {{D3DDDIRS_FOGENABLE, FALSE}, 0},
        {{D3DDDIRS_FOGCOLOR, 0x00445566u}, 0},
        {{D3DDDIRS_FOGENABLE, TRUE}, 0xff445566u},
        {{D3DDDIRS_FOGENABLE, FALSE}, 0}
    };
    UINT i;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!strip->state.fog);
    for (i = 0; i < ARRAYSIZE(steps); ++i) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &steps[i].state) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, draw, NULL) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.fog == steps[i].fog &&
            strip->vertex.code[3].destination == 60 && !strip->vertex.code[3].source[0].swizzle &&
            strip->vertex.code[5].destination == 59 && strip->vertex.code[5].mask == 8 &&
            strip->vertex.code[5].source[0].swizzle == 0xff);
    }
}

/* Rebind the original layout after the wide draw. With no DCL, v0 and
 * v1 still mean position and texcoord0 in the compact packet. */
static void app_runos_test_addon_wddm_implicit(HANDLE device, const D3DDDI_DEVICEFUNCS *ops,
    const app_runos_board_strip *strip, HANDLE layout, HANDLE texture, HANDLE target)
{
    UINT vs[] = {D3DVS_VERSION(2, 0),
        0x02000001, 0xc00f0000, 0x90e40000,
        0x02000001, 0xd00f0000, 0x90e40000,
        0x02000001, 0xe00f0000, 0x90e40001,
        0x02000001, 0xc00f0001, 0x90000000, /* oFog = v0.x */
        0x02000001, 0xc0010002, 0x90550001, /* oPts.x = v1.y */
        0x02000001, 0xd0080001, 0x90ff0000, /* oD1.a = v0.w */
        D3DSIO_END};
    UINT ps[] = {D3DPS_VERSION(2, 0),
        0x0200001f, 0x80000000, 0xb00f0000,
        0x02000001, 0x800f0800, 0xb0e40000,
        0x02000001, 0x900f0800, 0xb0aa0000, /* oDepth = t0.z */
        D3DSIO_END};
    static const FLOAT point[] = {-1, 2, 3, 4};
    D3DDDIARG_SETSTREAMSOURCEUM stream = {0, sizeof(point)};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_POINTLIST, 0, 1};
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(vs)};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(ps)};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, pixel.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &stream, point) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->inputs[0][0][0] == 0xbf800000u && strip->inputs[0][1][1] == 0x40800000);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->vertex.code[3].destination == 60 && strip->vertex.code[3].mask == 1 &&
        strip->vertex.code[4].destination == 61 && strip->vertex.code[4].mask == 1 &&
        strip->vertex.code[4].source[0].swizzle == 0x55);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->pixel.code[1].destination == 62 && strip->pixel.code[1].mask == 1 &&
        strip->pixel.code[1].source[0].swizzle == 0xaa);
    app_runos_test_addon_wddm_fog(device, ops, strip, &draw);
    app_runos_test_addon_wddm_blend(device, ops, strip, &draw);
    app_runos_test_addon_wddm_fixed_stage(device, ops, strip, texture);
    app_runos_test_addon_wddm_sparse(device, ops, strip, target);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    vs[11] = 0xc0020001; /* oFog.y */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == D3DERR_INVALIDCALL);
    vs[11] = 0xc00f0001;
    vs[14] = 0xc0010003; /* no fourth raster output */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == D3DERR_INVALIDCALL);
    ps[8] = 0x90030800; /* oDepth.xy */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    ps[8] = 0x900f0801; /* only one depth output */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    ps[8] = 0x900f0800;
    ps[9] = 0xb0e40000; /* depth requires a replicated scalar */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    ps[9] = 0xb0aa0000;
    ps[5] = 0x800f0000; /* depth cannot substitute for oC0 */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_triangles(HANDLE device, const D3DDDI_DEVICEFUNCS *ops, BOOL deferred)
{
    static const WORD indices[] = {1, 2, 3, 4, 5};
    static const D3DDDIVERTEXELEMENT fields[] = {
        {0, 0, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_POSITION, 0},
        {0, 8, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0}
    };
    static const FLOAT points[6][4] = {{0}};
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {2};
    D3DDDIARG_SETSTREAMSOURCEUM stream = {0, sizeof(points[0])};
    D3DDDIARG_DRAWINDEXEDPRIMITIVE draw = {D3DPT_TRIANGLESTRIP, -1, 1, 5, 0, 3};
    D3DDDIARG_DRAWPRIMITIVE list = {D3DPT_TRIANGLELIST, 0, 2};
    app_runos_addon_wddm_surface data = {64, 32, D3DDDIFMT_X8R8G8B8};
    D3DDDI_OPENALLOCATIONINFO info = {18, &data, sizeof(data)};
    D3DDDIARG_OPENRESOURCE args = {0};
    D3DDDIARG_SETRENDERTARGET target = {0};
    D3DDDIARG_RENDERSTATE factor = {D3DDDIRS_SRCBLEND, D3DBLEND_DESTALPHA};
    const app_runos_board_strip *strip = (const app_runos_board_strip *)
        (app_runos_test_addon_wddm_buffer + sizeof(app_runos_addon_wddm_command));
    args.NumAllocations = 1;
    args.pOpenAllocationInfo = &info;
    args.hResource = &app_runos_test_addon_wddm_view_id;
    args.hKMResource = 3;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnOpenResource(device, &args) == S_OK);
    target.hRenderTarget = args.hResource;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderTarget(device, &target) == S_OK);
    info.hAllocation = 19;
    args.hResource = &app_runos_test_addon_wddm_view_id;
    args.hKMResource = 4;
    data.format = D3DDDIFMT_A8R8G8B8;
    args.Flags.AlphaOverride = 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnOpenResource(device, &args) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(data.format == D3DDDIFMT_A8R8G8B8);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTexture(device, 0, args.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &stream, points) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetIndicesUm(device, 2, indices) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &factor) == S_OK);
    factor.State = D3DDDIRS_DESTBLEND;
    factor.Value = D3DBLEND_INVDESTALPHA;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &factor) == S_OK);
    if (deferred) {
        UINT before = app_runos_test_addon_wddm_submitted;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &list, NULL) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &list, NULL) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnFlush(device) == S_OK && ops->pfnFlush(device) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(app_runos_test_addon_wddm_submitted == before + 1);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
        app_runos_test_addon_wddm_semantics(device, ops, strip, TRUE);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, args.hResource) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, target.hRenderTarget) == S_OK);
        return;
    }
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == S_OK && app_runos_test_addon_wddm_submitted == 2);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(strip->state.source_xrgb && strip->state.source == D3DBLEND_ONE &&
        strip->state.destination == D3DBLEND_ZERO);
    draw.BaseVertexIndex = -2;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == D3DERR_INVALIDCALL && app_runos_test_addon_wddm_submitted == 2);
    app_runos_test_addon_wddm_bytes = app_runos_board_mesh_bytes(12);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &list, NULL) == S_OK && app_runos_test_addon_wddm_submitted == 3);
    list.PrimitiveType = D3DPT_TRIANGLEFAN;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDrawPrimitive(device, &list, NULL) == S_OK && app_runos_test_addon_wddm_submitted == 4);
    app_runos_test_addon_wddm_bytes = APP_RUNOS_ADDON_WDDM_DRAW_BYTES;
    app_runos_test_addon_wddm_stream_offset(device, ops);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSourceUm(device, &stream, points) == S_OK);
    app_runos_test_addon_wddm_texture_controls(device, ops, strip, args.hResource);
    app_runos_test_addon_wddm_pairs(device, ops, strip);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetIndicesUm(device, 2, indices) == S_OK);
    app_runos_test_addon_wddm_solid(device, ops);
    app_runos_test_addon_wddm_semantics(device, ops, strip, FALSE);
    app_runos_test_addon_wddm_implicit(device, ops, strip, layout.ShaderHandle, args.hResource, target.hRenderTarget);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, args.hResource) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDestroyResource(device, target.hRenderTarget) == S_OK);
}

static void app_runos_test_addon_wddm_local_constants(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    UINT words[] = {
        D3DPS_VERSION(2, 0),
        0x05000051, 0xa00f0000, 0x3f800000, 0, 0, 0x3f800000,
        0x02000023, 0x800f0000, 0xa0e40000,
        0x02000024, 0x800f0001, 0x80e40000,
        0x04000058, 0x800f0800, 0x80e40001, 0xa0e40000, 0x80e40000,
        D3DSIO_END
    };
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(words)};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    words[7] = 0x02000000 | D3DSIO_LIT;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == D3DERR_INVALIDCALL);
    words[7] = 0x02000000 | D3DSIO_ABS;
    words[11] = 0x800f0000;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == D3DERR_INVALIDCALL);
    words[11] = 0x800f0001;
    words[2] |= 32;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_arithmetic(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    UINT vs[] = {
        D3DVS_VERSION(2, 0), D3DSIO_NOP,
        0x02000000 | D3DSIO_EXPP, 0x800f0000, 0xa0000000,
        0x02000000 | D3DSIO_LOGP, 0x800f0001, 0x80550000,
        0x04000000 | D3DSIO_SGN, 0x800f0002, 0x80e40001, 0x80e40003, 0x80e40004,
        0x03000000 | D3DSIO_DST, 0xc00f0000, 0x80e40000, 0x80e40002, D3DSIO_END
    };
    UINT ps[] = {
        D3DPS_VERSION(2, 0),
        0x04000000 | D3DSIO_SINCOS, 0x80030000, 0xa0000000, 0xa0e40001, 0xa0e40002,
        0x03000000 | D3DSIO_CRS, 0x80070001, 0x80e40000, 0xa0e40003,
        0x03000000 | D3DSIO_POW, 0x800f0002, 0x80aa0001, 0xa0550000,
        0x04000000 | D3DSIO_DP2ADD, 0x800f0800, 0x80e40000, 0xa0e40000, 0x80000002, D3DSIO_END
    };
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(vs)};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(ps)};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    vs[12] = vs[11]; /* SGN scratch registers must differ. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == D3DERR_INVALIDCALL);
    ps[7] = 0x80070000; /* CRS aliases its first operand. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    ps[7] = 0x80070001;
    ps[5] = ps[4]; /* SINCOS coefficient registers must differ. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_matrices(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    static const UINT forms[][2] = {
        {D3DSIO_M4x4, 15}, {D3DSIO_M4x3, 7}, {D3DSIO_M3x4, 15},
        {D3DSIO_M3x3, 7}, {D3DSIO_M3x2, 3}
    };
    UINT words[] = {D3DPS_VERSION(2, 0), 0, 0, 0x80e40001, 0xa0e4001c,
        0x02000001, 0x800f0800, 0x80e40000, D3DSIO_END};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(words)};
    UINT i;
    for (i = 0; i < ARRAYSIZE(forms); ++i) {
        words[1] = 0x03000000 | forms[i][0];
        words[2] = 0x80000000 | (forms[i][1] << 16);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    }
    words[1] = 0x03000000 | D3DSIO_M4x4;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == D3DERR_INVALIDCALL);
    words[2] = 0x800f0000;
    words[4]++; /* Last row would be c32. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == D3DERR_INVALIDCALL);
    words[4] = 0x80e40000; /* Overlaps destination. */
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == D3DERR_INVALIDCALL);
}

static void app_runos_test_addon_wddm_matrix_limit(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    UINT words[APP_RUNOS_BOARD_VERTEX_OPS + 6];
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(words)};
    UINT i;
    words[0] = D3DVS_VERSION(2, 0);
    for (i = 1; i < ARRAYSIZE(words) - 1; i += 4) {
        words[i] = 0x03000000 | D3DSIO_M4x4;
        words[i + 1] = 0xc00f0000;
        words[i + 2] = 0x90e40000;
        words[i + 3] = 0xa0e40000;
    }
    words[i] = D3DSIO_END;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == D3DERR_INVALIDCALL);
    words[i - 4] = D3DSIO_END;
    vertex.Size -= 4 * sizeof(UINT);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, words) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
}

static void app_runos_test_addon_wddm_shaders(HANDLE device, const D3DDDI_DEVICEFUNCS *ops, BOOL deferred)
{
    const UINT original = app_runos_test_addon_wddm_ps[13];
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(app_runos_test_addon_wddm_vs)};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(app_runos_test_addon_wddm_ps)};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, app_runos_test_addon_wddm_vs) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, app_runos_test_addon_wddm_ps) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetPixelShader(device, pixel.ShaderHandle) == S_OK);
    app_runos_test_addon_wddm_triangles(device, ops, deferred);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    if (deferred) return;
    pixel.ShaderHandle = NULL;
    for (pixel.CodeSize = 0; pixel.CodeSize < sizeof(app_runos_test_addon_wddm_ps); ++pixel.CodeSize)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, app_runos_test_addon_wddm_ps) == D3DERR_INVALIDCALL);
    app_runos_test_addon_wddm_ps[16] |= 32;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, app_runos_test_addon_wddm_ps) == D3DERR_INVALIDCALL);
    app_runos_test_addon_wddm_ps[16] &= ~32u;
    app_runos_test_addon_wddm_ps[13] = 0x03000000u | D3DSIO_CALL;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnCreatePixelShader(device, &pixel, app_runos_test_addon_wddm_ps) == D3DERR_INVALIDCALL);
    app_runos_test_addon_wddm_ps[13] = original;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!pixel.ShaderHandle);
}

/* Match the two count passes seen before the NT6 runtime reads the tables. */
static void app_runos_test_addon_wddm_shader_caps(const D3DCAPS9 *caps)
{
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps->VertexShaderVersion == D3DVS_VERSION(2, 0) &&
        caps->VS20Caps.NumTemps == 12 && caps->VS20Caps.StaticFlowControlDepth == 1 &&
        !caps->VS20Caps.DynamicFlowControlDepth && caps->MaxVShaderInstructionsExecuted == 65535);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps->PixelShaderVersion == D3DPS_VERSION(2, 0) &&
        caps->PS20Caps.NumTemps == 12 && caps->PS20Caps.NumInstructionSlots == 96 &&
        !caps->PS20Caps.DynamicFlowControlDepth && !caps->PS20Caps.StaticFlowControlDepth &&
        caps->MaxPShaderInstructionsExecuted == 96 &&
        caps->StencilCaps == 0x1ff && caps->ZCmpCaps == 0xff && (caps->Caps2 & D3DCAPS2_CANSHARERESOURCE));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK((caps->RasterCaps & D3DPRASTERCAPS_ZTEST) &&
        (caps->PrimitiveMiscCaps & D3DPMISCCAPS_MASKZ));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps->Caps2 & D3DCAPS2_DYNAMICTEXTURES);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps->ShadeCaps & D3DPSHADECAPS_FOGGOURAUD);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps->RasterCaps & D3DPRASTERCAPS_DEPTHBIAS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps->RasterCaps & D3DPRASTERCAPS_SLOPESCALEDEPTHBIAS);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps->Caps == D3DCAPS_READ_SCANLINE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK((caps->TextureCaps & D3DPTEXTURECAPS_MIPMAP) &&
        (caps->RasterCaps & D3DPRASTERCAPS_ANISOTROPY) && caps->MaxAnisotropy == 2 &&
        caps->TextureFilterCaps == (caps->StretchRectFilterCaps | D3DPTFILTERCAPS_MIPFPOINT |
            D3DPTFILTERCAPS_MIPFLINEAR | D3DPTFILTERCAPS_MINFANISOTROPIC | D3DPTFILTERCAPS_MAGFANISOTROPIC));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps->StretchRectFilterCaps == (D3DPTFILTERCAPS_MINFPOINT |
        D3DPTFILTERCAPS_MAGFPOINT | D3DPTFILTERCAPS_MINFLINEAR | D3DPTFILTERCAPS_MAGFLINEAR));
}

static void app_runos_test_addon_wddm_adapter_formats(HANDLE handle, const D3DDDI_ADAPTERFUNCS *api)
{
    UINT count, pass;
    enum {
        cube = FORMATOP_TEXTURE | FORMATOP_CUBETEXTURE,
        volume = cube | FORMATOP_VOLUMETEXTURE,
        compressed = cube | FORMATOP_SRGBREAD,
        color = volume | FORMATOP_OFFSCREENPLAIN | FORMATOP_OFFSCREEN_RENDERTARGET |
            FORMATOP_CONVERT_TO_ARGB | FORMATOP_MEMBEROFGROUP_ARGB |
            FORMATOP_SRGBREAD | FORMATOP_SRGBWRITE | FORMATOP_AUTOGENMIPMAP,
        depth = FORMATOP_ZSTENCIL | FORMATOP_ZSTENCIL_WITH_ARBITRARY_COLOR_DEPTH
    };
    static const FORMATOP expected[] = {
        {D3DDDIFMT_A8R8G8B8, color | FORMATOP_SAME_FORMAT_UP_TO_ALPHA_RENDERTARGET},
        {D3DDDIFMT_X8R8G8B8, color | FORMATOP_SAME_FORMAT_RENDERTARGET |
            FORMATOP_DISPLAYMODE | FORMATOP_3DACCELERATION},
        {D3DDDIFMT_D16, depth},
        {D3DDDIFMT_D24S8, depth},
        {D3DDDIFMT_L8, volume},
        {D3DDDIFMT_DXT1, compressed},
        {D3DDDIFMT_DXT3, compressed},
        {D3DDDIFMT_DXT5, compressed},
        {D3DDDIFMT_DXT2, compressed},
        {D3DDDIFMT_DXT4, compressed},
        {D3DDDIFMT_V8U8, FORMATOP_TEXTURE},
        {D3DDDIFMT_Q8W8V8U8, cube},
        {D3DDDIFMT_V16U16, FORMATOP_TEXTURE},
        {D3DDDIFMT_R5G6B5, FORMATOP_DISPLAYMODE | FORMATOP_OFFSCREENPLAIN}
    };
    FORMATOP formats[ARRAYSIZE(expected)];
    D3DDDIQUERYTYPE event = D3DDDIQUERYTYPE_OCCLUSION;
    DDRAW_CAPS legacy = {~0u};
    DDRAW_MODE_SPECIFIC_CAPS output = {1, ~0u};
    D3DDDIARG_GETCAPS draw = {D3DDDICAPS_DDRAW, NULL, &legacy, sizeof(legacy)};
    D3DDDIARG_GETCAPS mode = {D3DDDICAPS_DDRAW_MODE_SPECIFIC, NULL, &output, sizeof(output)};
    DDIGAMMACAPS gamma = {~0u};
    D3DCAPS9 caps;
    D3DDDIARG_GETCAPS request = {D3DDDICAPS_GETD3D9CAPS, NULL, &caps, sizeof(caps) - 1};
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &request) == E_INVALIDARG);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &draw) == S_OK &&
        !legacy.Caps && legacy.Caps2 == (DDRAW_CAPS2_DYNAMICTEXTURES | DDRAW_CAPS2_FLIPNOVSYNC));
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &mode) == E_INVALIDARG && output.Head == 1);
    output.Head = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &mode) == S_OK &&
        output.Caps == MODE_CAPS_READSCANLINE && !output.MaxVisibleOverlays);
    for (pass = 0; pass < 2; ++pass) {
        D3DDDIARG_GETCAPS hardware = {D3DDDICAPS_GETD3D9CAPS, NULL, &caps, sizeof(caps)};
        D3DDDIARG_GETCAPS size = {D3DDDICAPS_GETFORMATCOUNT, NULL, &count, sizeof(count)};
        D3DDDIARG_GETCAPS ramp = {D3DDDICAPS_GETGAMMARAMPCAPS, NULL, &gamma, sizeof(gamma)};
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &hardware) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps.DeviceType == D3DDEVTYPE_HAL &&
            (caps.DevCaps & D3DDEVCAPS_HWRASTERIZATION) && (caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps.FVFCaps == 8 &&
            (caps.DevCaps & D3DDEVCAPS_DRAWPRIMITIVES2) && (caps.DevCaps & D3DDEVCAPS_DRAWPRIMITIVES2EX));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps.PrimitiveMiscCaps & D3DPMISCCAPS_FOGANDSPECULARALPHA);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps.PrimitiveMiscCaps & D3DPMISCCAPS_SEPARATEALPHABLEND);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps.SrcBlendCaps & caps.DestBlendCaps & D3DPBLENDCAPS_BLENDFACTOR);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps.PrimitiveMiscCaps & 0x00002000u); /* FOGINFVF */
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps.PresentationIntervals ==
            (D3DPRESENT_INTERVAL_IMMEDIATE | D3DPRESENT_INTERVAL_ONE));
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps.MaxStreams == 16 && caps.NumSimultaneousRTs == 1 &&
            caps.MaxSimultaneousTextures == 8 && caps.MaxPrimitiveCount == 65535 && caps.MaxVertexIndex > 65535);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps.MaxTextureBlendStages == 8 && caps.PixelShader1xMaxValue == 1.0f &&
            caps.TextureOpCaps ==
            (D3DTEXOPCAPS_DISABLE | D3DTEXOPCAPS_SELECTARG1 | D3DTEXOPCAPS_SELECTARG2 | D3DTEXOPCAPS_MODULATE));
        app_runos_test_addon_wddm_shader_caps(&caps);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(caps.Caps2 & D3DCAPS2_CANAUTOGENMIPMAP);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK((caps.TextureCaps & D3DPTEXTURECAPS_CUBEMAP) &&
            (caps.TextureCaps & D3DPTEXTURECAPS_MIPCUBEMAP) && caps.CubeTextureFilterCaps == caps.TextureFilterCaps);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK((caps.TextureCaps & D3DPTEXTURECAPS_VOLUMEMAP) &&
            (caps.TextureCaps & D3DPTEXTURECAPS_MIPVOLUMEMAP) && caps.MaxVolumeExtent == APP_RUNOS_BOARD_VOLUME_LIMIT &&
            caps.VolumeTextureAddressCaps == caps.TextureAddressCaps && caps.VolumeTextureFilterCaps == caps.TextureFilterCaps);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &size) == S_OK && count == ARRAYSIZE(formats));
        size.Type = D3DDDICAPS_GETD3DQUERYCOUNT;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &size) == S_OK && count == 1);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &ramp) == S_OK &&
            gamma.GammaCaps == GAMMA_CAP_RGB256x3x16 && (caps.Caps2 & D3DCAPS2_FULLSCREENGAMMA));
    }
    request.Type = D3DDDICAPS_GETFORMATDATA;
    request.pData = formats;
    request.DataSize = sizeof(formats) - 1;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &request) == E_INVALIDARG);
    request.DataSize = sizeof(formats);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &request) == S_OK);
    for (pass = 0; pass < ARRAYSIZE(formats); ++pass) {
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(formats[pass].Format == expected[pass].Format);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(formats[pass].Operations == expected[pass].Operations);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(!formats[pass].FlipMsTypes && !formats[pass].BltMsTypes &&
            !formats[pass].PrivateFormatBitCount);
    }
    request.Type = D3DDDICAPS_GETD3DQUERYDATA;
    request.pData = &event;
    request.DataSize = 0;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &request) == E_INVALIDARG &&
        event == D3DDDIQUERYTYPE_OCCLUSION);
    request.DataSize = sizeof(event);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(handle, &request) == S_OK &&
        event == D3DDDIQUERYTYPE_EVENT);
}

static void app_runos_test_addon_wddm_sampler_defaults(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    /* Eight fixed-function stages and sixteen programmable samplers. */
    static const D3DDDIARG_TEXTURESTAGESTATE defaults[] = {
        {1, D3DDDITSS_COLOROP, D3DTOP_DISABLE}, {7, D3DDDITSS_ALPHAOP, D3DTOP_DISABLE},
        {1, D3DDDITSS_COLORARG1, D3DTA_TEXTURE}, {7, D3DDDITSS_ALPHAARG2, D3DTA_CURRENT},
        {7, D3DDDITSS_ALPHAARG1, D3DTA_DIFFUSE},
        {0, D3DDDITSS_COLORARG0, D3DTA_CURRENT}, {7, D3DDDITSS_RESULTARG, D3DTA_CURRENT},
        {7, D3DDDITSS_TEXCOORDINDEX, 7}, {0, D3DDDITSS_BUMPENVMAT00, 0},
        {0, D3DDDITSS_COLORARG0, D3DTA_TEXTURE}, {7, D3DDDITSS_ALPHAARG0, D3DTA_TEXTURE},
        {0, D3DDDITSS_BUMPENVMAT00, 0x3f800000}, {7, D3DDDITSS_BUMPENVMAT11, 0x3f800000},
        {7, D3DDDITSS_BUMPENVLSCALE, 0x3f800000},
        {7, D3DDDITSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE},
        {15, D3DDDITSS_ADDRESSW, D3DTADDRESS_WRAP}, {15, D3DDDITSS_MAXANISOTROPY, 1},
        {15, D3DDDITSS_BORDERCOLOR, 0}, {15, D3DDDITSS_MIPMAPLODBIAS, 0},
        {15, D3DDDITSS_MAXMIPLEVEL, 0}, {15, D3DDDITSS_SRGBTEXTURE, 0},
        {15, D3DDDITSS_ELEMENTINDEX, 0}, {15, D3DDDITSS_DMAPOFFSET, 0}
    };
    static const D3DDDIARG_TEXTURESTAGESTATE unsupported[] = {
        {7, D3DDDITSS_TEXCOORDINDEX, 0}, {0, D3DDDITSS_RESULTARG, D3DTA_TEMP},
        {7, D3DDDITSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2},
        {7, D3DDDITSS_COLOROP, D3DTOP_BUMPENVMAP}, {7, D3DDDITSS_ALPHAOP, D3DTOP_LERP},
        {15, D3DDDITSS_MAXANISOTROPY, 3},
        {15, D3DDDITSS_MAXMIPLEVEL, 16}, {15, D3DDDITSS_MIPFILTER, D3DTEXF_ANISOTROPIC}
    };
    const D3DDDIARG_TEXTURESTAGESTATE invalid = {8, D3DDDITSS_COLOROP, D3DTOP_DISABLE};
    UINT i;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &invalid) == D3DERR_INVALIDCALL);
    for (i = 0; i < ARRAYSIZE(defaults); ++i)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &defaults[i]) == S_OK);
    for (i = 0; i < ARRAYSIZE(unsupported); ++i)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetTextureStageState(device, &unsupported[i]) == D3DERR_NOTAVAILABLE);
}

static void app_runos_test_addon_wddm_render_defaults(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    D3DDDIARG_SETSTREAMSOURCE unbind = {0};
    const D3DDDIARG_WINFO range = {0, 1};
    static const D3DDDIARG_RENDERSTATE defaults[] = {
        {D3DDDIRS_FILLMODE, 0}, {D3DDDIRS_ZFUNC, 0}, {D3DDDIRS_CULLMODE, 0},
        {196, MAXDWORD}, {197, MAXDWORD}, /* DDI SM3 reset */
        {D3DDDIRS_LASTPIXEL, FALSE}, {D3DDDIRS_STIPPLEPATTERN00, 0}, {D3DDDIRS_STIPPLEPATTERN31, 0},
        {D3DDDIRS_POINTSIZE_MAX, 0}, {D3DDDIRS_ZVISIBLE, FALSE}, {D3DDDIRS_LINEPATTERN, 0}, {D3DDDIRS_ZWRITEENABLE, TRUE},
        {D3DDDIRS_ZFUNC, D3DCMP_LESSEQUAL}, {D3DDDIRS_STENCILMASK, MAXDWORD},
        {D3DDDIRS_WRAP0, 0}, {D3DDDIRS_WRAP15, 0}, {D3DDDIRS_SEPARATEALPHABLENDENABLE, FALSE}
    };
    static const D3DDDIARG_RENDERSTATE unsupported[] = {
        {D3DDDIRS_ZENABLE, D3DZB_USEW}, {D3DDDIRS_LINEPATTERN, 1}, {D3DDDIRS_WRAP0, 1}, {D3DDDIRS_WRAP15, 1},
        {D3DDDIRS_STIPPLEPATTERN20, 1}, {196, 0}, {D3DDDIRS_FORCE_DWORD, 0}
    };
    UINT i;
    for (i = 0; i < 16; ++i) {
        unbind.Stream = i;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &unbind) == S_OK);
    }
    unbind.Stream = 16;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetStreamSource(device, &unbind) == D3DERR_INVALIDCALL);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnUpdateWInfo && ops->pfnUpdateWInfo(device, &range) == S_OK);
    for (i = 0; i < ARRAYSIZE(defaults); ++i)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &defaults[i]) == S_OK);
    for (i = 0; i < ARRAYSIZE(unsupported); ++i)
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops->pfnSetRenderState(device, &unsupported[i]) == D3DERR_NOTAVAILABLE);
}

/* Keep the current adapter open while checking earlier negotiated capabilities.
 * Each simulated runtime handle supplies its own version to QueryAdapterInfo. */
static void app_runos_test_addon_wddm_compatibility(PFND3DDDI_OPENADAPTER start,
    const D3DDDIARG_OPENADAPTER *current)
{
    static const struct { BYTE version; UINT formats; } cases[] = {
        {APP_RUNOS_ADDON_WDDM_DEPTH_ABI, 3},
        {APP_RUNOS_ADDON_WDDM_STENCIL_ABI, 4},
        {APP_RUNOS_ADDON_WDDM_LUMA_ABI, 5},
        {APP_RUNOS_ADDON_WDDM_BC_ABI, 8},
        {APP_RUNOS_ADDON_WDDM_VOLUME_ABI, 8},
        {APP_RUNOS_ADDON_WDDM_FORMAT_ABI, 12},
        {APP_RUNOS_ADDON_WDDM_BLEND_ABI, 13}
    };
    const D3DDDI_ADAPTERFUNCS *api = current->pAdapterFuncs;
    UINT i;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(current->DriverVersion == D3D_UMD_INTERFACE_VERSION);
    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        BYTE version = cases[i].version;
        D3DDDIARG_OPENADAPTER other = *current;
        DDRAW_MODE_SPECIFIC_CAPS output = {0};
        D3DCAPS9 caps;
        UINT count;
        FORMATOP formats[3];
        D3DDDIARG_GETCAPS size = {D3DDDICAPS_GETFORMATCOUNT, NULL, &count, sizeof(count)};
        D3DDDIARG_GETCAPS data = {D3DDDICAPS_GETFORMATDATA, NULL, formats, sizeof(formats)};
        D3DDDIARG_GETCAPS hardware = {D3DDDICAPS_GETD3D9CAPS, NULL, &caps, sizeof(caps)};
        D3DDDIARG_GETCAPS mode = {D3DDDICAPS_DDRAW_MODE_SPECIFIC, NULL, &output, sizeof(output)};
        other.hAdapter = &version;
        other.DriverVersion = 0;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(start(&other) == S_OK);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(other.DriverVersion == current->DriverVersion);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(current->hAdapter && other.hAdapter && other.hAdapter != current->hAdapter);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(other.hAdapter, &size) == S_OK && count == cases[i].formats);
        switch (version) {
        case APP_RUNOS_ADDON_WDDM_DEPTH_ABI:
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(other.hAdapter, &mode) == S_OK && !output.Caps);
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(other.hAdapter, &data) == S_OK &&
                formats[2].Format == D3DDDIFMT_D16 && !(formats[0].Operations & FORMATOP_CUBETEXTURE));
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(other.hAdapter, &hardware) == S_OK && !caps.StencilCaps);
            break;
        case APP_RUNOS_ADDON_WDDM_BC_ABI:
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(other.hAdapter, &hardware) == S_OK &&
                !(caps.Caps2 & D3DCAPS2_FULLSCREENGAMMA) && !(caps.TextureCaps & D3DPTEXTURECAPS_MIPMAP) &&
                caps.MaxAnisotropy == 1 && !(caps.TextureCaps & D3DPTEXTURECAPS_CUBEMAP) && !caps.CubeTextureFilterCaps &&
                !caps.MaxVolumeExtent && !caps.VolumeTextureFilterCaps);
            break;
        case APP_RUNOS_ADDON_WDDM_FORMAT_ABI:
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(other.hAdapter, &hardware) == S_OK &&
                !(caps.Caps2 & D3DCAPS2_CANAUTOGENMIPMAP) &&
                !(caps.PrimitiveMiscCaps & D3DPMISCCAPS_SEPARATEALPHABLEND));
            break;
        case APP_RUNOS_ADDON_WDDM_BLEND_ABI:
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnGetCaps(other.hAdapter, &hardware) == S_OK &&
                (caps.PrimitiveMiscCaps & D3DPMISCCAPS_SEPARATEALPHABLEND) &&
                !((caps.SrcBlendCaps | caps.DestBlendCaps) & D3DPBLENDCAPS_BLENDFACTOR));
            break;
        }
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(api->pfnCloseAdapter(other.hAdapter) == S_OK);
    }
}

void WINAPI app_runos_test_addon_wddm_run(void)
{
    BYTE current = APP_RUNOS_ADDON_WDDM_MESH_ABI;
    static D3DDDI_ADAPTERCALLBACKS adapter;
    static D3DDDI_DEVICECALLBACKS callbacks, second;
    static D3DDDI_ADAPTERFUNCS api;
    static D3DDDI_DEVICEFUNCS ops;
    static D3DDDIARG_OPENADAPTER open;
    static D3DDDIARG_CREATEDEVICE client;
    HMODULE module = LoadLibraryW(L"runumd.dll");
    PFND3DDDI_OPENADAPTER start;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(module);
    start = (PFND3DDDI_OPENADAPTER)GetProcAddress(module, "OpenAdapter");
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(start);
    adapter.pfnQueryAdapterInfoCb = app_runos_test_addon_wddm_query;
    open.hAdapter = &current;
    open.pAdapterCallbacks = &adapter;
    open.pAdapterFuncs = &api;
    open.Interface = 7;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(start(&open) == E_NOINTERFACE && open.hAdapter == &current);
    open.Interface = 9;
    open.Version = D3D_UMD_INTERFACE_VERSION;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(start(&open) == S_OK);
    app_runos_test_addon_wddm_compatibility(start, &open);
    app_runos_test_addon_wddm_adapter_formats(open.hAdapter, &api);
    app_runos_test_addon_wddm_share(open.hAdapter, &api);
    callbacks.pfnSetPriorityCb = app_runos_test_addon_wddm_priority;
    callbacks.pfnQueryResidencyCb = app_runos_test_addon_wddm_residency;
    callbacks.pfnAllocateCb = app_runos_test_addon_wddm_allocate;
    callbacks.pfnLockCb = app_runos_test_addon_wddm_lock;
    callbacks.pfnUnlockCb = app_runos_test_addon_wddm_unlock;
    callbacks.pfnPresentCb = app_runos_test_addon_wddm_present;
    callbacks.pfnSetDisplayModeCb = app_runos_test_addon_wddm_display_mode;
    callbacks.pfnRenderCb = app_runos_test_addon_wddm_submit;
    callbacks.pfnDeallocateCb = app_runos_test_addon_wddm_release_view;
    callbacks.pfnCreateContextCb = app_runos_test_addon_wddm_create;
    callbacks.pfnDestroyContextCb = app_runos_test_addon_wddm_destroy;
    client.hDevice = &client;
    client.pCallbacks = &callbacks;
    /* Exercise the output contract with nonzero caller storage. */
    __stosb((BYTE *)&ops, 0xa5, sizeof(ops));
    client.pDeviceFuncs = &ops;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api.pfnCreateDevice(open.hAdapter, &client) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(!ops.pfnSetPalette && !ops.pfnGetInfo && !ops.pfnRename);
    /* No later DDI may depend on the caller retaining its input table. */
    CopyMemory(&second, &callbacks, sizeof(second));
    SecureZeroMemory(&callbacks, sizeof(callbacks));
    {
        D3DDDIARG_RENDERSTATE state = {D3DDDIRS_SRCBLEND, D3DBLEND_SRCALPHA};
        D3DDDIARG_TEXTURESTAGESTATE sampler = {0, D3DDDITSS_MINFILTER, D3DTEXF_LINEAR};
        D3DDDIARG_VIEWPORTINFO empty = {0};
        D3DDDIARG_ZRANGE reversed = {1, 0};
        RECT invalid = {5, 0, 4, 1};
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnSetRenderState(client.hDevice, &state) == S_OK);
        for (state.Value = D3DBLEND_SRCALPHASAT; state.Value <= D3DBLEND_BOTHINVSRCALPHA; ++state.Value)
            APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnSetRenderState(client.hDevice, &state) == D3DERR_INVALIDCALL);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnSetViewport(client.hDevice, &empty) == S_OK);
        empty.Width = 1;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnSetViewport(client.hDevice, &empty) == D3DERR_INVALIDCALL);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnSetZRange(client.hDevice, &reversed) == D3DERR_INVALIDCALL);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnSetScissorRect(client.hDevice, &invalid) == D3DERR_INVALIDCALL);
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnSetTextureStageState(client.hDevice, &sampler) == S_OK);
        sampler.Value = D3DTEXF_NONE;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnSetTextureStageState(client.hDevice, &sampler) == D3DERR_INVALIDCALL);
        sampler.Stage = APP_RUNOS_BOARD_SAMPLERS - 1;
        sampler.State = D3DDDITSS_MIPFILTER;
        sampler.Value = D3DTEXF_NONE;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnSetTextureStageState(client.hDevice, &sampler) == S_OK);
        sampler.Value = D3DTEXF_ANISOTROPIC;
        APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnSetTextureStageState(client.hDevice, &sampler) == D3DERR_NOTAVAILABLE);
    }
    app_runos_test_addon_wddm_primary(client.hDevice, &ops);
    app_runos_test_addon_wddm_render_defaults(client.hDevice, &ops);
    app_runos_test_addon_wddm_sampler_defaults(client.hDevice, &ops);
    app_runos_test_addon_wddm_shared_view(client.hDevice, &ops);
    app_runos_test_addon_wddm_shared_retry(client.hDevice, &ops);
    app_runos_test_addon_wddm_local_constants(client.hDevice, &ops);
    app_runos_test_addon_wddm_arithmetic(client.hDevice, &ops);
    app_runos_test_addon_wddm_matrices(client.hDevice, &ops);
    app_runos_test_addon_wddm_matrix_limit(client.hDevice, &ops);
    app_runos_test_addon_wddm_invalid_semantics(client.hDevice, &ops);
    app_runos_test_addon_wddm_shaders(client.hDevice, &ops, FALSE);
    app_runos_test_addon_wddm_event_completion(client.hDevice, &ops);
    app_runos_test_addon_wddm_vs11(client.hDevice, &ops);
    app_runos_test_addon_wddm_ps11(client.hDevice, &ops);
    app_runos_test_addon_wddm_dynamic(client.hDevice, &ops);
    app_runos_test_addon_wddm_rgb565(client.hDevice, &ops, FALSE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnDestroyDevice(client.hDevice) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api.pfnCloseAdapter(open.hAdapter) == S_OK);
    current = APP_RUNOS_ADDON_WDDM_MESH_FACTOR_ABI;
    client.pCallbacks = &second;
    open.hAdapter = &current;
    client.hDevice = &client;
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(start(&open) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api.pfnCreateDevice(open.hAdapter, &client) == S_OK);
    app_runos_test_addon_wddm_shaders(client.hDevice, &ops, TRUE);
    app_runos_test_addon_wddm_rgb565(client.hDevice, &ops, TRUE);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(ops.pfnDestroyDevice(client.hDevice) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(api.pfnCloseAdapter(open.hAdapter) == S_OK);
    APP_RUNOS_TEST_ADDON_WDDM_CHECK(FreeLibrary(module));
    ExitProcess(0);
}
