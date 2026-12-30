/* Guest-only DDI integration. Supply the runtime callbacks via real
 * Windows kernel thunks. This checks transport, not Direct3D caps. */
#include <windows.h>
#include <d3d9.h>
#include <d3dumddi.h>
#include <d3dkmthk.h>
#include "program.h"
#include "contract.h"


static D3DKMT_OPENADAPTERFROMHDC dll_runos_test_addon_wddm_adapter;
static D3DKMT_DISPLAYMODE dll_runos_test_addon_wddm_current;
static D3DKMT_CREATEDEVICE dll_runos_test_addon_wddm_device;
static D3DDDI_DEVICEFUNCS dll_runos_test_addon_wddm_ops;
static D3DDDIARG_CREATEDEVICE dll_runos_test_addon_wddm_client;
static D3DKMT_HANDLE dll_runos_test_addon_wddm_surfaces[4];

static HRESULT APIENTRY dll_runos_test_addon_wddm_query(HANDLE handle, const D3DDDICB_QUERYADAPTERINFO *args)
{
    D3DKMT_QUERYADAPTERINFO request = {dll_runos_test_addon_wddm_adapter.hAdapter, KMTQAITYPE_UMDRIVERPRIVATE,
        args->pPrivateDriverData, args->PrivateDriverDataSize};
    (void)handle;
    return D3DKMTQueryAdapterInfo(&request);
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_create_context(HANDLE handle, D3DDDICB_CREATECONTEXT *args)
{
    D3DKMT_CREATECONTEXT context = {0};
    NTSTATUS status;
    (void)handle;
    context.hDevice = dll_runos_test_addon_wddm_device.hDevice;
    context.NodeOrdinal = args->NodeOrdinal;
    context.EngineAffinity = args->EngineAffinity;
    context.ClientHint = D3DKMT_CLIENTHINT_DX9;
    status = D3DKMTCreateContext(&context);
    if (status < 0) return status;
    args->hContext = (HANDLE)context.hContext;
    args->pCommandBuffer = context.pCommandBuffer;
    args->CommandBufferSize = context.CommandBufferSize;
    args->pAllocationList = context.pAllocationList;
    args->AllocationListSize = context.AllocationListSize;
    return S_OK;
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_destroy_context(HANDLE handle, const D3DDDICB_DESTROYCONTEXT *args)
{
    D3DKMT_DESTROYCONTEXT request = {(D3DKMT_HANDLE)args->hContext};
    (void)handle;
    return D3DKMTDestroyContext(&request);
}

static void dll_runos_test_addon_wddm_report_mode(const char *label, const D3DKMT_DISPLAYMODE *mode)
{
    DWORD written;
    char text[192];
    wsprintfA(text, "%s %ux%u fmt %u Hz %u (%u/%u) scan %u rotation %u prune %u validated %u rounded %u\n",
        label, mode->Width, mode->Height, mode->Format, mode->IntegerRefreshRate,
        mode->RefreshRate.Numerator, mode->RefreshRate.Denominator, mode->ScanLineOrdering,
        mode->DisplayOrientation, mode->Flags.ModePruningReason, mode->Flags.ValidatedAgainstMonitorCaps,
        mode->Flags.RoundedFakeMode);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
}

/* Preserve both alpha variants and fractional refresh rates at the active size. */
static HRESULT dll_runos_test_addon_wddm_list_modes(void)
{
    const D3DKMT_OPENADAPTERFROMHDC *adapter = &dll_runos_test_addon_wddm_adapter;
    const D3DKMT_DISPLAYMODE *current = &dll_runos_test_addon_wddm_current;
    D3DKMT_GETDISPLAYMODELIST list = {adapter->hAdapter, adapter->VidPnSourceId};
    NTSTATUS status = D3DKMTGetDisplayModeList(&list);
    UINT i;
    if (status) return status;
    if (!list.ModeCount || list.ModeCount > MAXDWORD / sizeof(*list.pModeList)) return E_UNEXPECTED;
    list.pModeList = HeapAlloc(GetProcessHeap(), 0, list.ModeCount * sizeof(*list.pModeList));
    if (!list.pModeList) return E_OUTOFMEMORY;
    dll_runos_test_addon_wddm_report_mode("Current", current);
    status = D3DKMTGetDisplayModeList(&list);
    if (!status) {
        for (i = 0; i < list.ModeCount; ++i) {
            const D3DKMT_DISPLAYMODE *mode = list.pModeList + i;
            if (mode->Width == current->Width && mode->Height == current->Height)
                dll_runos_test_addon_wddm_report_mode("Listed", mode);
        }
    }
    HeapFree(GetProcessHeap(), 0, list.pModeList);
    return status;
}

/* Query the active desktop without taking exclusive ownership. Open
 * one reference to the standard primary and release only that reference. */
static HRESULT dll_runos_test_addon_wddm_primary(void)
{
    const D3DKMT_OPENADAPTERFROMHDC *adapter = &dll_runos_test_addon_wddm_adapter;
    D3DKMT_GETSHAREDPRIMARYHANDLE primary = {adapter->hAdapter, adapter->VidPnSourceId};
    D3DKMT_QUERYRESOURCEINFO info = {dll_runos_test_addon_wddm_device.hDevice};
    D3DKMT_OPENRESOURCE open = {0};
    D3DDDI_OPENALLOCATIONINFO allocation = {0};
    D3DKMT_DESTROYALLOCATION release = {0};
    dll_runos_addon_wddm_surface surface;
    NTSTATUS status;
    DWORD written;
    char text[128];
    status = D3DKMTGetSharedPrimaryHandle(&primary);
    wsprintfA(text, "Primary source %u query %08lx present %u\n",
        primary.VidPnSourceId, status, !!primary.hSharedPrimary);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    if (status) return status;
    if (!primary.hSharedPrimary) return E_FAIL;
    info.hGlobalShare = primary.hSharedPrimary;
    status = D3DKMTQueryResourceInfo(&info);
    if (status) return status;
    wsprintfA(text, "Primary allocations %u runtime %u resource %u data %u\n",
        info.NumAllocations, info.PrivateRuntimeDataSize, info.ResourcePrivateDriverDataSize,
        info.TotalPrivateDriverDataSize);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    if (info.NumAllocations != 1 || info.TotalPrivateDriverDataSize != sizeof(surface) ||
        info.ResourcePrivateDriverDataSize) return E_UNEXPECTED;
    open.hDevice = info.hDevice;
    open.hGlobalShare = info.hGlobalShare;
    open.NumAllocations = 1;
    open.pOpenAllocationInfo = &allocation;
    open.TotalPrivateDriverDataBufferSize = sizeof(surface);
    open.pTotalPrivateDriverDataBuffer = &surface;
    if (info.PrivateRuntimeDataSize) {
        open.PrivateRuntimeDataSize = info.PrivateRuntimeDataSize;
        open.pPrivateRuntimeData = HeapAlloc(GetProcessHeap(), 0, info.PrivateRuntimeDataSize);
        if (!open.pPrivateRuntimeData) return E_OUTOFMEMORY;
    }
    status = D3DKMTOpenResource(&open);
    if (open.pPrivateRuntimeData) HeapFree(GetProcessHeap(), 0, open.pPrivateRuntimeData);
    if (status) return status;
    release.hDevice = open.hDevice;
    release.hResource = open.hResource;
    status = D3DKMTDestroyAllocation(&release);
    if (status) return status;
    if (!allocation.hAllocation || allocation.PrivateDriverDataSize != sizeof(surface)) return E_FAIL;
    wsprintfA(text, "Primary %ux%u fmt %u Hz %u/%u\n", surface.width, surface.height,
        surface.format, surface.refresh.Numerator, surface.refresh.Denominator);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    return surface.width && surface.height && dll_runos_addon_wddm_surface_format(surface.format)
        ? S_OK : E_FAIL;
}

/* Exercise the kernel share separately from Direct3D runtime policy. */
static HRESULT dll_runos_test_addon_wddm_share_allocation(void)
{
    dll_runos_addon_wddm_surface data = {16, 16, D3DDDIFMT_A8R8G8B8};
    D3DDDI_ALLOCATIONINFO info = {0};
    D3DKMT_CREATEALLOCATION request = {0};
    D3DKMT_DESTROYALLOCATION release = {0};
    NTSTATUS status;
    info.pPrivateDriverData = &data;
    info.PrivateDriverDataSize = sizeof(data);
    request.hDevice = dll_runos_test_addon_wddm_device.hDevice;
    request.NumAllocations = 1;
    request.pAllocationInfo = &info;
    request.Flags.CreateResource = 1;
    data.shared = 1;
    request.Flags.CreateShared = 1;
    status = D3DKMTCreateAllocation(&request);
    if (status < 0) return status;
    release.hDevice = request.hDevice;
    release.hResource = request.hResource;
    status = D3DKMTDestroyAllocation(&release);
    if (status < 0) return status;
    return request.hGlobalShare ? S_OK : E_FAIL;
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_allocate(HANDLE handle, D3DDDICB_ALLOCATE *args)
{
    D3DKMT_CREATEALLOCATION request = {0};
    NTSTATUS status;
    (void)handle;
    request.hDevice = dll_runos_test_addon_wddm_device.hDevice;
    request.pPrivateDriverData = args->pPrivateDriverData;
    request.PrivateDriverDataSize = args->PrivateDriverDataSize;
    request.Flags.CreateResource = args->hResource != NULL;
    request.hPrivateRuntimeResourceHandle = args->hResource;
    request.NumAllocations = args->NumAllocations;
    request.pAllocationInfo = args->pAllocationInfo;
    status = D3DKMTCreateAllocation(&request);
    if (status >= 0 && args->hResource)
        *(D3DKMT_HANDLE *)args->hResource = args->hKMResource = request.hResource;
    return status;
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_deallocate(HANDLE handle, const D3DDDICB_DEALLOCATE *args)
{
    D3DKMT_DESTROYALLOCATION request = {0};
    (void)handle;
    request.hDevice = dll_runos_test_addon_wddm_device.hDevice;
    if (args->hResource) request.hResource = *(const D3DKMT_HANDLE *)args->hResource;
    else {
        request.AllocationCount = args->NumAllocations;
        request.phAllocationList = args->HandleList;
    }
    return D3DKMTDestroyAllocation(&request);
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_render(HANDLE handle, D3DDDICB_RENDER *args)
{
    static D3DKMT_RENDER request;
    NTSTATUS status;
    (void)handle;
    SecureZeroMemory(&request, sizeof(request));
    request.hContext = (D3DKMT_HANDLE)args->hContext;
    request.CommandLength = args->CommandLength;
    request.AllocationCount = args->NumAllocations;
    status = D3DKMTRender(&request);
    if (status < 0) return status;
    args->pNewCommandBuffer = request.pNewCommandBuffer;
    args->NewCommandBufferSize = request.NewCommandBufferSize;
    args->pNewAllocationList = request.pNewAllocationList;
    args->NewAllocationListSize = request.NewAllocationListSize;
    return S_OK;
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_map(HANDLE handle, D3DDDICB_LOCK *args)
{
    D3DKMT_LOCK lock = {0};
    NTSTATUS status;
    (void)handle;
    lock.hDevice = dll_runos_test_addon_wddm_device.hDevice;
    lock.hAllocation = args->hAllocation;
    lock.Flags = args->Flags;
    status = D3DKMTLock(&lock);
    if (status < 0) return status;
    /* DISCARD may rename the allocation without changing its resource. */
    args->hAllocation = lock.hAllocation;
    args->pData = lock.pData;
    return status;
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_unmap(HANDLE handle, const D3DDDICB_UNLOCK *args)
{
    D3DKMT_UNLOCK request = {dll_runos_test_addon_wddm_device.hDevice, args->NumAllocations, args->phAllocations};
    (void)handle;
    return D3DKMTUnlock(&request);
}

static HRESULT dll_runos_test_addon_wddm_create(UINT index, UINT width, BOOL dynamic, HANDLE *value)
{
    D3DDDI_SURFACEINFO data = {width, 32, 1};
    D3DDDIARG_CREATERESOURCE args = {0};
    HRESULT hr;
    args.Format = D3DDDIFMT_A8R8G8B8;
    args.Pool = D3DDDIPOOL_VIDEOMEMORY;
    if (dynamic) {
        args.Flags.Texture = 1;
        args.Flags.Dynamic = 1;
        args.MipLevels = 1;
    } else args.Flags.RenderTarget = 1;
    args.pSurfList = &data;
    args.SurfCount = 1;
    args.hResource = dll_runos_test_addon_wddm_surfaces + index;
    hr = dll_runos_test_addon_wddm_ops.pfnCreateResource(dll_runos_test_addon_wddm_client.hDevice, &args);
    if (SUCCEEDED(hr)) *value = args.hResource;
    return hr;
}

static HRESULT dll_runos_test_addon_wddm_discard(HANDLE texture, UINT color)
{
    HANDLE device = dll_runos_test_addon_wddm_client.hDevice;
    D3DDDIARG_LOCK lock;
    D3DDDIARG_UNLOCK unlock = {texture};
    HRESULT hr;
    UINT x, y;
    SecureZeroMemory(&lock, sizeof(lock));
    lock.hResource = texture;
    lock.Flags.WriteOnly = 1;
    lock.Flags.Discard = 1;
    hr = dll_runos_test_addon_wddm_ops.pfnLock(device, &lock);
    if (FAILED(hr)) return hr;
    for (y = 0; y < 32; ++y) {
        UINT *row = (UINT *)((BYTE *)lock.pSurfData + lock.Pitch * y);
        for (x = 0; x < 32; ++x) row[x] = color;
    }
    return dll_runos_test_addon_wddm_ops.pfnUnlock(device, &unlock);
}

/* Four scissored strips. The first two sample the translucent tile
 * above row 25. The second two sample the opaque tile throughout. */
static const struct {
    UINT color, alpha, upper, lower;
} dll_runos_test_addon_wddm_stages[] = {
    {D3DTOP_MODULATE,   D3DTOP_MODULATE,   0x20114400, 0x40009900},
    {D3DTOP_SELECTARG1, D3DTOP_SELECTARG2, 0x40224488, 0x400099aa},
    {D3DTOP_SELECTARG2, D3DTOP_SELECTARG1, 0xff80ff00, 0xff80ff00},
    {D3DTOP_DISABLE,    D3DTOP_DISABLE,    0x4080ff00, 0x4080ff00}
};

static UINT dll_runos_test_addon_wddm_expected(UINT x, UINT y)
{
    UINT expected = 0xffaa2200;
    if (x >= 21 && x < 25 && y >= 10 && y < 16) return x < 23 ? 0x80402010 : 0xc0112233;
    if (x >= 24 && x < 26 && y >= 22 && y < 28) return 0xff5599aa;
    if (x >= 16 && x < 24 && y >= 22 && y < 28) {
        UINT strip = (x - 16) / 2;
        expected = y < 25 ? dll_runos_test_addon_wddm_stages[strip].upper
                          : dll_runos_test_addon_wddm_stages[strip].lower;
    }
    if (x >= 5 && x < 21 && y >= 8 && y < 20) expected = 0xff0099aa;
    if (x >= 26 && x < 58 && y >= 4 && y < 28)
        expected = x < 42 && y < 16 ? 0x80224488 : 0xff0099aa;
    if (x < 16 && y >= 20)
        expected = x < 8 && y < 26 ? 0x80220088 : 0xff0000aa;
    if (x >= 4 && x < 10 && y >= 22 && y < 28)
        expected |= x < 8 && y < 26 ? 0x00002200 : 0x00009900;
    if (x >= 1 && x < 5 && y >= 13 && y < 19)
        expected = y < 16 ? 0xffaa3300 : 0xffaa9900;
    return expected;
}

static HRESULT dll_runos_test_addon_wddm_verify(HANDLE surface)
{
    static D3DDDIARG_LOCK lock;
    D3DDDIARG_UNLOCK unlock = {surface};
    UINT x, y, errors = 0;
    HRESULT hr;
    lock.hResource = surface;
    lock.Flags.ReadOnly = 1;
    hr = dll_runos_test_addon_wddm_ops.pfnLock(dll_runos_test_addon_wddm_client.hDevice, &lock);
    if (FAILED(hr)) return hr;
    for (y = 0; y < 32; ++y) {
        const UINT *row = (const UINT *)((BYTE *)lock.pSurfData + lock.Pitch * y);
        for (x = 0; x < 64; ++x) {
            errors += row[x] != dll_runos_test_addon_wddm_expected(x, y);
        }
    }
    hr = dll_runos_test_addon_wddm_ops.pfnUnlock(dll_runos_test_addon_wddm_client.hDevice, &unlock);
    return FAILED(hr) ? hr : errors;
}

/* The long vertex program crosses the compact limit. MOVA rounds 1.75 to 2.
 * Only c[253 + a0.x] supplies the unit scale for the position. */
static HRESULT dll_runos_test_addon_wddm_long_vertex(D3DDDIARG_CREATEVERTEXSHADERFUNC *vertex)
{
    static const UINT prefix[] = {
        0x05000000 | D3DSIO_DEF, 0xa00f0000, 0x3fe00000, 0, 0, 0,
        0x05000000 | D3DSIO_DEF, 0xa00f00ff, 0x3f800000, 0x3f800000, 0x3f800000, 0x3f800000,
        0x02000000 | D3DSIO_MOVA, 0xb0010000, 0xa0000000
    };
    static const UINT tail[] = {
        /* Skip the degenerate position at the boundary between packet sections. */
        0x01000000 | D3DSIO_IF, 0xe0e40800,
        0x01000000 | D3DSIO_CALL, 0xa0e4100f,
        D3DSIO_ELSE,
        0x02000000 | D3DSIO_MOV, 0xc00f0000, 0xa0e400ff,
        D3DSIO_ENDIF,
        0x02000000 | D3DSIO_MOV, 0xe00f0007, 0x90e4000f, /* oT7 = v15 */
        D3DSIO_RET, 0x01000000 | D3DSIO_LABEL, 0xa0e4100f,
        0x04000000 | D3DSIO_MUL, 0xc00f0000, 0x80e40000, 0xa0e420fd, 0xb0000000,
        D3DSIO_RET, D3DSIO_END
    };
    enum { header = 7, moves = 62 };
    static UINT words[header + ARRAYSIZE(prefix) + moves * 3 + ARRAYSIZE(tail)];
    UINT i, n = header;
    CopyMemory(words, dll_runos_test_addon_wddm_vs, n * sizeof(UINT));
    words[6] = 0x900f000f; /* Bind TEXCOORD0 to v15. */
    CopyMemory(words + n, prefix, sizeof(prefix));
    n += ARRAYSIZE(prefix);
    for (i = 0; i < moves; ++i) {
        words[n++] = 0x02000000 | D3DSIO_MOV;
        words[n++] = 0x800f0000;
        words[n++] = i ? 0x80e40000 : 0x90e40000;
    }
    CopyMemory(words + n, tail, sizeof(tail));
    vertex->Size = sizeof(words);
    return dll_runos_test_addon_wddm_ops.pfnCreateVertexShaderFunc(
        dll_runos_test_addon_wddm_client.hDevice, vertex, words);
}

/* ps_2_0 limit: 32 texture slots and 64 arithmetic slots. Positive t0
 * survives TEXKILL. Only the final two instructions combine s15 red
 * with s0 green/blue/alpha and publish the pixel. */
static HRESULT dll_runos_test_addon_wddm_long_pixel(D3DDDIARG_CREATEPIXELSHADER *pixel)
{
    static const UINT prefix[] = {
        D3DPS_VERSION(2, 0),
        0x0200001f, 0x80000000, 0xb00f0000 | D3DSPDM_MSAMPCENTROID | D3DSPDM_PARTIALPRECISION,
        0x0200001f, 0x90000000, 0xa00f0800,
        0x0200001f, 0x90000000, 0xa00f080f,
        0x03000042, 0x800f0000, 0xb0e40000, 0xa0e40800,
        0x03000042, 0x800f0001, 0xb0e40000, 0xa0e4080f
    };
    static const UINT tail[] = {
        0x02000001, 0x80010000, 0x80e40001,
        0x02000001, 0x800f0800, 0x80e40000, D3DSIO_END
    };
    enum { kills = 32 - 2, moves = 64 - 2 };
    static UINT words[ARRAYSIZE(prefix) + kills * 2 + moves * 3 + ARRAYSIZE(tail)];
    UINT i, n = ARRAYSIZE(prefix);
    CopyMemory(words, prefix, sizeof(prefix));
    for (i = 0; i < kills; ++i) {
        words[n++] = 0x01000000 | D3DSIO_TEXKILL;
        words[n++] = 0xb00f0000;
    }
    for (i = 0; i < moves; ++i) {
        words[n++] = 0x02000000 | D3DSIO_MOV;
        words[n++] = 0x800f0000 | D3DSPDM_PARTIALPRECISION;
        words[n++] = 0x80e40000;
    }
    CopyMemory(words + n, tail, sizeof(tail));
    pixel->CodeSize = sizeof(words);
    return dll_runos_test_addon_wddm_ops.pfnCreatePixelShader(
        dll_runos_test_addon_wddm_client.hDevice, pixel, words);
}

static HRESULT APIENTRY dll_runos_test_addon_wddm_select(HANDLE handle, D3DDDICB_SETDISPLAYMODE *args)
{
    D3DKMT_CREATEDEVICE *device = handle;
    D3DKMT_SETDISPLAYMODE mode = {device->hDevice, args->hPrimaryAllocation,
        dll_runos_test_addon_wddm_current.ScanLineOrdering, dll_runos_test_addon_wddm_current.DisplayOrientation};
    NTSTATUS status = D3DKMTSetDisplayMode(&mode);
    args->PrivateDriverFormatAttribute = mode.PrivateDriverFormatAttribute;
    return status;
}

static HRESULT dll_runos_test_addon_wddm_failed(const char *stage, HRESULT status)
{
    DWORD written;
    char text[64];
    wsprintfA(text, "Scanout %s %08lx\n", stage, status);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    return status;
}

/* The runtime retains the interval while PresentCb supplies the page. */
static D3DDDI_FLIPINTERVAL_TYPE dll_runos_test_addon_wddm_interval;
static UINT dll_runos_test_addon_wddm_count;

static HRESULT APIENTRY dll_runos_test_addon_wddm_flip(HANDLE handle, const D3DDDICB_PRESENT *args)
{
    D3DKMT_CREATEDEVICE *device = handle;
    D3DKMT_PRESENT present;
    D3DKMT_GETDEVICESTATE state = {0};
    D3DKMT_WAITFORVERTICALBLANKEVENT blank = {dll_runos_test_addon_wddm_adapter.hAdapter,
        device->hDevice, dll_runos_test_addon_wddm_adapter.VidPnSourceId};
    DWORD start = GetTickCount();
    NTSTATUS status;
    SecureZeroMemory(&present, sizeof(present));
    present.hContext = (D3DKMT_HANDLE)args->hContext;
    present.hSource = args->hSrcAllocation;
    present.FlipInterval = dll_runos_test_addon_wddm_interval;
    present.Flags.Flip = present.Flags.PresentCountValid = 1;
    present.PresentCount = ++dll_runos_test_addon_wddm_count;
    status = D3DKMTPresent(&present);
    if (status) return dll_runos_test_addon_wddm_failed("Present", status);
    state.hDevice = device->hDevice;
    state.StateType = D3DKMT_DEVICESTATE_PRESENT;
    state.PresentState.VidPnSourceId = blank.VidPnSourceId;
    do {
        status = D3DKMTWaitForVerticalBlankEvent(&blank);
        if (status) return dll_runos_test_addon_wddm_failed("VBlank", status);
        status = D3DKMTGetDeviceState(&state);
        if (status) return dll_runos_test_addon_wddm_failed("Statistics", status);
        if (state.PresentState.PresentStats.PresentCount == present.PresentCount) return S_OK;
    } while (GetTickCount() - start < 3000);
    return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
}

#define DLL_RUNOS_TEST_ADDON_WDDM_STEP(call) do { stage = #call; result = (call); if (result != 0) goto done; } while (0)

#define DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(call) do { HRESULT status = (call); if (!result && status) { stage = #call; result = status; } } while (0)

/* A flip page is a real render target. XRGB must behave as opaque
 * even if the unused high byte in the fill was zero. */
static HRESULT dll_runos_test_addon_wddm_blend_page(HANDLE device, HANDLE page, UINT index, UINT color)
{
    static const D3DDDIVERTEXELEMENT fields[] = {
        {0, 0, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_POSITION, 0},
        {0, 8, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0}
    };
    static const FLOAT points[][4] = {{-1, 1}, {1, 1}, {-1, -1}, {1, -1}};
    static const FLOAT white[] = {1, 1, 1, 1};
    static const UINT solid[] = {D3DPS_VERSION(2, 0), 0x02000001, 0x800f0800, 0xa0e40000, D3DSIO_END};
    D3DDDI_DEVICEFUNCS *ops = &dll_runos_test_addon_wddm_ops;
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {2};
    D3DDDIARG_CREATEVERTEXSHADERFUNC vs = {sizeof(dll_runos_test_addon_wddm_vs)};
    D3DDDIARG_CREATEPIXELSHADER ps = {sizeof(solid)};
    D3DDDIARG_SETPIXELSHADERCONST constants = {0, 1};
    D3DDDIARG_SETSTREAMSOURCEUM stream = {0, sizeof(points[0])};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLESTRIP, 0, 2};
    D3DDDIARG_SETRENDERTARGET target = {0};
    D3DDDIARG_RENDERSTATE states[] = {
        {D3DDDIRS_CULLMODE, D3DCULL_NONE}, {D3DDDIRS_ALPHABLENDENABLE, TRUE},
        {D3DDDIRS_SRCBLEND, index ? D3DBLEND_INVDESTCOLOR : D3DBLEND_DESTALPHA},
        {D3DDDIRS_DESTBLEND, index ? D3DBLEND_ZERO : D3DBLEND_INVDESTALPHA}
    };
    D3DDDIARG_LOCK lock = {page, index};
    D3DDDIARG_UNLOCK unlock = {page, index};
    HRESULT result;
    const char *stage = "Pixel";
    UINT i, actual, expected = (index ? ~color : 0xffffff) & 0xffffff;
    target.hRenderTarget = page;
    target.SubResourceIndex = index;
    lock.Flags.ReadOnly = TRUE;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetRenderTarget(device, &target));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnCreateVertexShaderDecl(device, &layout, fields));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnCreateVertexShaderFunc(device, &vs, dll_runos_test_addon_wddm_vs));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnCreatePixelShader(device, &ps, solid));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetVertexShaderFunc(device, vs.ShaderHandle));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetPixelShader(device, ps.ShaderHandle));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetPixelShaderConst(device, &constants, white));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetStreamSourceUm(device, &stream, points));
    for (i = 0; i < ARRAYSIZE(states); ++i) DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetRenderState(device, states + i));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnDrawPrimitive(device, &draw, NULL));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnLock(device, &lock));
    actual = ((const UINT *)((const BYTE *)lock.pSurfData + lock.Pitch * 8))[8] & 0xffffff;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnUnlock(device, &unlock));
    if (actual != expected) {
        stage = "Blend pixel";
        result = E_FAIL;
    }
done:
    if (ps.ShaderHandle) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(ops->pfnDeletePixelShader(device, ps.ShaderHandle));
    if (vs.ShaderHandle) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(ops->pfnDeleteVertexShaderFunc(device, vs.ShaderHandle));
    if (layout.ShaderHandle) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle));
    return result ? dll_runos_test_addon_wddm_failed(stage, result) : S_OK;
}

static BOOL dll_runos_test_addon_wddm_paired;

static HRESULT dll_runos_test_addon_wddm_page(HANDLE device, HANDLE back, UINT index, D3DCOLOR color)
{
    D3DDDIARG_COLORFILL fill = {back, index, {0, 0, dll_runos_test_addon_wddm_current.Width,
        dll_runos_test_addon_wddm_current.Height}, dll_runos_test_addon_wddm_paired ? color & 0xffffff : color};
    D3DDDIARG_PRESENT present = {0};
    HRESULT hr = dll_runos_test_addon_wddm_ops.pfnColorFill(device, &fill);
    if (hr) return dll_runos_test_addon_wddm_failed("Fill", hr);
    if (dll_runos_test_addon_wddm_paired) {
        hr = dll_runos_test_addon_wddm_blend_page(device, back, index, color);
        if (hr) return hr;
    }
    present.hSrcResource = back;
    present.SrcSubResourceIndex = index;
    present.Flags.Flip = 1;
    present.FlipInterval = dll_runos_test_addon_wddm_interval;
    return dll_runos_test_addon_wddm_ops.pfnPresent(device, &present);
}

typedef enum dll_runos_test_addon_wddm_page_role {
    DLL_RUNOS_TEST_ADDON_WDDM_FRONT,
    DLL_RUNOS_TEST_ADDON_WDDM_BACK,
    DLL_RUNOS_TEST_ADDON_WDDM_OFFSCREEN
} dll_runos_test_addon_wddm_page_role;

static HRESULT dll_runos_test_addon_wddm_output_page(dll_runos_test_addon_wddm_page_role role, HANDLE *page)
{
    const D3DKMT_DISPLAYMODE *mode = &dll_runos_test_addon_wddm_current;
    D3DDDI_SURFACEINFO surface[2] = {{mode->Width, mode->Height, 1}, {mode->Width, mode->Height, 1}};
    D3DDDIARG_CREATERESOURCE args = {0};
    HRESULT hr;
    args.Format = D3DDDIFMT_X8R8G8B8;
    args.Pool = D3DDDIPOOL_VIDEOMEMORY;
    args.Flags.RenderTarget = 1;
    args.Flags.NotLockable = role != DLL_RUNOS_TEST_ADDON_WDDM_FRONT;
    if (role != DLL_RUNOS_TEST_ADDON_WDDM_OFFSCREEN) {
        args.Flags.Primary = 1;
        args.VidPnSourceId = dll_runos_test_addon_wddm_adapter.VidPnSourceId;
        args.RefreshRate = mode->RefreshRate;
    }
    args.pSurfList = surface;
    args.SurfCount = dll_runos_test_addon_wddm_paired && role == DLL_RUNOS_TEST_ADDON_WDDM_FRONT ? 2 : 1;
    args.hResource = dll_runos_test_addon_wddm_surfaces + role;
    hr = dll_runos_test_addon_wddm_ops.pfnCreateResource(dll_runos_test_addon_wddm_client.hDevice, &args);
    if (SUCCEEDED(hr)) *page = args.hResource;
    return hr;
}

static HRESULT dll_runos_test_addon_wddm_scanout(HANDLE *primary, HANDLE *back)
{
    D3DDDIARG_SETDISPLAYMODE select = {0};
    HANDLE device = dll_runos_test_addon_wddm_client.hDevice;
    HRESULT hr = dll_runos_test_addon_wddm_ops.pfnFlush(device);
    if (hr) return dll_runos_test_addon_wddm_failed("Flush", hr);
    if (!*primary) {
        hr = dll_runos_test_addon_wddm_output_page(DLL_RUNOS_TEST_ADDON_WDDM_FRONT, primary);
        if (hr) return dll_runos_test_addon_wddm_failed("Primary", hr);
    }
    select.hResource = *primary;
    hr = dll_runos_test_addon_wddm_ops.pfnSetDisplayMode(device, &select);
    if (hr) return dll_runos_test_addon_wddm_failed("Mode", hr);
    if (!dll_runos_test_addon_wddm_paired) hr = dll_runos_test_addon_wddm_output_page(DLL_RUNOS_TEST_ADDON_WDDM_BACK, back);
    if (hr) return dll_runos_test_addon_wddm_failed("Back", hr);
    dll_runos_test_addon_wddm_interval = D3DDDI_FLIPINTERVAL_ONE;
    hr = dll_runos_test_addon_wddm_page(device, *back ? *back : *primary, dll_runos_test_addon_wddm_paired ? 1 : 0, 0xff226688);
    if (hr) return hr;
    dll_runos_test_addon_wddm_interval = D3DDDI_FLIPINTERVAL_IMMEDIATE;
    hr = dll_runos_test_addon_wddm_page(device, *primary, 0, 0xff884422);
    if (hr) return hr;
    return dll_runos_test_addon_wddm_count == 2 ? S_OK : E_FAIL;
}

/* Exercise source ownership independently of D3D9 swap-chain creation.
 * Release before asking Windows for the desktop primary again. */
static HRESULT dll_runos_test_addon_wddm_owner(D3DKMT_VIDPNSOURCEOWNER_TYPE type, BOOL scanout)
{
    D3DKMT_SETVIDPNSOURCEOWNER owner = {dll_runos_test_addon_wddm_device.hDevice,
        &type, &dll_runos_test_addon_wddm_adapter.VidPnSourceId, 1};
    NTSTATUS status;
    DWORD written;
    char text[96];
    NTSTATUS release;
    HANDLE primary = NULL, back = NULL;
    HRESULT selected, destroyed = S_OK, retired = S_OK;
    if (dll_runos_test_addon_wddm_paired) {
        selected = dll_runos_test_addon_wddm_output_page(DLL_RUNOS_TEST_ADDON_WDDM_FRONT, &primary);
        if (selected) return dll_runos_test_addon_wddm_failed("Pre-owner pair", selected);
    }
    status = D3DKMTSetVidPnSourceOwner(&owner);
    if (status) {
        if (primary) dll_runos_test_addon_wddm_ops.pfnDestroyResource(
            dll_runos_test_addon_wddm_client.hDevice, primary);
        return dll_runos_test_addon_wddm_failed("Owner", status);
    }
    selected = scanout ? dll_runos_test_addon_wddm_scanout(&primary, &back) : S_OK;
    owner.VidPnSourceCount = 0;
    owner.pType = NULL;
    owner.pVidPnSourceId = NULL;
    release = D3DKMTSetVidPnSourceOwner(&owner);
    wsprintfA(text, "Source owner %u acquired, release %08lx\n", type, release);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    if (back) retired = dll_runos_test_addon_wddm_ops.pfnDestroyResource(
        dll_runos_test_addon_wddm_client.hDevice, back);
    if (primary) destroyed = dll_runos_test_addon_wddm_ops.pfnDestroyResource(
        dll_runos_test_addon_wddm_client.hDevice, primary);
    if (scanout) {
        wsprintfA(text, "Primary %u back %u presents %u flip %08lx destroy %08lx %08lx\n",
            !!primary, !!back, dll_runos_test_addon_wddm_count, selected, retired, destroyed);
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    }
    if (release) return release;
    /* This probe takes ownership directly, outside the window manager's
     * fullscreen transition. Let GDI repaint the exposed desktop even
     * when the exclusive owner did not install a new primary. */
    if (type == D3DKMT_VIDPNSOURCEOWNER_EXCLUSIVE &&
        !RedrawWindow(NULL, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN))
        return E_FAIL;
    if (selected) return selected;
    if (retired) return retired;
    if (destroyed) return destroyed;
    return scanout ? S_OK : dll_runos_test_addon_wddm_primary();
}

/* DWM can own the source without exposing a shared GDI primary. Check the
 * original desktop path on both sides of the exclusive presentation. */
static HRESULT dll_runos_test_addon_wddm_desktop_flip(void)
{
    typedef HRESULT (WINAPI *query_composition)(BOOL *);
    HMODULE module = LoadLibraryW(L"dwmapi.dll");
    query_composition query;
    BOOL before, after;
    HRESULT hr;
    if (!module) return HRESULT_FROM_WIN32(GetLastError());
    query = (query_composition)GetProcAddress(module, "DwmIsCompositionEnabled");
    hr = query ? query(&before) : E_NOINTERFACE;
    if (!hr) hr = dll_runos_test_addon_wddm_owner(D3DKMT_VIDPNSOURCEOWNER_EXCLUSIVE, TRUE);
    if (!hr) hr = query(&after);
    FreeLibrary(module);
    if (hr) return hr;
    if (before != after) return E_FAIL;
    return after ? S_OK : dll_runos_test_addon_wddm_primary();
}

static HRESULT dll_runos_test_addon_wddm_display(void)
{
    const D3DKMT_OPENADAPTERFROMHDC *adapter = &dll_runos_test_addon_wddm_adapter;
    D3DKMT_DRIVERVERSION version = (D3DKMT_DRIVERVERSION)0;
    D3DKMT_QUERYADAPTERINFO model = {
        adapter->hAdapter, KMTQAITYPE_DRIVERVERSION, &version, sizeof(version)
    };
    D3DKMT_CURRENTDISPLAYMODE mode;
    D3DKMT_SEGMENTSIZEINFO memory = {0};
    D3DKMT_FLIPQUEUEINFO flips = {0};
    D3DKMT_QUERYADAPTERINFO queries[] = {
        {adapter->hAdapter, KMTQAITYPE_CURRENTDISPLAYMODE, &mode, sizeof(mode)},
        {adapter->hAdapter, KMTQAITYPE_GETSEGMENTSIZE, &memory, sizeof(memory)},
        {adapter->hAdapter, KMTQAITYPE_FLIPQUEUEINFO, &flips, sizeof(flips)}
    };
    DWORD written;
    UINT i;
    char text[160];
    /* Report the active kernel adapter separately from package metadata.
     * Earlier kernels may not implement this diagnostic query. */
    NTSTATUS model_status = D3DKMTQueryAdapterInfo(&model);
    wsprintfA(text, "KMT driver model %u status %08lx LUID %08lx:%08lx source %u\n",
        (UINT)version, model_status, (DWORD)adapter->AdapterLuid.HighPart,
        adapter->AdapterLuid.LowPart, adapter->VidPnSourceId);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    SecureZeroMemory(&mode, sizeof(mode));
    mode.VidPnSourceId = adapter->VidPnSourceId;
    for (i = 0; i < ARRAYSIZE(queries); ++i) {
        NTSTATUS status = D3DKMTQueryAdapterInfo(queries + i);
        if (status) {
            wsprintfA(text, "Adapter query %u failed %08lx\n", queries[i].Type, status);
            WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
            return status;
        }
    }
    dll_runos_test_addon_wddm_current = mode.DisplayMode;
    wsprintfA(text, "KMT %ux%u fmt %u %u Hz VRAM %u MiB flip hw/sw %u/%u interval %u\n",
        mode.DisplayMode.Width, mode.DisplayMode.Height, mode.DisplayMode.Format,
        mode.DisplayMode.IntegerRefreshRate, (UINT)(memory.DedicatedVideoMemorySize >> 20),
        flips.MaxHardwareFlipQueueLength, flips.MaxSoftwareFlipQueueLength, flips.FlipFlags.FlipInterval);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    return S_OK;
}

typedef struct dll_runos_test_addon_wddm_cadence {
    LARGE_INTEGER ticks[31];
    DWORD elapsed;
} dll_runos_test_addon_wddm_cadence;

static HRESULT dll_runos_test_addon_wddm_vblanks(D3DKMT_WAITFORVERTICALBLANKEVENT *blank,
    dll_runos_test_addon_wddm_cadence *sample)
{
    DWORD start_ms = GetTickCount();
    UINT i;
    QueryPerformanceCounter(sample->ticks);
    for (i = 1; i < ARRAYSIZE(sample->ticks); ++i) {
        NTSTATUS status = D3DKMTWaitForVerticalBlankEvent(blank);
        if (status) return status;
        QueryPerformanceCounter(sample->ticks + i);
    }
    sample->elapsed = GetTickCount() - start_ms;
    return S_OK;
}

static void dll_runos_test_addon_wddm_times(const dll_runos_test_addon_wddm_cadence *sample)
{
    LARGE_INTEGER frequency;
    DWORD written;
    UINT i;
    char text[96];
    QueryPerformanceFrequency(&frequency);
    wsprintfA(text, "30 vblanks %lu ms, QPC %lu Hz\n", sample->elapsed, frequency.LowPart);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    for (i = 1; i < ARRAYSIZE(sample->ticks); ++i) {
        wsprintfA(text, "%lu%c", sample->ticks[i].LowPart - sample->ticks[i - 1].LowPart, i % 6 ? ' ' : '\n');
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    }
}

void WINAPI dll_runos_test_addon_wddm_run(void)
{
    static char text[256];
    D3DDDIARG_CREATEQUERY event = {D3DDDIQUERYTYPE_EVENT};
    D3DDDIARG_ISSUEQUERY issue = {0};
    D3DDDIARG_GETQUERYDATA query_data = {0};
    BOOL completed = FALSE;
    static D3DDDI_ADAPTERCALLBACKS callbacks;
    static D3DDDI_DEVICECALLBACKS calls;
    static D3DDDI_ADAPTERFUNCS api;
    static D3DDDIARG_OPENADAPTER open = {0};
    D3DKMT_DESTROYDEVICE dd = {0};
    D3DKMT_CLOSEADAPTER close = {0};
    static D3DDDIARG_COLORFILL fill = {NULL, 0, {0, 0, 64, 32}, 0xffaa2200};
    static D3DDDIARG_SETRENDERTARGET target = {0};
    static D3DDDIARG_CLEAR clear = {D3DCLEAR_TARGET, 0xff0099aa};
    static RECT area = {3, 7, 19, 19};
    static D3DDDIARG_BLT copy = {NULL, 0, {3, 7, 19, 19}, NULL, 0, {5, 8, 21, 20}};
    /* D3D9 pixel centers, destination [0,16) x [20,32). */
    static const FLOAT vertices[][2] = {
        {-1.015625f, -0.21875f}, {-0.515625f, -0.21875f},
        {-1.015625f, -0.96875f}, {-0.515625f, -0.96875f}
    };
    /* Stream seven has a different stride and a nonzero field offset. */
    static FLOAT coords[][3] = {
        {0, 3.f/32, 7.f/32}, {0, 19.f/32, 7.f/32},
        {0, 3.f/32, 19.f/32}, {0, 19.f/32, 19.f/32}
    };
    static const FLOAT tint[] = {1, 0, 1, 1};
    static const FLOAT white[] = {1, 1, 1, 1};
    static const D3DDDIARG_RENDERSTATE blend[] = {
        {D3DDDIRS_ALPHABLENDENABLE, TRUE},
        {D3DDDIRS_SRCBLEND, D3DBLEND_SRCALPHA},
        {D3DDDIRS_DESTBLEND, D3DBLEND_INVSRCALPHA},
        {D3DDDIRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_GREEN},
        {D3DDDIRS_SCISSORTESTENABLE, TRUE}
    };
    static const RECT narrow = {0, 0, 5, 32};
    static const D3DDDIARG_VIEWPORTINFO viewport = {1, 3, 32, 16};
    static const D3DDDIARG_ZRANGE depth = {0.25f, 0.75f};
    static const RECT clip = {4, 22, 10, 28};
    UINT i;
    static const D3DDDIVERTEXELEMENT fields[] = {
        {0, 0, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_POSITION, 0},
        {7, 4, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0}
    };
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {2};
    const BOOL use_position = TRUE;
    D3DDDIARG_SETVERTEXSHADERCONSTB condition = {0, 1};
    D3DDDIARG_CREATEVERTEXSHADERFUNC extended = {0};
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(dll_runos_test_addon_wddm_vs)};
    /* Pass position and UV through, supply diffuse RGBA (.5, 1, 0, .25). */
    static const UINT diffuse[] = {
        D3DVS_VERSION(2, 0),
        0x0200001f, 0x80000000, 0x900f0000,
        0x0200001f, 0x80000005, 0x900f0001,
        0x05000000 | D3DSIO_DEF, 0xa00f0000, 0x3f000000, 0x3f800000, 0, 0x3e800000,
        0x02000000 | D3DSIO_MOV, 0xc00f0000, 0x90e40000,
        0x02000000 | D3DSIO_MOV, 0xe00f0000, 0x90e40001,
        0x02000000 | D3DSIO_MOV, 0xd00f0000, 0xa0e40000,
        D3DSIO_END
    };
    D3DDDIARG_CREATEVERTEXSHADERFUNC colored = {sizeof(diffuse)};
    /* Project twice the original texture coordinates by w=2. The
     * viewport and scissor expectations must remain exactly the same. */
    static const UINT projected[] = {
        D3DPS_VERSION(2, 0),
        0x0200001f, 0x80000000, 0xb00f0007,
        0x0200001f, 0x90000000, 0xa00f0800,
        0x03000000 | D3DSIO_ADD, 0x800f0000, 0xb0e40007, 0xb0e40007,
        0x01000000 | D3DSIO_TEXKILL, 0x800f0000,
        0x03000000 | D3DSIO_TEX | D3DSI_TEXLD_PROJECT, 0x800f0001, 0x80e40000, 0xa0e40800,
        0x02000000 | D3DSIO_MOV, 0x800f0800, 0x80e40001,
        D3DSIO_END
    };
    D3DDDIARG_CREATEPIXELSHADER projection = {sizeof(projected)};
    D3DDDIARG_CREATEPIXELSHADER pair = {0};
    HANDLE dynamic_texture = NULL;
    D3DDDI_SURFACEINFO coordinates = {sizeof(coords), 1, 1};
    D3DDDIARG_CREATERESOURCE buffer;
    D3DDDIARG_SETSTREAMSOURCE uv = {7, NULL, 0, sizeof(coords[0])};
    D3DDDIARG_COLORFILL second = {NULL, 0, {0, 0, 16, 32}, 0xff550000};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(dll_runos_test_addon_wddm_ps)};
    D3DDDIARG_SETPIXELSHADERCONST constants = {0, 1};
    D3DDDIARG_SETSTREAMSOURCEUM stream = {0, sizeof(vertices[0])};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLESTRIP, 0, 2};
    D3DKMT_WAITFORVERTICALBLANKEVENT blank;
    D3DKMT_GETSCANLINE raster = {0};
    DWORD written;
    dll_runos_test_addon_wddm_cadence sample;
    HRESULT result;
    const char *stage;
    const WCHAR *line = GetCommandLineW();
    int length = lstrlenW(line);
    HMODULE module = LoadLibraryW(L"runumd.dll");
    PFND3DDDI_OPENADAPTER start = (PFND3DDDI_OPENADAPTER)GetProcAddress(module, "OpenAdapter");
    if (!start) ExitProcess(GetLastError());
    dll_runos_test_addon_wddm_adapter.hDc = GetDC(NULL);
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(D3DKMTOpenAdapterFromHdc(&dll_runos_test_addon_wddm_adapter));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_display());
    dll_runos_test_addon_wddm_device.hAdapter = dll_runos_test_addon_wddm_adapter.hAdapter;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(D3DKMTCreateDevice(&dll_runos_test_addon_wddm_device));
    /* Run the KMT reproducer independently of the transfer suite. */
    {
        if (length >= 7 && !lstrcmpW(line + length - 7, L" /owner")) {
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_owner(D3DKMT_VIDPNSOURCEOWNER_SHARED, FALSE));
            goto done;
        }
        if (length >= 11 && !lstrcmpW(line + length - 11, L" /exclusive")) {
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_owner(D3DKMT_VIDPNSOURCEOWNER_EXCLUSIVE, FALSE));
            goto done;
        }
        if (length >= 9 && !lstrcmpW(line + length - 9, L" /primary")) {
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_primary());
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_list_modes());
            goto done;
        }
        if (length >= 7 && !lstrcmpW(line + length - 7, L" /share")) {
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_share_allocation());
            goto done;
        }
    }
    callbacks.pfnQueryAdapterInfoCb = dll_runos_test_addon_wddm_query;
    open.hAdapter = &dll_runos_test_addon_wddm_adapter;
    open.pAdapterCallbacks = &callbacks;
    open.pAdapterFuncs = &api;
    open.Interface = 9;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(start(&open));
    calls.pfnCreateContextCb = dll_runos_test_addon_wddm_create_context;
    calls.pfnDestroyContextCb = dll_runos_test_addon_wddm_destroy_context;
    calls.pfnPresentCb = dll_runos_test_addon_wddm_flip;
    calls.pfnSetDisplayModeCb = dll_runos_test_addon_wddm_select;
    calls.pfnAllocateCb = dll_runos_test_addon_wddm_allocate;
    calls.pfnDeallocateCb = dll_runos_test_addon_wddm_deallocate;
    calls.pfnRenderCb = dll_runos_test_addon_wddm_render;
    calls.pfnLockCb = dll_runos_test_addon_wddm_map;
    calls.pfnUnlockCb = dll_runos_test_addon_wddm_unmap;
    dll_runos_test_addon_wddm_client.hDevice = &dll_runos_test_addon_wddm_device;
    dll_runos_test_addon_wddm_client.pCallbacks = &calls;
    dll_runos_test_addon_wddm_client.pDeviceFuncs = &dll_runos_test_addon_wddm_ops;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(api.pfnCreateDevice(open.hAdapter, &dll_runos_test_addon_wddm_client));
    dll_runos_test_addon_wddm_paired = length >= 6 && !lstrcmpW(line + length - 6, L" /pair");
    if (dll_runos_test_addon_wddm_paired || (length >= 9 && !lstrcmpW(line + length - 9, L" /scanout"))) {
        /* Exercise both pre-ownership contracts. /pair supplies the
         * scanout pages directly. /scanout keeps an ordinary target. */
        if (!dll_runos_test_addon_wddm_paired) DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_output_page(
            DLL_RUNOS_TEST_ADDON_WDDM_OFFSCREEN, &second.hResource));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_desktop_flip());
        goto done;
    }
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_create(0, 32, FALSE, &copy.hSrcResource));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_create(1, 64, FALSE, &copy.hDstResource));
    fill.hResource = copy.hDstResource;
    target.hRenderTarget = copy.hSrcResource;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnColorFill(dll_runos_test_addon_wddm_client.hDevice, &fill));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetRenderTarget(dll_runos_test_addon_wddm_client.hDevice, &target));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnClear(dll_runos_test_addon_wddm_client.hDevice, &clear, 1, &area));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnBlt(dll_runos_test_addon_wddm_client.hDevice, &copy));
    /* Scale a two-colour source at a nonzero offset into a subrectangle.
     * The earlier 1:1 copy and all untouched pixels must survive. */
    clear.FillColor = 0x80224488;
    area.right = 11;
    area.bottom = 13;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnClear(dll_runos_test_addon_wddm_client.hDevice, &clear, 1, &area));
    SetRect(&copy.DstRect, 26, 4, 58, 28);
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnBlt(dll_runos_test_addon_wddm_client.hDevice, &copy));
    target.hRenderTarget = copy.hDstResource;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetRenderTarget(dll_runos_test_addon_wddm_client.hDevice, &target));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnCreateVertexShaderDecl(dll_runos_test_addon_wddm_client.hDevice, &layout, fields));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnCreateVertexShaderFunc(dll_runos_test_addon_wddm_client.hDevice, &vertex, dll_runos_test_addon_wddm_vs));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnCreatePixelShader(dll_runos_test_addon_wddm_client.hDevice, &pixel, dll_runos_test_addon_wddm_ps));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetVertexShaderDecl(dll_runos_test_addon_wddm_client.hDevice, layout.ShaderHandle));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetVertexShaderFunc(dll_runos_test_addon_wddm_client.hDevice, vertex.ShaderHandle));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetPixelShader(dll_runos_test_addon_wddm_client.hDevice, pixel.ShaderHandle));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetPixelShaderConst(dll_runos_test_addon_wddm_client.hDevice, &constants, tint));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetStreamSourceUm(dll_runos_test_addon_wddm_client.hDevice, &stream, vertices));
    SecureZeroMemory(&buffer, sizeof(buffer));
    coordinates.pSysMem = coords;
    buffer.Format = D3DDDIFMT_VERTEXDATA;
    buffer.Pool = D3DDDIPOOL_SYSTEMMEM;
    buffer.Flags.VertexBuffer = 1;
    buffer.SurfCount = 1;
    buffer.pSurfList = &coordinates;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnCreateResource(
        dll_runos_test_addon_wddm_client.hDevice, &buffer));
    uv.hVertexBuffer = buffer.hResource;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetStreamSource(
        dll_runos_test_addon_wddm_client.hDevice, &uv));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetTexture(dll_runos_test_addon_wddm_client.hDevice, 0, copy.hSrcResource));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnDrawPrimitive(dll_runos_test_addon_wddm_client.hDevice, &draw, NULL));
    /* Alpha 128/255 over a zero green channel yields 34 from 68.
     * Preserve destination alpha and all other colour channels. */
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetScissorRect(dll_runos_test_addon_wddm_client.hDevice, &clip));
    for (i = 0; i < sizeof(blend) / sizeof(*blend); ++i)
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetRenderState(dll_runos_test_addon_wddm_client.hDevice, &blend[i]));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetPixelShaderConst(dll_runos_test_addon_wddm_client.hDevice, &constants, white));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnDrawPrimitive(dll_runos_test_addon_wddm_client.hDevice, &draw, NULL));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_long_vertex(&extended));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetVertexShaderFunc(
        dll_runos_test_addon_wddm_client.hDevice, extended.ShaderHandle));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetVertexShaderConstB(
        dll_runos_test_addon_wddm_client.hDevice, &condition, &use_position));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnCreatePixelShader(
        dll_runos_test_addon_wddm_client.hDevice, &projection, projected));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetPixelShader(
        dll_runos_test_addon_wddm_client.hDevice, projection.ShaderHandle));
    /* Half-size viewport, with scissor in absolute surface coordinates. */
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetViewport(dll_runos_test_addon_wddm_client.hDevice, &viewport));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetZRange(dll_runos_test_addon_wddm_client.hDevice, &depth));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnSetScissorRect(dll_runos_test_addon_wddm_client.hDevice, &narrow));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnDrawPrimitive(dll_runos_test_addon_wddm_client.hDevice, &draw, NULL));
    {
        HANDLE device = dll_runos_test_addon_wddm_client.hDevice;
        const D3DDDI_DEVICEFUNCS *ops = &dll_runos_test_addon_wddm_ops;
        static const D3DDDIARG_VIEWPORTINFO region = {16, 12, 32, 16};
        static const D3DDDIARG_VIEWPORTINFO shifted = {20, 12, 32, 16};
        static const RECT edge = {24, 22, 26, 28};
        static const D3DDDIARG_VIEWPORTINFO upload = {20, 0, 32, 16};
        static const RECT bands[] = {{21, 10, 23, 16}, {23, 10, 25, 16}};
        static const D3DDDIARG_RENDERSTATE opaque[] = {
            {D3DDDIRS_ALPHABLENDENABLE, FALSE}, {D3DDDIRS_COLORWRITEENABLE, 15}
        };
        static const D3DDDIARG_TEXTURESTAGESTATE arguments[] = {
            {0, D3DDDITSS_COLORARG1, D3DTA_TEXTURE}, {0, D3DDDITSS_COLORARG2, D3DTA_DIFFUSE},
            {0, D3DDDITSS_ALPHAARG1, D3DTA_TEXTURE}, {0, D3DDDITSS_ALPHAARG2, D3DTA_CURRENT}
        };
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnCreateVertexShaderFunc(device, &colored, diffuse));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetVertexShaderFunc(device, colored.ShaderHandle));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetPixelShader(device, NULL));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetViewport(device, &region));
        for (i = 0; i < ARRAYSIZE(opaque); ++i)
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetRenderState(device, &opaque[i]));
        for (i = 0; i < ARRAYSIZE(arguments); ++i)
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetTextureStageState(device, &arguments[i]));
        for (i = 0; i < ARRAYSIZE(dll_runos_test_addon_wddm_stages); ++i) {
            D3DDDIARG_TEXTURESTAGESTATE color = {0, D3DDDITSS_COLOROP, dll_runos_test_addon_wddm_stages[i].color};
            D3DDDIARG_TEXTURESTAGESTATE alpha = {0, D3DDDITSS_ALPHAOP, dll_runos_test_addon_wddm_stages[i].alpha};
            LONG left = 16 + 2 * (LONG)i;
            RECT slice = {left, 22, left + 2, 28};
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetTextureStageState(device, &color));
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetTextureStageState(device, &alpha));
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetScissorRect(device, &slice));
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnDrawPrimitive(device, &draw, NULL));
        }
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_create(2, 16, FALSE, &second.hResource));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnColorFill(device, &second));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_long_pixel(&pair));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetPixelShader(device, pair.ShaderHandle));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetTexture(device, 15, second.hResource));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetViewport(device, &shifted));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetScissorRect(device, &edge));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnDrawPrimitive(device, &draw, NULL));
        /* No fence between draws. A second DISCARD must leave the first
         * draw's sampled pixels intact while replacing the bound texture. */
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_create(3, 32, TRUE, &dynamic_texture));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetPixelShader(device, pixel.ShaderHandle));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetTexture(device, 0, dynamic_texture));
        DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetViewport(device, &upload));
        for (i = 0; i < ARRAYSIZE(bands); ++i) {
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_discard(
                dynamic_texture, i ? 0xc0112233 : 0x80402010));
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnSetScissorRect(device, &bands[i]));
            DLL_RUNOS_TEST_ADDON_WDDM_STEP(ops->pfnDrawPrimitive(device, &draw, NULL));
        }
    }
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnCreateQuery(dll_runos_test_addon_wddm_client.hDevice, &event));
    issue.hQuery = event.hQuery;
    issue.Flags.End = 1;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnIssueQuery(dll_runos_test_addon_wddm_client.hDevice, &issue));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_verify(copy.hDstResource));
    blank.hAdapter = dll_runos_test_addon_wddm_adapter.hAdapter;
    blank.hDevice = dll_runos_test_addon_wddm_device.hDevice;
    blank.VidPnSourceId = dll_runos_test_addon_wddm_adapter.VidPnSourceId;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(D3DKMTWaitForVerticalBlankEvent(&blank));
    raster.hAdapter = blank.hAdapter;
    raster.VidPnSourceId = blank.VidPnSourceId;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(D3DKMTGetScanLine(&raster));
    if (!raster.InVerticalBlank && raster.ScanLine >= dll_runos_test_addon_wddm_current.Height) {
        result = E_FAIL;
        goto done;
    }
    query_data.hQuery = event.hQuery;
    query_data.pData = &completed;
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_vblanks(&blank, &sample));
    DLL_RUNOS_TEST_ADDON_WDDM_STEP(dll_runos_test_addon_wddm_ops.pfnGetQueryData(dll_runos_test_addon_wddm_client.hDevice, &query_data));
    if (!completed) { result = E_FAIL; goto done; }
    dll_runos_test_addon_wddm_times(&sample);
done:
    if (uv.hVertexBuffer) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDestroyResource(
        dll_runos_test_addon_wddm_client.hDevice, uv.hVertexBuffer));
    if (dynamic_texture) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDestroyResource(
        dll_runos_test_addon_wddm_client.hDevice, dynamic_texture));
    if (pair.ShaderHandle) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDeletePixelShader(
        dll_runos_test_addon_wddm_client.hDevice, pair.ShaderHandle));
    if (second.hResource) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDestroyResource(
        dll_runos_test_addon_wddm_client.hDevice, second.hResource));
    if (event.hQuery) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDestroyQuery(dll_runos_test_addon_wddm_client.hDevice, event.hQuery));
    if (colored.ShaderHandle) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDeleteVertexShaderFunc(
        dll_runos_test_addon_wddm_client.hDevice, colored.ShaderHandle));
    if (projection.ShaderHandle) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDeletePixelShader(
        dll_runos_test_addon_wddm_client.hDevice, projection.ShaderHandle));
    if (pixel.ShaderHandle) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDeletePixelShader(dll_runos_test_addon_wddm_client.hDevice, pixel.ShaderHandle));
    if (extended.ShaderHandle) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDeleteVertexShaderFunc(
        dll_runos_test_addon_wddm_client.hDevice, extended.ShaderHandle));
    if (vertex.ShaderHandle) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDeleteVertexShaderFunc(dll_runos_test_addon_wddm_client.hDevice, vertex.ShaderHandle));
    if (layout.ShaderHandle) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDeleteVertexShaderDecl(dll_runos_test_addon_wddm_client.hDevice, layout.ShaderHandle));
    if (copy.hDstResource) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDestroyResource(dll_runos_test_addon_wddm_client.hDevice, copy.hDstResource));
    if (copy.hSrcResource) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDestroyResource(dll_runos_test_addon_wddm_client.hDevice, copy.hSrcResource));
    if (dll_runos_test_addon_wddm_ops.pfnDestroyDevice) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(dll_runos_test_addon_wddm_ops.pfnDestroyDevice(dll_runos_test_addon_wddm_client.hDevice));
    if (api.pfnCloseAdapter) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(api.pfnCloseAdapter(open.hAdapter));
    dd.hDevice = dll_runos_test_addon_wddm_device.hDevice;
    if (dd.hDevice) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(D3DKMTDestroyDevice(&dd));
    close.hAdapter = dll_runos_test_addon_wddm_adapter.hAdapter;
    if (close.hAdapter) DLL_RUNOS_TEST_ADDON_WDDM_CLEAN(D3DKMTCloseAdapter(&close));
    ReleaseDC(NULL, dll_runos_test_addon_wddm_adapter.hDc);
    FreeLibrary(module);
    wsprintfA(text, "%s %08lx\n", stage, result);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    ExitProcess(result);
}
