/* x86 UMD ABI tests. No kernel device or display installation required. */
#include <windows.h>
#include <d3d9.h>
#include <d3dumddi.h>
#include "contract.h"
#include "program.h"

#define CHECK(expr) do { if (!(expr)) ExitProcess(__LINE__); } while (0)

static HRESULT APIENTRY query(HANDLE handle, const D3DDDICB_QUERYADAPTERINFO *args)
{
    app_runos_addon_wddm_info *info = args->pPrivateDriverData;
    CHECK(handle && args->PrivateDriverDataSize == sizeof(*info));
    info->version = APP_RUNOS_ADDON_WDDM_ABI;
    info->capacity = 16u << 20;
    return S_OK;
}

static BYTE buffer[4096];
static D3DDDI_ALLOCATIONLIST allocations[2];
static UINT submitted;

static HRESULT APIENTRY submit(HANDLE handle, D3DDDICB_RENDER *args)
{
    const app_runos_addon_wddm_command *cmd = (const app_runos_addon_wddm_command *)buffer;
    if (cmd->operation == APP_RUNOS_WDDM_MARKER) {
        CHECK(args->NumAllocations == 1 && allocations[0].hAllocation == 17);
        CHECK(args->CommandLength == sizeof(*cmd));
        return S_OK;
    }
    CHECK(handle && args->NumAllocations == 2 && cmd->operation == APP_RUNOS_WDDM_DRAW);
    CHECK(args->CommandLength == sizeof(*cmd) + APP_RUNOS_WDDM_DRAW_BYTES);
    CHECK(allocations[0].hAllocation == 18 && allocations[1].hAllocation == 19);
    args->pNewCommandBuffer = buffer;
    args->NewCommandBufferSize = sizeof(buffer);
    args->pNewAllocationList = allocations;
    args->NewAllocationListSize = 2;
    ++submitted;
    return S_OK;
}

static HRESULT APIENTRY create(HANDLE handle, D3DDDICB_CREATECONTEXT *args)
{
    CHECK(args->EngineAffinity == 1);
    args->hContext = handle;
    args->pCommandBuffer = buffer;
    args->CommandBufferSize = sizeof(buffer);
    args->pAllocationList = allocations;
    args->AllocationListSize = 2;
    return S_OK;
}

static HRESULT APIENTRY destroy(HANDLE handle, const D3DDDICB_DESTROYCONTEXT *args)
{
    CHECK(args->hContext == handle);
    return S_OK;
}

static UINT released;
static UINT view_id;

static HRESULT APIENTRY release_view(HANDLE handle, const D3DDDICB_DEALLOCATE *args)
{
    if (!args->hResource) {
        CHECK(args->NumAllocations == 1 && args->HandleList[0] == 17);
        return S_OK;
    }
    CHECK(handle && args->hResource == &view_id && !args->NumAllocations && !args->HandleList);
    ++released;
    return S_OK;
}

static HRESULT APIENTRY allocate_marker(HANDLE device, D3DDDICB_ALLOCATE *args)
{
    CHECK(device && !args->hResource && args->NumAllocations == 1);
    args->pAllocationInfo->hAllocation = 17;
    return S_OK;
}

static HRESULT APIENTRY busy(HANDLE handle, D3DDDICB_LOCK *args)
{
    CHECK(handle && args->hAllocation == 17 && args->Flags.ReadOnly && args->Flags.DonotWait);
    return D3DDDIERR_WASSTILLDRAWING;
}

static void pending_event(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    D3DDDIARG_CREATEQUERY unsupported = {D3DDDIQUERYTYPE_OCCLUSION};
    D3DDDIARG_CREATEQUERY event = {D3DDDIQUERYTYPE_EVENT};
    D3DDDIARG_ISSUEQUERY begin = {0};
    BOOL complete = FALSE;
    D3DDDIARG_GETQUERYDATA read = {0};
    CHECK(ops->pfnCreateQuery(device, &event) == S_OK);
    read.hQuery = begin.hQuery = event.hQuery;
    read.pData = &complete;
    begin.Flags.Begin = 1;
    CHECK(ops->pfnCreateQuery(device, &unsupported) == D3DERR_NOTAVAILABLE);
    CHECK(ops->pfnIssueQuery(device, &begin) == D3DERR_INVALIDCALL);
    begin.Flags.Begin = 0;
    begin.Flags.End = 1;
    CHECK(ops->pfnIssueQuery(device, &begin) == S_OK);
    CHECK(ops->pfnGetQueryData(device, &read) == S_FALSE && !complete);
    CHECK(ops->pfnDestroyQuery(device, event.hQuery) == S_OK);
}

static void shared_view(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    app_runos_addon_wddm_surface data = {64, 32, D3DDDIFMT_X8R8G8B8};
    D3DDDI_OPENALLOCATIONINFO info = {17, &data, sizeof(data)};
    D3DDDIARG_OPENRESOURCE args = {0};
    args.NumAllocations = 1;
    args.pOpenAllocationInfo = &info;
    args.hResource = &view_id;
    args.hKMResource = 2;
    --info.PrivateDriverDataSize;
    CHECK(ops->pfnOpenResource(device, &args) == D3DERR_NOTAVAILABLE);
    CHECK(args.hResource == &view_id && !released);
    ++info.PrivateDriverDataSize;
    CHECK(ops->pfnOpenResource(device, &args) == S_OK);
    CHECK(ops->pfnDestroyResource(device, args.hResource) == S_OK);
    CHECK(released == 1);
}

static void stream_offset(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    static const FLOAT points[3][4] = {{1, 2}, {3, 4}, {5, 6}};
    static BYTE packet[sizeof(app_runos_addon_wddm_command) + APP_RUNOS_WDDM_DRAW_BYTES];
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
    CHECK(ops->pfnCreateResource(device, &resource) == S_OK);
    source.hVertexBuffer = lock.hResource = unlock.hResource = resource.hResource;
    lock.Flags.RangeValid = 1;
    lock.Range.Offset = source.Offset;
    lock.Range.Size = sizeof(points) + 1;
    CHECK(ops->pfnLock(device, &lock) == D3DERR_INVALIDCALL);
    --lock.Range.Size;
    CHECK(ops->pfnLock(device, &lock) == S_OK);
    CopyMemory(lock.pSurfData, points, sizeof(points));
    CHECK(ops->pfnUnlock(device, &unlock) == S_OK);
    CHECK(ops->pfnSetStreamSourceUm(device, &user, points) == S_OK);
    CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    for (i = 0; i < sizeof(packet); ++i) packet[i] = buffer[i];
    CHECK(ops->pfnSetStreamSource(device, &source) == S_OK);
    CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == S_OK);
    for (i = 0; i < sizeof(packet); ++i) CHECK(packet[i] == buffer[i]);
    source.Offset = MAXDWORD;
    CHECK(ops->pfnSetStreamSource(device, &source) == D3DERR_INVALIDCALL);
    draw.VStart = 1;
    CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    CHECK(ops->pfnDestroyResource(device, resource.hResource) == S_OK);
    draw.VStart = 0;
    CHECK(ops->pfnDrawPrimitive(device, &draw, NULL) == D3DERR_INVALIDCALL);
    CHECK(submitted == 8);
}

static void triangles(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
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
    args.NumAllocations = 1;
    args.pOpenAllocationInfo = &info;
    args.hResource = &view_id;
    args.hKMResource = 3;
    CHECK(ops->pfnOpenResource(device, &args) == S_OK);
    target.hRenderTarget = args.hResource;
    CHECK(ops->pfnSetRenderTarget(device, &target) == S_OK);
    info.hAllocation = 19;
    args.hResource = &view_id;
    args.hKMResource = 4;
    CHECK(ops->pfnOpenResource(device, &args) == S_OK);
    CHECK(ops->pfnSetTexture(device, 0, args.hResource) == S_OK);
    CHECK(ops->pfnCreateVertexShaderDecl(device, &layout, fields) == S_OK);
    CHECK(ops->pfnSetVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    CHECK(ops->pfnSetStreamSourceUm(device, &stream, points) == S_OK);
    CHECK(ops->pfnSetIndicesUm(device, 2, indices) == S_OK);
    CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == S_OK && submitted == 2);
    draw.BaseVertexIndex = -2;
    CHECK(ops->pfnDrawIndexedPrimitive(device, &draw) == D3DERR_INVALIDCALL && submitted == 2);
    CHECK(ops->pfnDrawPrimitive(device, &list, NULL) == S_OK && submitted == 4);
    list.PrimitiveType = D3DPT_TRIANGLEFAN;
    CHECK(ops->pfnDrawPrimitive(device, &list, NULL) == S_OK && submitted == 6);
    stream_offset(device, ops);
    CHECK(ops->pfnDeleteVertexShaderDecl(device, layout.ShaderHandle) == S_OK);
    CHECK(ops->pfnDestroyResource(device, args.hResource) == S_OK);
    CHECK(ops->pfnDestroyResource(device, target.hRenderTarget) == S_OK);
}

static void local_constants(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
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
    CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == S_OK);
    CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    words[11] = 0x800f0000;
    CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == D3DERR_INVALIDCALL);
    words[11] = 0x800f0001;
    words[2] |= 32;
    CHECK(ops->pfnCreatePixelShader(device, &pixel, words) == D3DERR_INVALIDCALL);
}

static void shaders(HANDLE device, const D3DDDI_DEVICEFUNCS *ops)
{
    D3DDDIARG_CREATEVERTEXSHADERFUNC vertex = {sizeof(vs)};
    D3DDDIARG_CREATEPIXELSHADER pixel = {sizeof(ps)};
    CHECK(ops->pfnCreateVertexShaderFunc(device, &vertex, vs) == S_OK);
    CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == S_OK);
    CHECK(ops->pfnSetVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    CHECK(ops->pfnSetPixelShader(device, pixel.ShaderHandle) == S_OK);
    triangles(device, ops);
    CHECK(ops->pfnDeleteVertexShaderFunc(device, vertex.ShaderHandle) == S_OK);
    CHECK(ops->pfnDeletePixelShader(device, pixel.ShaderHandle) == S_OK);
    pixel.ShaderHandle = NULL;
    for (pixel.CodeSize = 0; pixel.CodeSize < sizeof(ps); ++pixel.CodeSize)
        CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    ps[16] |= 32;
    CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    ps[16] &= ~32u;
    ps[13] = 0x03000000u | D3DSIO_CALL;
    CHECK(ops->pfnCreatePixelShader(device, &pixel, ps) == D3DERR_INVALIDCALL);
    CHECK(!pixel.ShaderHandle);
}

static void adapter_formats(HANDLE handle, const D3DDDI_ADAPTERFUNCS *api)
{
    UINT count;
    FORMATOP formats[2];
    const UINT scanout = FORMATOP_DISPLAYMODE;
    const UINT texture = FORMATOP_TEXTURE | FORMATOP_OFFSCREEN_RENDERTARGET;
    D3DDDIARG_GETCAPS request = {D3DDDICAPS_GETFORMATCOUNT, NULL, &count, sizeof(count)};
    CHECK(api->pfnGetCaps(handle, &request) == S_OK && count == ARRAYSIZE(formats));
    request.Type = D3DDDICAPS_GETFORMATDATA;
    request.pData = formats;
    request.DataSize = sizeof(formats) - 1;
    CHECK(api->pfnGetCaps(handle, &request) == E_INVALIDARG);
    request.DataSize = sizeof(formats);
    CHECK(api->pfnGetCaps(handle, &request) == S_OK);
    CHECK(formats[0].Format == D3DDDIFMT_A8R8G8B8 && !(formats[0].Operations & scanout));
    CHECK(formats[1].Format == D3DDDIFMT_X8R8G8B8 && (formats[1].Operations & scanout) == scanout);
    CHECK(!((formats[0].Operations | formats[1].Operations) & FORMATOP_3DACCELERATION));
    CHECK((formats[0].Operations & formats[1].Operations & texture) == texture);
    request.Type = D3DDDICAPS_GETD3DQUERYCOUNT;
    request.pData = &count;
    request.DataSize = sizeof(count);
    CHECK(api->pfnGetCaps(handle, &request) == S_OK && count == 1);
    request.Type = D3DDDICAPS_GETD3DQUERYDATA;
    CHECK(api->pfnGetCaps(handle, &request) == S_OK && count == D3DDDIQUERYTYPE_EVENT);
}

void WINAPI run(void)
{
    static D3DDDI_ADAPTERCALLBACKS adapter;
    static D3DDDI_DEVICECALLBACKS callbacks;
    static D3DDDI_ADAPTERFUNCS api;
    static D3DDDI_DEVICEFUNCS ops;
    static D3DDDIARG_OPENADAPTER open;
    static D3DDDIARG_CREATEDEVICE client;
    static D3DCAPS9 caps;
    D3DDDIARG_GETCAPS request = {D3DDDICAPS_GETD3D9CAPS, NULL, &caps, sizeof(caps)};
    HMODULE module = LoadLibraryW(L"runumd.dll");
    PFND3DDDI_OPENADAPTER start;
    CHECK(module);
    start = (PFND3DDDI_OPENADAPTER)GetProcAddress(module, "OpenAdapter");
    CHECK(start);
    adapter.pfnQueryAdapterInfoCb = query;
    open.hAdapter = &adapter;
    open.pAdapterCallbacks = &adapter;
    open.pAdapterFuncs = &api;
    open.Interface = 7;
    CHECK(start(&open) == E_NOINTERFACE && open.hAdapter == &adapter);
    open.Interface = 9;
    CHECK(start(&open) == S_OK);
    adapter_formats(open.hAdapter, &api);
    CHECK(api.pfnGetCaps(open.hAdapter, &request) == D3DERR_NOTAVAILABLE);
    --request.DataSize;
    CHECK(api.pfnGetCaps(open.hAdapter, &request) == E_INVALIDARG);
    callbacks.pfnAllocateCb = allocate_marker;
    callbacks.pfnLockCb = busy;
    callbacks.pfnRenderCb = submit;
    callbacks.pfnDeallocateCb = release_view;
    callbacks.pfnCreateContextCb = create;
    callbacks.pfnDestroyContextCb = destroy;
    client.hDevice = &client;
    client.pCallbacks = &callbacks;
    client.pDeviceFuncs = &ops;
    CHECK(api.pfnCreateDevice(open.hAdapter, &client) == S_OK);
    {
        D3DDDIARG_RENDERSTATE state = {D3DDDIRS_SRCBLEND, D3DBLEND_SRCALPHA};
        D3DDDIARG_TEXTURESTAGESTATE sampler = {0, D3DDDITSS_MINFILTER, D3DTEXF_LINEAR};
        D3DDDIARG_VIEWPORTINFO empty = {0};
        D3DDDIARG_ZRANGE reversed = {1, 0};
        RECT invalid = {5, 0, 4, 1};
        CHECK(ops.pfnSetRenderState(client.hDevice, &state) == S_OK);
        state.Value = D3DBLEND_BLENDFACTOR;
        CHECK(ops.pfnSetRenderState(client.hDevice, &state) == D3DERR_INVALIDCALL);
        CHECK(ops.pfnSetViewport(client.hDevice, &empty) == D3DERR_INVALIDCALL);
        CHECK(ops.pfnSetZRange(client.hDevice, &reversed) == D3DERR_INVALIDCALL);
        CHECK(ops.pfnSetScissorRect(client.hDevice, &invalid) == D3DERR_INVALIDCALL);
        CHECK(ops.pfnSetTextureStageState(client.hDevice, &sampler) == S_OK);
        sampler.Value = D3DTEXF_ANISOTROPIC;
        CHECK(ops.pfnSetTextureStageState(client.hDevice, &sampler) == D3DERR_INVALIDCALL);
    }
    shared_view(client.hDevice, &ops);
    local_constants(client.hDevice, &ops);
    shaders(client.hDevice, &ops);
    pending_event(client.hDevice, &ops);
    CHECK(ops.pfnDestroyDevice(client.hDevice) == S_OK);
    CHECK(api.pfnCloseAdapter(open.hAdapter) == S_OK);
    CHECK(FreeLibrary(module));
    ExitProcess(0);
}
