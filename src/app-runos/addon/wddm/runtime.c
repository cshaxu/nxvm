#include <windows.h>
#include <d3d9.h>
#include <d3dumddi.h>
#include "contract.h"
#include "shader.h"

enum { APP_RUNOS_ADDON_WDDM_STREAMS = 16, APP_RUNOS_ADDON_WDDM_STAGES = 8, APP_RUNOS_ADDON_WDDM_MAX_STRIDE = 0xffff };

/* WDK d3dhal.h D3DPMISCCAPS_FOGINFVF, absent from d3d9caps.h. */
#define APP_RUNOS_ADDON_WDDM_FOG_IN_FVF 0x00002000u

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

static HRESULT app_runos_addon_wddm_reply(const D3DDDIARG_GETCAPS *query,
    const VOID *data, UINT size)
{
    if (query->DataSize != size) return E_INVALIDARG;
    __movsb((BYTE *)query->pData, (const BYTE *)data, size);
    return S_OK;
}

/* SM2 path with one color target and optional depth/stencil. */
static HRESULT app_runos_addon_wddm_hardware(const D3DDDIARG_GETCAPS *query, BYTE abi)
{
    D3DCAPS9 *caps = query->pData;
    if (query->DataSize != sizeof(*caps)) return E_INVALIDARG;
    SecureZeroMemory(caps, sizeof(*caps));
    if (abi >= APP_RUNOS_ADDON_WDDM_RASTER_ABI) caps->Caps = D3DCAPS_READ_SCANLINE;
    caps->Caps2 = D3DCAPS2_CANSHARERESOURCE | D3DCAPS2_DYNAMICTEXTURES;
    if (abi >= APP_RUNOS_ADDON_WDDM_GAMMA_ABI) caps->Caps2 |= D3DCAPS2_FULLSCREENGAMMA;
    if (abi >= APP_RUNOS_ADDON_WDDM_OUTPUT_ABI) caps->Caps2 |= D3DCAPS2_CANAUTOGENMIPMAP;
    caps->PresentationIntervals = D3DPRESENT_INTERVAL_IMMEDIATE | D3DPRESENT_INTERVAL_ONE;
    caps->DeviceType = D3DDEVTYPE_HAL;
    caps->DevCaps = D3DDEVCAPS_HWRASTERIZATION | D3DDEVCAPS_TEXTUREVIDEOMEMORY;
    caps->DevCaps |= D3DDEVCAPS_DRAWPRIMITIVES2 | D3DDEVCAPS_DRAWPRIMITIVES2EX |
        D3DDEVCAPS_HWTRANSFORMANDLIGHT;
    /* TEXCOORD0 through TEXCOORD7 share one interleaved stream. */
    caps->FVFCaps = 8;
    caps->DeclTypes = D3DDTCAPS_UBYTE4 | D3DDTCAPS_UBYTE4N | D3DDTCAPS_SHORT2N | D3DDTCAPS_SHORT4N;
    caps->DevCaps2 = D3DDEVCAPS2_CAN_STRETCHRECT_FROM_TEXTURES | D3DDEVCAPS2_STREAMOFFSET;
    caps->StretchRectFilterCaps = D3DPTFILTERCAPS_MINFPOINT | D3DPTFILTERCAPS_MAGFPOINT;
    caps->TextureFilterCaps = caps->StretchRectFilterCaps |
        D3DPTFILTERCAPS_MINFLINEAR | D3DPTFILTERCAPS_MAGFLINEAR;
    if (abi >= APP_RUNOS_ADDON_WDDM_LINEAR_ABI) caps->StretchRectFilterCaps = caps->TextureFilterCaps;
    caps->TextureAddressCaps = D3DPTADDRESSCAPS_CLAMP | D3DPTADDRESSCAPS_WRAP |
        D3DPTADDRESSCAPS_MIRROR | D3DPTADDRESSCAPS_INDEPENDENTUV;
    caps->RasterCaps = D3DPRASTERCAPS_SCISSORTEST | D3DPRASTERCAPS_ZTEST;
    if (abi >= APP_RUNOS_ADDON_WDDM_BIAS_ABI)
        caps->RasterCaps |= D3DPRASTERCAPS_DEPTHBIAS | D3DPRASTERCAPS_SLOPESCALEDEPTHBIAS;
    caps->ZCmpCaps = D3DPCMPCAPS_NEVER | D3DPCMPCAPS_LESS | D3DPCMPCAPS_EQUAL |
        D3DPCMPCAPS_LESSEQUAL | D3DPCMPCAPS_GREATER | D3DPCMPCAPS_NOTEQUAL |
        D3DPCMPCAPS_GREATEREQUAL | D3DPCMPCAPS_ALWAYS;
    if (abi >= APP_RUNOS_ADDON_WDDM_STENCIL_ABI)
        caps->StencilCaps = D3DSTENCILCAPS_KEEP | D3DSTENCILCAPS_ZERO | D3DSTENCILCAPS_REPLACE |
            D3DSTENCILCAPS_INCRSAT | D3DSTENCILCAPS_DECRSAT | D3DSTENCILCAPS_INVERT |
            D3DSTENCILCAPS_INCR | D3DSTENCILCAPS_DECR | D3DSTENCILCAPS_TWOSIDED;
    caps->SrcBlendCaps = D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE |
        D3DPBLENDCAPS_SRCCOLOR | D3DPBLENDCAPS_INVSRCCOLOR |
        D3DPBLENDCAPS_SRCALPHA | D3DPBLENDCAPS_INVSRCALPHA |
        D3DPBLENDCAPS_DESTALPHA | D3DPBLENDCAPS_INVDESTALPHA |
        D3DPBLENDCAPS_DESTCOLOR | D3DPBLENDCAPS_INVDESTCOLOR;
    if (abi >= APP_RUNOS_ADDON_WDDM_FACTOR_ABI) caps->SrcBlendCaps |= D3DPBLENDCAPS_BLENDFACTOR;
    caps->DestBlendCaps = caps->SrcBlendCaps;
    caps->ShadeCaps = D3DPSHADECAPS_COLORGOURAUDRGB | D3DPSHADECAPS_ALPHAGOURAUDBLEND |
        D3DPSHADECAPS_SPECULARGOURAUDRGB | D3DPSHADECAPS_FOGGOURAUD;
    caps->VertexShaderVersion = D3DVS_VERSION(2, 0);
    caps->VS20Caps.NumTemps = D3DVS20_MIN_NUMTEMPS;
    caps->VS20Caps.StaticFlowControlDepth = 1;
    caps->MaxVShaderInstructionsExecuted = APP_RUNOS_BOARD_VERTEX_BUDGET;
    caps->PixelShaderVersion = D3DPS_VERSION(2, 0);
    caps->PS20Caps.NumTemps = D3DPS20_MIN_NUMTEMPS;
    caps->PS20Caps.NumInstructionSlots = APP_RUNOS_BOARD_PIXEL_OPS;
    caps->MaxPShaderInstructionsExecuted = APP_RUNOS_BOARD_PIXEL_OPS;
    caps->MaxPointSize = 1.0f;
    caps->MaxPrimitiveCount = 65535;
    caps->MaxVertexIndex = MAXDWORD;
    caps->MaxVertexShaderConst = APP_RUNOS_ADDON_WDDM_VS_CONSTANTS;
    caps->MaxTextureAspectRatio = 2048;
    caps->MaxTextureRepeat = 2048;
    caps->TextureCaps = D3DPTEXTURECAPS_ALPHA | D3DPTEXTURECAPS_PERSPECTIVE;
    caps->MaxAnisotropy = 1;
    if (abi >= APP_RUNOS_ADDON_WDDM_MIP_ABI) {
        caps->TextureCaps |= D3DPTEXTURECAPS_MIPMAP;
        caps->TextureFilterCaps |= D3DPTFILTERCAPS_MIPFPOINT | D3DPTFILTERCAPS_MIPFLINEAR |
            D3DPTFILTERCAPS_MINFANISOTROPIC | D3DPTFILTERCAPS_MAGFANISOTROPIC;
        caps->RasterCaps |= D3DPRASTERCAPS_ANISOTROPY;
        caps->MaxAnisotropy = 2;
    }
    if (abi >= APP_RUNOS_ADDON_WDDM_CUBE_ABI) {
        caps->TextureCaps |= D3DPTEXTURECAPS_CUBEMAP | D3DPTEXTURECAPS_MIPCUBEMAP;
        caps->CubeTextureFilterCaps = caps->TextureFilterCaps;
    }
    if (abi >= APP_RUNOS_ADDON_WDDM_VOLUME_ABI) {
        caps->TextureCaps |= D3DPTEXTURECAPS_VOLUMEMAP | D3DPTEXTURECAPS_MIPVOLUMEMAP;
        caps->VolumeTextureAddressCaps = caps->TextureAddressCaps;
        caps->VolumeTextureFilterCaps = caps->TextureFilterCaps;
        caps->MaxVolumeExtent = APP_RUNOS_BOARD_VOLUME_LIMIT;
    }
    caps->MaxStreams = APP_RUNOS_ADDON_WDDM_STREAMS;
    caps->MaxStreamStride = APP_RUNOS_ADDON_WDDM_MAX_STRIDE;
    caps->MaxSimultaneousTextures = APP_RUNOS_ADDON_WDDM_STAGES;
    caps->MaxTextureBlendStages = APP_RUNOS_ADDON_WDDM_STAGES;
    caps->TextureOpCaps = D3DTEXOPCAPS_DISABLE | D3DTEXOPCAPS_SELECTARG1 |
        D3DTEXOPCAPS_SELECTARG2 | D3DTEXOPCAPS_MODULATE;
    caps->PixelShader1xMaxValue = 1.0f;
    caps->PrimitiveMiscCaps = D3DPMISCCAPS_MASKZ | D3DPMISCCAPS_CULLCCW | D3DPMISCCAPS_CULLCW |
        D3DPMISCCAPS_CULLNONE | D3DPMISCCAPS_COLORWRITEENABLE | D3DPMISCCAPS_BLENDOP |
        D3DPMISCCAPS_FOGANDSPECULARALPHA | APP_RUNOS_ADDON_WDDM_FOG_IN_FVF;
    if (abi >= APP_RUNOS_ADDON_WDDM_BLEND_ABI)
        caps->PrimitiveMiscCaps |= D3DPMISCCAPS_SEPARATEALPHABLEND;
    caps->MaxTextureWidth = 2048;
    caps->MaxTextureHeight = 2048;
    caps->NumberOfAdaptersInGroup = 1;
    caps->NumSimultaneousRTs = 1;
    return S_OK;
}

static BOOL app_runos_addon_wddm_srgb_read(D3DDDIFORMAT format)
{
    return app_runos_addon_wddm_surface_format(format) || app_runos_addon_wddm_compressed(format);
}

/* The count and data queries describe the same immutable adapter tables.
 * Only XRGB is a scanout mode. */
static HRESULT APIENTRY app_runos_addon_wddm_caps(HANDLE adapter, const D3DDDIARG_GETCAPS *query)
{
    enum { surface = FORMATOP_OFFSCREENPLAIN | FORMATOP_TEXTURE |
        FORMATOP_OFFSCREEN_RENDERTARGET | FORMATOP_CONVERT_TO_ARGB | FORMATOP_MEMBEROFGROUP_ARGB };
    static const FORMATOP formats[] = {
        {D3DDDIFMT_A8R8G8B8, surface | FORMATOP_SAME_FORMAT_UP_TO_ALPHA_RENDERTARGET},
        {D3DDDIFMT_X8R8G8B8, surface | FORMATOP_SAME_FORMAT_RENDERTARGET |
            FORMATOP_DISPLAYMODE | FORMATOP_3DACCELERATION},
        {D3DDDIFMT_D16, FORMATOP_ZSTENCIL | FORMATOP_ZSTENCIL_WITH_ARBITRARY_COLOR_DEPTH},
        {D3DDDIFMT_D24S8, FORMATOP_ZSTENCIL | FORMATOP_ZSTENCIL_WITH_ARBITRARY_COLOR_DEPTH},
        {D3DDDIFMT_L8, FORMATOP_TEXTURE},
        {D3DDDIFMT_DXT1, FORMATOP_TEXTURE},
        {D3DDDIFMT_DXT3, FORMATOP_TEXTURE},
        {D3DDDIFMT_DXT5, FORMATOP_TEXTURE},
        {D3DDDIFMT_DXT2, FORMATOP_TEXTURE},
        {D3DDDIFMT_DXT4, FORMATOP_TEXTURE},
        {D3DDDIFMT_V8U8, FORMATOP_TEXTURE},
        {D3DDDIFMT_Q8W8V8U8, FORMATOP_TEXTURE},
        {D3DDDIFMT_V16U16, FORMATOP_TEXTURE},
        /* Vista 9Ex needs the 16-bit display entry even for XRGB flips. */
        {D3DDDIFMT_R5G6B5, FORMATOP_DISPLAYMODE | FORMATOP_OFFSCREENPLAIN}
    };
    static const D3DDDIQUERYTYPE queries[] = {D3DDDIQUERYTYPE_EVENT};
    static const UINT query_count = ARRAYSIZE(queries);
    /* The D3D9 runtime also asks for legacy capabilities. No overlay,
     * color key, or multiple refresh intervals. */
    static const DDRAW_CAPS legacy = {0, DDRAW_CAPS2_DYNAMICTEXTURES | DDRAW_CAPS2_FLIPNOVSYNC};
    const BYTE abi = *(const BYTE *)adapter;
    const DDRAW_MODE_SPECIFIC_CAPS output = {0,
        abi >= APP_RUNOS_ADDON_WDDM_RASTER_ABI ? MODE_CAPS_READSCANLINE : 0};
    const DDIGAMMACAPS gamma = {abi >= APP_RUNOS_ADDON_WDDM_GAMMA_ABI ? GAMMA_CAP_RGB256x3x16 : 0};
    const UINT format_count = ARRAYSIZE(formats) - (abi < APP_RUNOS_ADDON_WDDM_RGB565_ABI)
        - (abi < APP_RUNOS_ADDON_WDDM_RG16_ABI)
        - 4u * (abi < APP_RUNOS_ADDON_WDDM_FORMAT_ABI)
        - 3u * (abi < APP_RUNOS_ADDON_WDDM_BC_ABI)
        - (abi < APP_RUNOS_ADDON_WDDM_LUMA_ABI)
        - (abi < APP_RUNOS_ADDON_WDDM_STENCIL_ABI);
    switch (query->Type) {
    case D3DDDICAPS_DDRAW:
        return app_runos_addon_wddm_reply(query, &legacy, sizeof(legacy));
    case D3DDDICAPS_DDRAW_MODE_SPECIFIC:
        if (query->DataSize != sizeof(output) || ((const DDRAW_MODE_SPECIFIC_CAPS *)query->pData)->Head)
            return E_INVALIDARG;
        return app_runos_addon_wddm_reply(query, &output, sizeof(output));
    case D3DDDICAPS_GETD3D9CAPS:
        return app_runos_addon_wddm_hardware(query, abi);
    case D3DDDICAPS_GETFORMATCOUNT:
        return app_runos_addon_wddm_reply(query, &format_count, sizeof(format_count));
    case D3DDDICAPS_GETFORMATDATA: {
        FORMATOP *entries = query->pData;
        UINT i;
        HRESULT hr = app_runos_addon_wddm_reply(query, formats, format_count * sizeof(*formats));
        if (FAILED(hr) || abi < APP_RUNOS_ADDON_WDDM_CUBE_ABI) return hr;
        for (i = 0; i < format_count; ++i) {
            D3DDDIFORMAT format = entries[i].Format;
            if (!(entries[i].Operations & FORMATOP_TEXTURE) ||
                format == D3DDDIFMT_V8U8 || format == D3DDDIFMT_V16U16) continue;
            entries[i].Operations |= FORMATOP_CUBETEXTURE;
            if (abi >= APP_RUNOS_ADDON_WDDM_VOLUME_ABI &&
                (format == D3DDDIFMT_L8 || app_runos_addon_wddm_surface_format(format)))
                entries[i].Operations |= FORMATOP_VOLUMETEXTURE;
            if (abi >= APP_RUNOS_ADDON_WDDM_FORMAT_ABI && app_runos_addon_wddm_srgb_read(format))
                entries[i].Operations |= FORMATOP_SRGBREAD;
            if (abi >= APP_RUNOS_ADDON_WDDM_OUTPUT_ABI && app_runos_addon_wddm_surface_format(format))
                entries[i].Operations |= FORMATOP_SRGBWRITE | FORMATOP_AUTOGENMIPMAP;
        }
        return S_OK;
    }
    case D3DDDICAPS_GETD3DQUERYCOUNT:
        return app_runos_addon_wddm_reply(query, &query_count, sizeof(query_count));
    case D3DDDICAPS_GETD3DQUERYDATA:
        return app_runos_addon_wddm_reply(query, queries, sizeof(queries));
    case D3DDDICAPS_GETGAMMARAMPCAPS:
        return app_runos_addon_wddm_reply(query, &gamma, sizeof(gamma));
    default:
        return E_NOTIMPL;
    }
}

#include "resource.h"
#include "state.h"
#include "primitive.h"
#include "draw.h"
#include "event.h"

static HRESULT APIENTRY app_runos_addon_wddm_destroy_client(HANDLE handle)
{
    app_runos_addon_wddm_client *device = handle;
    D3DDDICB_DESTROYCONTEXT args = {device->context.hContext};
    HRESULT hr = app_runos_addon_wddm_flush(device);
    if (FAILED(hr)) return hr;
    hr = device->callbacks.pfnDestroyContextCb(device->runtime, &args);
    if (SUCCEEDED(hr)) HeapFree(GetProcessHeap(), 0, device);
    return hr;
}

static HRESULT APIENTRY app_runos_addon_wddm_device(HANDLE adapter, D3DDDIARG_CREATEDEVICE *args)
{
    D3DDDI_DEVICEFUNCS *ops = args->pDeviceFuncs;
    app_runos_addon_wddm_client *device;
    UINT i;
    HRESULT hr;
    static const app_runos_board_stencil_face default_face = {
        D3DSTENCILOP_KEEP, D3DSTENCILOP_KEEP, D3DSTENCILOP_KEEP, D3DCMP_ALWAYS};
    device = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*device));
    if (!device) return E_OUTOFMEMORY;
    device->state.far_z = 1;
    device->state.depth_func = D3DCMP_LESSEQUAL;
    device->state.depth_write = TRUE;
    device->abi = *(const BYTE *)adapter;
    device->stencil.front = device->stencil.back = default_face;
    device->stencil.read_mask = device->stencil.write_mask = 0xff;
    device->alpha_source = device->state.source = D3DBLEND_ONE;
    device->alpha_destination = device->state.destination = D3DBLEND_ZERO;
    device->alpha_operation = device->state.operation = D3DBLENDOP_ADD;
    device->blend_factor = 0xffffffffu; /* D3DRS_BLENDFACTOR defaults to opaque white. */
    device->state.write_mask = 15;
    device->state.cull = D3DCULL_CCW;
    for (i = 0; i < ARRAYSIZE(device->sampler); ++i) {
        app_runos_board_texture *state = device->sampler + i;
        state->address_u = state->address_v = D3DTADDRESS_WRAP;
        state->min_filter = state->mag_filter = D3DTEXF_POINT;
    }
    for (i = 0; i < ARRAYSIZE(device->stage); ++i) {
        BYTE *stage = device->stage[i];
        stage[D3DDDITSS_COLOROP] = i ? D3DTOP_DISABLE : D3DTOP_MODULATE;
        stage[D3DDDITSS_ALPHAOP] = i ? D3DTOP_DISABLE : D3DTOP_SELECTARG1;
        stage[D3DDDITSS_COLORARG1] = stage[D3DDDITSS_ALPHAARG1] = D3DTA_TEXTURE;
        stage[D3DDDITSS_COLORARG2] = stage[D3DDDITSS_ALPHAARG2] = D3DTA_CURRENT;
    }
    device->runtime = args->hDevice;
    device->callbacks = *args->pCallbacks;
    device->context.EngineAffinity = 1;
    hr = device->callbacks.pfnCreateContextCb(device->runtime, &device->context);
    if (FAILED(hr)) {
        HeapFree(GetProcessHeap(), 0, device);
        return hr;
    }
    args->hDevice = device;
    /* The negotiated DDI table is output. Leave unsupported entries null. */
    SecureZeroMemory(ops, sizeof(*ops));
    ops->pfnSetRenderState = app_runos_addon_wddm_render_state;
    ops->pfnSetTextureStageState = app_runos_addon_wddm_sampler;
    ops->pfnSetViewport = app_runos_addon_wddm_viewport;
    ops->pfnUpdateWInfo = app_runos_addon_wddm_w_range;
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
    ops->pfnSetVertexShaderConstB = app_runos_addon_wddm_vs_bool;
    ops->pfnSetVertexShaderConstI = app_runos_addon_wddm_vs_int;
    ops->pfnSetVertexShaderConst = app_runos_addon_wddm_vs_const;
    ops->pfnSetPixelShaderConst = app_runos_addon_wddm_ps_const;
    ops->pfnSetIndices = app_runos_addon_wddm_set_indices;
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
    ops->pfnSetPriority = app_runos_addon_wddm_priority;
    ops->pfnQueryResourceResidency = app_runos_addon_wddm_residency;
    ops->pfnLock = app_runos_addon_wddm_lock;
    ops->pfnUnlock = app_runos_addon_wddm_unlock;
    ops->pfnColorFill = app_runos_addon_wddm_fill;
    ops->pfnSetDisplayMode = app_runos_addon_wddm_set_display_mode;
    ops->pfnPresent = app_runos_addon_wddm_present_surface;
    ops->pfnCreateQuery = app_runos_addon_wddm_create_event;
    ops->pfnIssueQuery = app_runos_addon_wddm_issue_event;
    ops->pfnGetQueryData = app_runos_addon_wddm_event_data;
    ops->pfnDestroyQuery = app_runos_addon_wddm_destroy_resource;
    ops->pfnFlush = app_runos_addon_wddm_flush;
    ops->pfnTexBlt = app_runos_addon_wddm_tex_blt;
    ops->pfnVolBlt = app_runos_addon_wddm_vol_blt;
    ops->pfnGenerateMipSubLevels = app_runos_addon_wddm_generate_mips;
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
    HANDLE adapter;
    app_runos_addon_wddm_info info = {0};
    D3DDDICB_QUERYADAPTERINFO query = { &info, sizeof(info) };
    HRESULT status;
    /* Only the D3D9 callback layout is implemented. */
    if (open->Interface != 9) return E_NOINTERFACE;
    status = open->pAdapterCallbacks->pfnQueryAdapterInfoCb(open->hAdapter, &query);
    if (FAILED(status)) return status;
    if (info.version > APP_RUNOS_ADDON_WDDM_ABI || info.version < APP_RUNOS_ADDON_WDDM_DEPTH_ABI) return E_NOINTERFACE;
    /* OpenAdapter needs a unique handle until CloseAdapter. All mutable
     * state belongs to the device. Keep only the negotiated ABI. */
    adapter = HeapAlloc(GetProcessHeap(), 0, sizeof(BYTE));
    if (!adapter) return E_OUTOFMEMORY;
    *(BYTE *)adapter = (BYTE)info.version;
    open->hAdapter = adapter;
    open->DriverVersion = D3D_UMD_INTERFACE_VERSION;
    open->pAdapterFuncs->pfnGetCaps = app_runos_addon_wddm_caps;
    open->pAdapterFuncs->pfnCreateDevice = app_runos_addon_wddm_device;
    open->pAdapterFuncs->pfnCloseAdapter = app_runos_addon_wddm_close;
    return S_OK;
}
