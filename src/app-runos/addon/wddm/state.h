static HRESULT app_runos_addon_wddm_fixed_raster(const D3DDDIARG_RENDERSTATE *args)
{
    UINT value = args->Value;
    switch (args->State) {
    case D3DDDIRS_FILLMODE:
        return value == D3DFILL_SOLID ? S_OK : D3DERR_NOTAVAILABLE;
    case D3DDDIRS_SHADEMODE:
        return value == D3DSHADE_GOURAUD ? S_OK : D3DERR_NOTAVAILABLE;
    case D3DDDIRS_POINTSIZE:
        if (value != 0x3f800000u) return D3DERR_NOTAVAILABLE; /* one pixel */
        break;
    case D3DDDIRS_POINTSPRITEENABLE:
    case D3DDDIRS_POINTSCALEENABLE:
    case D3DDDIRS_ZENABLE:
    case D3DDDIRS_ALPHATESTENABLE:
    case D3DDDIRS_STENCILENABLE:
    case D3DDDIRS_SRGBWRITEENABLE:
        if (value) return D3DERR_NOTAVAILABLE;
        break;
    default:
        return D3DERR_NOTAVAILABLE;
    }
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_render_state(HANDLE handle,
    const D3DDDIARG_RENDERSTATE *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_board_draw_state *state = &device->state;
    UINT value = args->Value;
    switch (args->State) {
    case D3DDDIRS_SRCBLEND:
    case D3DDDIRS_DESTBLEND:
        if (value < D3DBLEND_ZERO || value > D3DBLEND_INVDESTCOLOR) return D3DERR_INVALIDCALL;
        if (args->State == D3DDDIRS_SRCBLEND) state->source = (BYTE)value;
        else state->destination = (BYTE)value;
        break;
    case D3DDDIRS_BLENDOP:
        if (value < D3DBLENDOP_ADD || value > D3DBLENDOP_MAX) return D3DERR_INVALIDCALL;
        state->operation = (BYTE)value;
        break;
    case D3DDDIRS_COLORWRITEENABLE:
        state->write_mask = (BYTE)(value & 15);
        break;
    case D3DDDIRS_ALPHABLENDENABLE:
        state->blend = !!value;
        break;
    case D3DDDIRS_CULLMODE:
        if (value < D3DCULL_NONE || value > D3DCULL_CCW) return D3DERR_INVALIDCALL;
        state->cull = (BYTE)value;
        break;
    case D3DDDIRS_SCISSORTESTENABLE:
        state->clip = !!value;
        break;
    case D3DDDIRS_FOGCOLOR:
        device->fog_rgb = value & 0x00ffffffu;
        if (state->fog) state->fog = 0xff000000u | device->fog_rgb;
        break;
    case D3DDDIRS_FOGENABLE:
        state->fog = value ? 0xff000000u | device->fog_rgb : 0;
        break;
    default:
        return app_runos_addon_wddm_fixed_raster(args);
    }
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_viewport(HANDLE handle, const D3DDDIARG_VIEWPORTINFO *args)
{
    app_runos_addon_wddm_client *device = handle;
    if (!args->Width || !args->Height) return D3DERR_INVALIDCALL;
    device->state.x = args->X;
    device->state.y = args->Y;
    device->state.width = args->Width;
    device->state.height = args->Height;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_depth_range(HANDLE handle, const D3DDDIARG_ZRANGE *args)
{
    app_runos_addon_wddm_client *device = handle;
    if (!(args->MinZ >= 0 && args->MinZ <= args->MaxZ && args->MaxZ <= 1)) return D3DERR_INVALIDCALL;
    device->state.near_z = args->MinZ;
    device->state.far_z = args->MaxZ;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_depth(HANDLE handle, const D3DDDIARG_SETDEPTHSTENCIL *args)
{
    UNREFERENCED_PARAMETER(handle);
    return args->hZBuffer ? D3DERR_NOTAVAILABLE : S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_scissor(HANDLE handle, const RECT *rect)
{
    app_runos_addon_wddm_client *device = handle;
    if (rect->left > rect->right || rect->top > rect->bottom) return D3DERR_INVALIDCALL;
    CopyMemory(device->state.scissor, rect, sizeof(*rect));
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_sampler(HANDLE handle,
    const D3DDDIARG_TEXTURESTAGESTATE *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_board_texture *state;
    UINT value = args->Value;
    if (args->Stage >= ARRAYSIZE(device->sampler)) return D3DERR_INVALIDCALL;
    state = device->sampler + args->Stage;
    switch (args->State) {
    case D3DDDITSS_COLOROP:
    case D3DDDITSS_ALPHAOP:
        if (args->Stage) return D3DERR_INVALIDCALL;
        if (value < D3DTOP_DISABLE || value > D3DTOP_MODULATE) return D3DERR_NOTAVAILABLE;
        device->stage[args->State] = (BYTE)value;
        break;
    case D3DDDITSS_COLORARG1:
    case D3DDDITSS_COLORARG2:
    case D3DDDITSS_ALPHAARG1:
    case D3DDDITSS_ALPHAARG2:
        if (args->Stage) return D3DERR_INVALIDCALL;
        if (value > D3DTA_TEXTURE) return D3DERR_NOTAVAILABLE;
        device->stage[args->State] = (BYTE)value;
        break;
    case D3DDDITSS_ADDRESSU:
    case D3DDDITSS_ADDRESSV:
        if (value < D3DTADDRESS_WRAP || value > D3DTADDRESS_CLAMP) return D3DERR_INVALIDCALL;
        if (args->State == D3DDDITSS_ADDRESSU) state->address_u = (BYTE)value;
        else state->address_v = (BYTE)value;
        break;
    case D3DDDITSS_MIPFILTER:
        return value == D3DTEXF_NONE ? S_OK : D3DERR_NOTAVAILABLE;
    case D3DDDITSS_MINFILTER:
    case D3DDDITSS_MAGFILTER:
        if (value != D3DTEXF_POINT && value != D3DTEXF_LINEAR) return D3DERR_INVALIDCALL;
        if (args->State == D3DDDITSS_MINFILTER) state->min_filter = (BYTE)value;
        else state->mag_filter = (BYTE)value;
        break;
    default:
        return D3DERR_NOTAVAILABLE;
    }
    return S_OK;
}
