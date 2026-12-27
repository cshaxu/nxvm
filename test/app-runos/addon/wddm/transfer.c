/* Guest-only DDI integration. Supply the runtime callbacks via real
 * Windows kernel thunks. This checks transport, not Direct3D caps. */
#include <windows.h>
#include <d3d9.h>
#include <d3dumddi.h>
#include <d3dkmthk.h>
#include "program.h"


static D3DKMT_OPENADAPTERFROMHDC adapter;
static D3DKMT_CREATEDEVICE device;
static D3DDDI_DEVICEFUNCS ops;
static D3DDDIARG_CREATEDEVICE client;
static D3DKMT_HANDLE surfaces[2];

static HRESULT APIENTRY query(HANDLE handle, const D3DDDICB_QUERYADAPTERINFO *args)
{
    D3DKMT_QUERYADAPTERINFO request = {adapter.hAdapter, KMTQAITYPE_UMDRIVERPRIVATE,
        args->pPrivateDriverData, args->PrivateDriverDataSize};
    (void)handle;
    return D3DKMTQueryAdapterInfo(&request);
}

static HRESULT APIENTRY create_context(HANDLE handle, D3DDDICB_CREATECONTEXT *args)
{
    D3DKMT_CREATECONTEXT context = {0};
    NTSTATUS status;
    (void)handle;
    context.hDevice = device.hDevice;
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

static HRESULT APIENTRY destroy_context(HANDLE handle, const D3DDDICB_DESTROYCONTEXT *args)
{
    D3DKMT_DESTROYCONTEXT request = {(D3DKMT_HANDLE)args->hContext};
    (void)handle;
    return D3DKMTDestroyContext(&request);
}

static HRESULT APIENTRY allocate(HANDLE handle, D3DDDICB_ALLOCATE *args)
{
    D3DKMT_CREATEALLOCATION request = {0};
    NTSTATUS status;
    (void)handle;
    request.hDevice = device.hDevice;
    request.NumAllocations = args->NumAllocations;
    request.pAllocationInfo = args->pAllocationInfo;
    status = D3DKMTCreateAllocation(&request);
    if (status >= 0 && args->hResource) *(D3DKMT_HANDLE *)args->hResource = args->pAllocationInfo->hAllocation;
    return status;
}

static HRESULT APIENTRY deallocate(HANDLE handle, const D3DDDICB_DEALLOCATE *args)
{
    D3DKMT_DESTROYALLOCATION request = {0};
    (void)handle;
    request.hDevice = device.hDevice;
    request.AllocationCount = 1;
    request.phAllocationList = args->hResource ? args->hResource : args->HandleList;
    return D3DKMTDestroyAllocation(&request);
}

static HRESULT APIENTRY render(HANDLE handle, D3DDDICB_RENDER *args)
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

static HRESULT APIENTRY map(HANDLE handle, D3DDDICB_LOCK *args)
{
    D3DKMT_LOCK lock = {0};
    NTSTATUS status;
    (void)handle;
    lock.hDevice = device.hDevice;
    lock.hAllocation = args->hAllocation;
    lock.Flags = args->Flags;
    status = D3DKMTLock(&lock);
    args->pData = lock.pData;
    return status;
}

static HRESULT APIENTRY unmap(HANDLE handle, const D3DDDICB_UNLOCK *args)
{
    D3DKMT_UNLOCK request = {device.hDevice, args->NumAllocations, args->phAllocations};
    (void)handle;
    return D3DKMTUnlock(&request);
}

static HRESULT create(UINT index, UINT width, HANDLE *value)
{
    D3DDDI_SURFACEINFO data = {width, 32, 1};
    D3DDDIARG_CREATERESOURCE args = {0};
    HRESULT hr;
    args.Format = D3DDDIFMT_A8R8G8B8;
    args.Pool = D3DDDIPOOL_VIDEOMEMORY;
    args.Flags.RenderTarget = 1;
    args.pSurfList = &data;
    args.SurfCount = 1;
    args.hResource = surfaces + index;
    hr = ops.pfnCreateResource(client.hDevice, &args);
    if (SUCCEEDED(hr)) *value = args.hResource;
    return hr;
}

static HRESULT verify(HANDLE surface)
{
    static D3DDDIARG_LOCK lock;
    D3DDDIARG_UNLOCK unlock = {surface};
    UINT x, y, errors = 0;
    HRESULT hr;
    lock.hResource = surface;
    lock.Flags.ReadOnly = 1;
    hr = ops.pfnLock(client.hDevice, &lock);
    if (FAILED(hr)) return hr;
    for (y = 0; y < 32; ++y) {
        const UINT *row = (const UINT *)((BYTE *)lock.pSurfData + lock.Pitch * y);
        for (x = 0; x < 64; ++x) {
            UINT expected = 0xffaa2200;
            if (x >= 5 && x < 21 && y >= 8 && y < 20) expected = 0xff0099aa;
            if (x >= 26 && x < 58 && y >= 4 && y < 28)
                expected = x < 42 && y < 16 ? 0x80224488 : 0xff0099aa;
            if (x < 16 && y >= 20)
                expected = x < 8 && y < 26 ? 0x80220088 : 0xff0000aa;
            if (x >= 4 && x < 10 && y >= 22 && y < 28)
                expected |= x < 8 && y < 26 ? 0x00002200 : 0x00009900;
            if (x >= 1 && x < 5 && y >= 13 && y < 19)
                expected = y < 16 ? 0xffaa3300 : 0xffaa9900;
            errors += row[x] != expected;
        }
    }
    hr = ops.pfnUnlock(client.hDevice, &unlock);
    return FAILED(hr) ? hr : errors;
}

#define STEP(call) do { stage = #call; result = (call); if (result != 0) goto done; } while (0)

#define CLEAN(call) do { HRESULT status = (call); if (!result && status) { stage = #call; result = status; } } while (0)

void WINAPI run(void)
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
    static const FLOAT vertices[][4] = {
        {-1.015625f, -0.21875f, 3.f/32, 7.f/32}, {-0.515625f, -0.21875f, 19.f/32, 7.f/32},
        {-1.015625f, -0.96875f, 3.f/32, 19.f/32}, {-0.515625f, -0.96875f, 19.f/32, 19.f/32}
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
        {0, 8, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0}
    };
    D3DDDIARG_CREATEVERTEXSHADERDECL layout = {2};
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(vs)};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(ps)};
    D3DDDIARG_SETPIXELSHADERCONST constants = {0, 1};
    D3DDDIARG_SETSTREAMSOURCEUM stream = {0, sizeof(vertices[0])};
    D3DDDIARG_DRAWPRIMITIVE draw = {D3DPT_TRIANGLESTRIP, 0, 2};
    D3DKMT_WAITFORVERTICALBLANKEVENT blank;
    DWORD written, start_ms;
    HRESULT result;
    const char *stage;
    HMODULE module = LoadLibraryW(L"runumd.dll");
    PFND3DDDI_OPENADAPTER start = (PFND3DDDI_OPENADAPTER)GetProcAddress(module, "OpenAdapter");
    if (!start) ExitProcess(GetLastError());
    adapter.hDc = GetDC(NULL);
    STEP(D3DKMTOpenAdapterFromHdc(&adapter));
    device.hAdapter = adapter.hAdapter;
    STEP(D3DKMTCreateDevice(&device));
    callbacks.pfnQueryAdapterInfoCb = query;
    open.hAdapter = &adapter;
    open.pAdapterCallbacks = &callbacks;
    open.pAdapterFuncs = &api;
    open.Interface = 9;
    STEP(start(&open));
    calls.pfnCreateContextCb = create_context;
    calls.pfnDestroyContextCb = destroy_context;
    calls.pfnAllocateCb = allocate;
    calls.pfnDeallocateCb = deallocate;
    calls.pfnRenderCb = render;
    calls.pfnLockCb = map;
    calls.pfnUnlockCb = unmap;
    client.hDevice = &device;
    client.pCallbacks = &calls;
    client.pDeviceFuncs = &ops;
    STEP(api.pfnCreateDevice(open.hAdapter, &client));
    STEP(create(0, 32, &copy.hSrcResource));
    STEP(create(1, 64, &copy.hDstResource));
    fill.hResource = copy.hDstResource;
    target.hRenderTarget = copy.hSrcResource;
    STEP(ops.pfnColorFill(client.hDevice, &fill));
    STEP(ops.pfnSetRenderTarget(client.hDevice, &target));
    STEP(ops.pfnClear(client.hDevice, &clear, 1, &area));
    STEP(ops.pfnBlt(client.hDevice, &copy));
    /* Scale a two-colour source at a nonzero offset into a subrectangle.
     * The earlier 1:1 copy and all untouched pixels must survive. */
    clear.FillColor = 0x80224488;
    area.right = 11;
    area.bottom = 13;
    STEP(ops.pfnClear(client.hDevice, &clear, 1, &area));
    SetRect(&copy.DstRect, 26, 4, 58, 28);
    STEP(ops.pfnBlt(client.hDevice, &copy));
    target.hRenderTarget = copy.hDstResource;
    STEP(ops.pfnSetRenderTarget(client.hDevice, &target));
    STEP(ops.pfnCreateVertexShaderDecl(client.hDevice, &layout, fields));
    STEP(ops.pfnCreateVertexShaderFunc(client.hDevice, &vertex, vs));
    STEP(ops.pfnCreatePixelShader(client.hDevice, &pixel, ps));
    STEP(ops.pfnSetVertexShaderDecl(client.hDevice, layout.ShaderHandle));
    STEP(ops.pfnSetVertexShaderFunc(client.hDevice, vertex.ShaderHandle));
    STEP(ops.pfnSetPixelShader(client.hDevice, pixel.ShaderHandle));
    STEP(ops.pfnSetPixelShaderConst(client.hDevice, &constants, tint));
    STEP(ops.pfnSetStreamSourceUm(client.hDevice, &stream, vertices));
    STEP(ops.pfnSetTexture(client.hDevice, 0, copy.hSrcResource));
    STEP(ops.pfnDrawPrimitive(client.hDevice, &draw, NULL));
    /* Alpha 128/255 over a zero green channel yields 34 from 68.
     * Preserve destination alpha and all other colour channels. */
    STEP(ops.pfnSetScissorRect(client.hDevice, &clip));
    for (i = 0; i < sizeof(blend) / sizeof(*blend); ++i)
        STEP(ops.pfnSetRenderState(client.hDevice, &blend[i]));
    STEP(ops.pfnSetPixelShaderConst(client.hDevice, &constants, white));
    STEP(ops.pfnDrawPrimitive(client.hDevice, &draw, NULL));
    /* Half-size viewport, with scissor in absolute surface coordinates. */
    STEP(ops.pfnSetViewport(client.hDevice, &viewport));
    STEP(ops.pfnSetZRange(client.hDevice, &depth));
    STEP(ops.pfnSetScissorRect(client.hDevice, &narrow));
    STEP(ops.pfnDrawPrimitive(client.hDevice, &draw, NULL));
    STEP(ops.pfnCreateQuery(client.hDevice, &event));
    issue.hQuery = event.hQuery;
    issue.Flags.End = 1;
    STEP(ops.pfnIssueQuery(client.hDevice, &issue));
    STEP(verify(copy.hDstResource));
    blank.hAdapter = adapter.hAdapter;
    blank.hDevice = device.hDevice;
    blank.VidPnSourceId = adapter.VidPnSourceId;
    STEP(D3DKMTWaitForVerticalBlankEvent(&blank));
    query_data.hQuery = event.hQuery;
    query_data.pData = &completed;
    start_ms = GetTickCount();
    for (i = 0; i < 30; ++i)
        STEP(D3DKMTWaitForVerticalBlankEvent(&blank));
    STEP(ops.pfnGetQueryData(client.hDevice, &query_data));
    if (!completed) { result = E_FAIL; goto done; }
    wsprintfA(text, "30 vblanks %lu ms\n", GetTickCount() - start_ms);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
done:
    if (event.hQuery) CLEAN(ops.pfnDestroyQuery(client.hDevice, event.hQuery));
    if (pixel.ShaderHandle) CLEAN(ops.pfnDeletePixelShader(client.hDevice, pixel.ShaderHandle));
    if (vertex.ShaderHandle) CLEAN(ops.pfnDeleteVertexShaderFunc(client.hDevice, vertex.ShaderHandle));
    if (layout.ShaderHandle) CLEAN(ops.pfnDeleteVertexShaderDecl(client.hDevice, layout.ShaderHandle));
    if (copy.hDstResource) CLEAN(ops.pfnDestroyResource(client.hDevice, copy.hDstResource));
    if (copy.hSrcResource) CLEAN(ops.pfnDestroyResource(client.hDevice, copy.hSrcResource));
    if (ops.pfnDestroyDevice) CLEAN(ops.pfnDestroyDevice(client.hDevice));
    if (api.pfnCloseAdapter) CLEAN(api.pfnCloseAdapter(open.hAdapter));
    dd.hDevice = device.hDevice;
    if (dd.hDevice) CLEAN(D3DKMTDestroyDevice(&dd));
    close.hAdapter = adapter.hAdapter;
    if (close.hAdapter) CLEAN(D3DKMTCloseAdapter(&close));
    ReleaseDC(NULL, adapter.hDc);
    FreeLibrary(module);
    wsprintfA(text, "%s %08lx\n", stage, result);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &written, NULL);
    ExitProcess(result);
}
