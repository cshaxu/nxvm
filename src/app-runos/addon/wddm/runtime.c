#include <windows.h>
#include <d3d9.h>
#include <d3dumddi.h>
#include "contract.h"

/* MSVC floating-point linkage marker for a CRT-free x86 DLL. */
int _fltused = 0x9875;

void __cdecl __security_init_cookie(void);

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    UNREFERENCED_PARAMETER(instance);
    UNREFERENCED_PARAMETER(reserved);
    if (reason == DLL_PROCESS_ATTACH) __security_init_cookie();
    return TRUE;
}

typedef struct app_runos_addon_wddm_runtime {
    HANDLE runtime;
    D3DDDI_ADAPTERCALLBACKS callbacks;
    app_runos_addon_wddm_info info;
} app_runos_addon_wddm_runtime;

static HRESULT APIENTRY app_runos_addon_wddm_caps(HANDLE adapter, const D3DDDIARG_GETCAPS *query)
{
    /* The bounded strip path is not yet a full shader model. */
    FORMATOP *format = query->pData;
    UNREFERENCED_PARAMETER(adapter);
    switch (query->Type) {
    case D3DDDICAPS_GETD3D9CAPS: {
        D3DCAPS9 *caps = query->pData;
        if (query->DataSize != sizeof(*caps)) return E_INVALIDARG;
        /* Until the runtime contract is complete, expose no HAL. */
        return D3DERR_NOTAVAILABLE;
    }
    case D3DDDICAPS_GETD3DQUERYCOUNT:
    case D3DDDICAPS_GETD3DQUERYDATA:
        if (query->DataSize != sizeof(UINT)) return E_INVALIDARG;
        *(UINT *)query->pData = query->Type == D3DDDICAPS_GETD3DQUERYCOUNT ? 1 : D3DDDIQUERYTYPE_EVENT;
        return S_OK;
    case D3DDDICAPS_GETGAMMARAMPCAPS:
    case D3DDDICAPS_GETFORMATCOUNT:
        if (query->DataSize != sizeof(UINT)) return E_INVALIDARG;
        *(UINT *)query->pData = query->Type == D3DDDICAPS_GETFORMATCOUNT ? 2 : 0;
        return S_OK;
    case D3DDDICAPS_GETFORMATDATA:
        if (query->DataSize != 2 * sizeof(*format)) return E_INVALIDARG;
        ZeroMemory(format, query->DataSize);
        format[0].Format = D3DDDIFMT_A8R8G8B8;
        format[1].Format = D3DDDIFMT_X8R8G8B8;
        format[0].Operations = format[1].Operations = FORMATOP_OFFSCREENPLAIN |
            FORMATOP_TEXTURE | FORMATOP_OFFSCREEN_RENDERTARGET | FORMATOP_MEMBEROFGROUP_ARGB;
        /* Only XRGB is a scanout mode. */
        format[0].Operations |= FORMATOP_SAME_FORMAT_UP_TO_ALPHA_RENDERTARGET;
        format[1].Operations |= FORMATOP_SAME_FORMAT_RENDERTARGET |
            FORMATOP_DISPLAYMODE;
        return S_OK;
    default:
        return E_NOTIMPL;
    }
}

#include "shader.h"
#include "resource.h"
#include "state.h"
#include "primitive.h"
#include "draw.h"
#include "event.h"

static HRESULT APIENTRY app_runos_addon_wddm_destroy_client(HANDLE handle)
{
    app_runos_addon_wddm_client *device = handle;
    D3DDDICB_DESTROYCONTEXT args = {device->context.hContext};
    HRESULT hr = device->callbacks->pfnDestroyContextCb(device->runtime, &args);
    if (SUCCEEDED(hr)) HeapFree(GetProcessHeap(), 0, device);
    return hr;
}

static HRESULT APIENTRY app_runos_addon_wddm_device(HANDLE adapter, D3DDDIARG_CREATEDEVICE *args)
{
    D3DDDI_DEVICEFUNCS *ops = args->pDeviceFuncs;
    app_runos_addon_wddm_client *device;
    HRESULT hr;
    UNREFERENCED_PARAMETER(adapter);
    device = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*device));
    if (!device) return E_OUTOFMEMORY;
    device->state.depth.MaxZ = 1;
    device->state.source = D3DBLEND_ONE;
    device->state.destination = D3DBLEND_ZERO;
    device->state.operation = D3DBLENDOP_ADD;
    device->state.write_mask = 15;
    device->state.cull = D3DCULL_CCW;
    device->state.address_u = device->state.address_v = D3DTADDRESS_WRAP;
    device->state.min_filter = device->state.mag_filter = D3DTEXF_POINT;
    device->runtime = args->hDevice;
    device->callbacks = args->pCallbacks;
    device->context.EngineAffinity = 1;
    hr = device->callbacks->pfnCreateContextCb(device->runtime, &device->context);
    if (FAILED(hr)) {
        HeapFree(GetProcessHeap(), 0, device);
        return hr;
    }
    args->hDevice = device;
    ops->pfnSetRenderState = app_runos_addon_wddm_render_state;
    ops->pfnSetTextureStageState = app_runos_addon_wddm_sampler;
    ops->pfnSetViewport = app_runos_addon_wddm_viewport;
    ops->pfnSetZRange = app_runos_addon_wddm_depth_range;
    ops->pfnSetDepthStencil = app_runos_addon_wddm_depth;
    ops->pfnSetScissorRect = app_runos_addon_wddm_scissor;
    ops->pfnSetPixelShader = app_runos_addon_wddm_bind_pixel;
    ops->pfnSetVertexShaderFunc = app_runos_addon_wddm_bind_vertex;
    ops->pfnSetTexture = app_runos_addon_wddm_set_texture;
    ops->pfnSetStreamSourceUm = app_runos_addon_wddm_set_stream;
    ops->pfnSetStreamSource = app_runos_addon_wddm_set_buffer;
    ops->pfnCreateVertexShaderDecl = app_runos_addon_wddm_layout;
    ops->pfnSetVertexShaderDecl = app_runos_addon_wddm_bind_layout;
    ops->pfnDeleteVertexShaderDecl = app_runos_addon_wddm_delete_shader;
    ops->pfnSetVertexShaderConst = app_runos_addon_wddm_vs_const;
    ops->pfnSetPixelShaderConst = app_runos_addon_wddm_ps_const;
    ops->pfnSetIndicesUm = app_runos_addon_wddm_indices;
    ops->pfnDrawIndexedPrimitive = app_runos_addon_wddm_indexed;
    ops->pfnDrawPrimitive = app_runos_addon_wddm_draw;
    ops->pfnCreateVertexShaderFunc = app_runos_addon_wddm_vertex;
    ops->pfnCreatePixelShader = app_runos_addon_wddm_pixel;
    ops->pfnDeleteVertexShaderFunc = app_runos_addon_wddm_delete_shader;
    ops->pfnDeletePixelShader = app_runos_addon_wddm_delete_shader;
    ops->pfnOpenResource = app_runos_addon_wddm_open_resource;
    ops->pfnCreateResource = app_runos_addon_wddm_create_resource;
    ops->pfnDestroyResource = app_runos_addon_wddm_destroy_resource;
    ops->pfnLock = app_runos_addon_wddm_lock;
    ops->pfnUnlock = app_runos_addon_wddm_unlock;
    ops->pfnColorFill = app_runos_addon_wddm_fill;
    ops->pfnPresent = app_runos_addon_wddm_present_surface;
    ops->pfnCreateQuery = app_runos_addon_wddm_create_event;
    ops->pfnIssueQuery = app_runos_addon_wddm_issue_event;
    ops->pfnGetQueryData = app_runos_addon_wddm_event_data;
    ops->pfnDestroyQuery = app_runos_addon_wddm_destroy_resource;
    ops->pfnFlush = app_runos_addon_wddm_flush;
    ops->pfnBlt = app_runos_addon_wddm_blt;
    ops->pfnSetRenderTarget = app_runos_addon_wddm_target;
    ops->pfnClear = app_runos_addon_wddm_clear;
    ops->pfnDestroyDevice = app_runos_addon_wddm_destroy_client;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_close(HANDLE handle)
{
    HeapFree(GetProcessHeap(), 0, handle);
    return S_OK;
}

HRESULT APIENTRY OpenAdapter(D3DDDIARG_OPENADAPTER *open)
{
    app_runos_addon_wddm_runtime *adapter;
    app_runos_addon_wddm_info info = {0};
    D3DDDICB_QUERYADAPTERINFO query = { &info, sizeof(info) };
    HRESULT status;
    /* Only the D3D9 callback layout is implemented. */
    if (open->Interface != 9) return E_NOINTERFACE;
    status = open->pAdapterCallbacks->pfnQueryAdapterInfoCb(open->hAdapter, &query);
    if (FAILED(status)) return status;
    if (info.version != APP_RUNOS_ADDON_WDDM_ABI) return E_NOINTERFACE;
    adapter = HeapAlloc(GetProcessHeap(), 0, sizeof(*adapter));
    if (!adapter) return E_OUTOFMEMORY;
    adapter->runtime = open->hAdapter;
    adapter->callbacks = *open->pAdapterCallbacks;
    adapter->info = info;
    open->hAdapter = adapter;
    open->DriverVersion = D3D_UMD_INTERFACE_VERSION;
    open->pAdapterFuncs->pfnGetCaps = app_runos_addon_wddm_caps;
    open->pAdapterFuncs->pfnCreateDevice = app_runos_addon_wddm_device;
    open->pAdapterFuncs->pfnCloseAdapter = app_runos_addon_wddm_close;
    return S_OK;
}
