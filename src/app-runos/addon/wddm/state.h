/* The runtime initializes inactive functions too. */
static HRESULT app_runos_addon_wddm_fixed_raster(const D3DDDIARG_RENDERSTATE *args)
{
    UINT value = args->Value;
    /* WDK d3dhal.h MAXVERTEXSHADERINST and MAXPIXELSHADERINST.
     * 9Ex resets these SM3-only limits even on SM2 devices. */
    enum { max_vertex_instructions = 196, max_pixel_instructions = 197 };
    if (args->State == max_vertex_instructions || args->State == max_pixel_instructions)
        return value == MAXDWORD ? S_OK : D3DERR_NOTAVAILABLE;
    if ((args->State >= D3DDDIRS_STIPPLEPATTERN00 && args->State <= D3DDDIRS_STIPPLEPATTERN31) ||
        (args->State >= D3DDDIRS_WRAP0 && args->State <= D3DDDIRS_WRAP7) ||
        (args->State >= D3DDDIRS_WRAP8 && args->State <= D3DDDIRS_WRAP15))
        return value ? D3DERR_NOTAVAILABLE : S_OK;
    switch (args->State) {
    case D3DDDIRS_FILLMODE:
        /* Level 9 clears the state block with zero before restoring defaults. */
        return !value || value == D3DFILL_SOLID ? S_OK : D3DERR_NOTAVAILABLE;
    case D3DDDIRS_SHADEMODE:
        return value == D3DSHADE_GOURAUD ? S_OK : D3DERR_NOTAVAILABLE;
    case D3DDDIRS_POINTSIZE:
        return value == 0x3f800000u ? S_OK : D3DERR_NOTAVAILABLE; /* one pixel */
    case D3DDDIRS_FOGVERTEXMODE:
    case D3DDDIRS_RANGEFOGENABLE:
    case D3DDDIRS_SPECULARENABLE:
    case D3DDDIRS_VERTEXBLEND:
    case D3DDDIRS_INDEXEDVERTEXBLENDENABLE:
    case D3DDDIRS_ZVISIBLE:
    case D3DDDIRS_OLDALPHABLENDENABLE:
    case D3DDDIRS_TRANSLUCENTSORTINDEPENDENT:
    case D3DDDIRS_COLORKEYBLENDENABLE:
    case D3DDDIRS_SOFTWAREVERTEXPROCESSING:
    case D3DDDIRS_LINEPATTERN:
    case D3DDDIRS_POINTSPRITEENABLE:
    case D3DDDIRS_POINTSCALEENABLE:
    case D3DDDIRS_ZBIAS:
    case D3DDDIRS_ALPHATESTENABLE:
    case D3DDDIRS_DITHERENABLE:
    case D3DDDIRS_ANTIALIASEDLINEENABLE:
    case D3DDDIRS_EDGEANTIALIAS:
    case D3DDDIRS_COLORKEYENABLE:
    case D3DDDIRS_FOGTABLEMODE:
    case D3DDDIRS_CLIPPLANEENABLE:
    case D3DDDIRS_ENABLEADAPTIVETESSELLATION:
        return value ? D3DERR_NOTAVAILABLE : S_OK;
    /* For 9Ex the runtime translates fixed-function transforms and
     * lighting to vertex programs before submission. */
    case D3DDDIRS_LIGHTING:
    case D3DDDIRS_AMBIENT:
    case D3DDDIRS_COLORVERTEX:
    case D3DDDIRS_LOCALVIEWER:
    case D3DDDIRS_NORMALIZENORMALS:
    case D3DDDIRS_DIFFUSEMATERIALSOURCE:
    case D3DDDIRS_SPECULARMATERIALSOURCE:
    case D3DDDIRS_AMBIENTMATERIALSOURCE:
    case D3DDDIRS_EMISSIVEMATERIALSOURCE:
    case D3DDDIRS_TEXTUREFACTOR:
    case D3DDDIRS_PATCHEDGESTYLE:
    case D3DDDIRS_PATCHSEGMENTS:
    case D3DDDIRS_TWEENFACTOR:
    case D3DDDIRS_POSITIONDEGREE:
    case D3DDDIRS_NORMALDEGREE:
    case D3DDDIRS_MINTESSELLATIONLEVEL:
    case D3DDDIRS_MAXTESSELLATIONLEVEL:
    case D3DDDIRS_ADAPTIVETESS_X:
    case D3DDDIRS_ADAPTIVETESS_Y:
    case D3DDDIRS_ADAPTIVETESS_Z:
    case D3DDDIRS_ADAPTIVETESS_W:
    case D3DDDIRS_ALPHAREF:
    case D3DDDIRS_ALPHAFUNC:
    case D3DDDIRS_COLORWRITEENABLE1:
    case D3DDDIRS_COLORWRITEENABLE2:
    case D3DDDIRS_COLORWRITEENABLE3:
    case D3DDDIRS_MULTISAMPLEANTIALIAS:
    /* Sprite clamping is inactive with point sprites disabled. */
    case D3DDDIRS_POINTSIZE_MIN:
    case D3DDDIRS_POINTSIZE_MAX:
    case D3DDDIRS_POINTSCALE_A:
    case D3DDDIRS_POINTSCALE_B:
    case D3DDDIRS_POINTSCALE_C:
    case D3DDDIRS_FOGSTART:
    case D3DDDIRS_FOGEND:
    case D3DDDIRS_FOGDENSITY:
    case D3DDDIRS_SCENECAPTURE:
    case D3DDDIRS_LASTPIXEL: /* Host lines already exclude their last pixel. */
        return S_OK;
    case D3DDDIRS_CLIPPING:
        return value ? S_OK : D3DERR_NOTAVAILABLE;
    default:
        return D3DERR_NOTAVAILABLE;
    }
}

/* Both DDI face groups run from FAIL through FUNC in the same order.
 * Operations and comparisons both occupy the range 1..8. */
static HRESULT app_runos_addon_wddm_stencil_face(app_runos_board_stencil_face *face,
    UINT field, UINT value)
{
    if (value < D3DSTENCILOP_KEEP || value > D3DSTENCILOP_DECR) return D3DERR_INVALIDCALL;
    switch (field) {
    case D3DDDIRS_STENCILFAIL: face->fail = (BYTE)value; break;
    case D3DDDIRS_STENCILZFAIL: face->zfail = (BYTE)value; break;
    case D3DDDIRS_STENCILPASS: face->pass = (BYTE)value; break;
    default: face->func = (BYTE)value; break;
    }
    return S_OK;
}

static HRESULT app_runos_addon_wddm_blend(app_runos_addon_wddm_client *device,
    D3DDDIRENDERSTATETYPE field, UINT value)
{
    app_runos_board_draw_state *state = &device->state;
    BOOL alpha = field >= D3DDDIRS_SRCBLENDALPHA;
    if (alpha && device->abi < APP_RUNOS_ADDON_WDDM_BLEND_ABI) return S_OK;
    if (field == D3DDDIRS_BLENDOP || field == D3DDDIRS_BLENDOPALPHA) {
        if (value < D3DBLENDOP_ADD || value > D3DBLENDOP_MAX) return D3DERR_INVALIDCALL;
        if (alpha) device->alpha_operation = (BYTE)value;
        else state->operation = (BYTE)value;
        return S_OK;
    }
    if (value == D3DBLEND_BLENDFACTOR || value == D3DBLEND_INVBLENDFACTOR) {
        if (device->abi < APP_RUNOS_ADDON_WDDM_FACTOR_ABI) return D3DERR_NOTAVAILABLE;
    } else if (value < D3DBLEND_ZERO || value > D3DBLEND_INVDESTCOLOR) return D3DERR_INVALIDCALL;
    switch (field) {
    case D3DDDIRS_SRCBLEND: state->source = (BYTE)value; break;
    case D3DDDIRS_DESTBLEND: state->destination = (BYTE)value; break;
    case D3DDDIRS_SRCBLENDALPHA: device->alpha_source = (BYTE)value; break;
    default: device->alpha_destination = (BYTE)value; break;
    }
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_render_state(HANDLE handle,
    const D3DDDIARG_RENDERSTATE *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_board_draw_state *state = &device->state;
    UINT value = args->Value;
    if (args->State >= D3DDDIRS_STENCILFAIL && args->State <= D3DDDIRS_STENCILFUNC)
        return app_runos_addon_wddm_stencil_face(&device->stencil.front, args->State, value);
    if (args->State >= D3DDDIRS_CCW_STENCILFAIL && args->State <= D3DDDIRS_CCW_STENCILFUNC)
        return app_runos_addon_wddm_stencil_face(&device->stencil.back,
            args->State - D3DDDIRS_CCW_STENCILFAIL + D3DDDIRS_STENCILFAIL, value);
    switch (args->State) {
    case D3DDDIRS_STENCILENABLE:
        if (value && device->abi < APP_RUNOS_ADDON_WDDM_STENCIL_ABI) return D3DERR_NOTAVAILABLE;
        device->stencil.enabled = !!value;
        break;
    case D3DDDIRS_STENCILREF:
        device->stencil.reference = (BYTE)value;
        break;
    case D3DDDIRS_STENCILMASK:
        device->stencil.read_mask = (BYTE)value;
        break;
    case D3DDDIRS_STENCILWRITEMASK:
        device->stencil.write_mask = (BYTE)value;
        break;
    case D3DDDIRS_TWOSIDEDSTENCILMODE:
        device->stencil.two_sided = !!value;
        break;
    case D3DDDIRS_DEPTHBIAS:
        CopyMemory(&device->depth_bias, &value, sizeof(value));
        break;
    case D3DDDIRS_SLOPESCALEDEPTHBIAS:
        CopyMemory(&device->slope_bias, &value, sizeof(value));
        break;
    case D3DDDIRS_ZENABLE:
        if (value > D3DZB_TRUE) return D3DERR_NOTAVAILABLE;
        device->depth_enabled = value == D3DZB_TRUE;
        break;
    case D3DDDIRS_ZWRITEENABLE:
        state->depth_write = !!value;
        break;
    case D3DDDIRS_ZFUNC:
        if (value > D3DCMP_ALWAYS) return D3DERR_INVALIDCALL;
        state->depth_func = value ? (BYTE)value : D3DCMP_LESSEQUAL;
        break;
    case D3DDDIRS_SRCBLEND:
    case D3DDDIRS_DESTBLEND:
    case D3DDDIRS_BLENDOP:
    case D3DDDIRS_SRCBLENDALPHA:
    case D3DDDIRS_DESTBLENDALPHA:
    case D3DDDIRS_BLENDOPALPHA:
        return app_runos_addon_wddm_blend(device, args->State, value);
    case D3DDDIRS_BLENDFACTOR:
        device->blend_factor = value;
        break;
    case D3DDDIRS_COLORWRITEENABLE:
        state->write_mask = (BYTE)((state->write_mask & APP_RUNOS_BOARD_SRGB_WRITE) | (value & 15));
        break;
    case D3DDDIRS_SRGBWRITEENABLE:
        if (value && device->abi < APP_RUNOS_ADDON_WDDM_OUTPUT_ABI) return D3DERR_NOTAVAILABLE;
        state->write_mask = (BYTE)((state->write_mask & 15) | (value ? APP_RUNOS_BOARD_SRGB_WRITE : 0));
        break;
    case D3DDDIRS_MULTISAMPLEMASK:
    case D3DDDIRS_SEPARATEALPHABLENDENABLE:
    case D3DDDIRS_ALPHABLENDENABLE: {
        BYTE bit = args->State == D3DDDIRS_MULTISAMPLEMASK ? APP_RUNOS_BOARD_MASK_SAMPLE :
            args->State == D3DDDIRS_SEPARATEALPHABLENDENABLE ? APP_RUNOS_BOARD_SEPARATE_ALPHA : APP_RUNOS_BOARD_BLEND;
        /* A single-sample target only consumes coverage bit zero. */
        if (bit == APP_RUNOS_BOARD_MASK_SAMPLE) value = !(value & 1u);
        if (value && bit != APP_RUNOS_BOARD_BLEND && device->abi < APP_RUNOS_ADDON_WDDM_BLEND_ABI)
            return D3DERR_NOTAVAILABLE;
        state->blend = (BYTE)((state->blend & ~bit) | (value ? bit : 0));
        break;
    }
    case D3DDDIRS_CULLMODE:
        if (value > D3DCULL_CCW) return D3DERR_INVALIDCALL;
        state->cull = value ? (BYTE)value : D3DCULL_CCW;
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
    /* The all-zero reset returns to the target-sized viewport. */
    if ((!args->Width || !args->Height) && (args->X || args->Y || args->Width || args->Height))
        return D3DERR_INVALIDCALL;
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

/* Vista updates the W range during SetTransform. Accept the notification.
 * No range is consumed because ZENABLE rejects W buffering. */
static HRESULT APIENTRY app_runos_addon_wddm_w_range(HANDLE handle, const D3DDDIARG_WINFO *range)
{
    UNREFERENCED_PARAMETER(handle);
    UNREFERENCED_PARAMETER(range);
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_depth(HANDLE handle, const D3DDDIARG_SETDEPTHSTENCIL *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_addon_wddm_resource *depth = args->hZBuffer;
    if (depth && !app_runos_addon_wddm_depth_format(depth->format)) return D3DERR_INVALIDCALL;
    device->depth = depth;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_scissor(HANDLE handle, const RECT *rect)
{
    app_runos_addon_wddm_client *device = handle;
    if (rect->left > rect->right || rect->top > rect->bottom) return D3DERR_INVALIDCALL;
    CopyMemory(device->state.scissor, rect, sizeof(*rect));
    return S_OK;
}

static HRESULT app_runos_addon_wddm_fixed_stage(app_runos_addon_wddm_client *device,
    const D3DDDIARG_TEXTURESTAGESTATE *args)
{
    UINT value = args->Value;
    if (args->Stage >= ARRAYSIZE(device->stage)) return D3DERR_INVALIDCALL;
    switch (args->State) {
    case D3DDDITSS_COLOROP:
    case D3DDDITSS_ALPHAOP:
        if (value < D3DTOP_DISABLE || value > D3DTOP_MODULATE) return D3DERR_NOTAVAILABLE;
        device->stage[args->Stage][args->State] = (BYTE)value;
        break;
    case D3DDDITSS_COLORARG1:
    case D3DDDITSS_COLORARG2:
    case D3DDDITSS_ALPHAARG1:
    case D3DDDITSS_ALPHAARG2:
        if (value > D3DTA_TEXTURE) return D3DERR_NOTAVAILABLE;
        device->stage[args->Stage][args->State] = (BYTE)value;
        break;
    case D3DDDITSS_TEXCOORDINDEX:
        return value == args->Stage ? S_OK : D3DERR_NOTAVAILABLE;
    case D3DDDITSS_RESULTARG:
        return value == D3DTA_CURRENT ? S_OK : D3DERR_NOTAVAILABLE;
    /* No supported operation takes a third argument or uses bump parameters. */
    case D3DDDITSS_COLORARG0:
    case D3DDDITSS_ALPHAARG0:
    case D3DDDITSS_BUMPENVMAT00:
    case D3DDDITSS_BUMPENVMAT01:
    case D3DDDITSS_BUMPENVMAT10:
    case D3DDDITSS_BUMPENVMAT11:
    case D3DDDITSS_BUMPENVLSCALE:
    case D3DDDITSS_BUMPENVLOFFSET:
        return S_OK;
    case D3DDDITSS_TEXTURETRANSFORMFLAGS:
    case D3DDDITSS_CONSTANT:
        return !value ? S_OK : D3DERR_NOTAVAILABLE;
    default:
        return D3DERR_NOTAVAILABLE;
    }
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_sampler(HANDLE handle,
    const D3DDDIARG_TEXTURESTAGESTATE *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_board_texture *state;
    UINT value = args->Value;
    BOOL mip = device->abi >= APP_RUNOS_ADDON_WDDM_MIP_ABI;
    if (args->Stage >= ARRAYSIZE(device->sampler)) return D3DERR_INVALIDCALL;
    state = device->sampler + args->Stage;
    switch (args->State) {
    case D3DDDITSS_ADDRESSU:
    case D3DDDITSS_ADDRESSV:
        if (value < D3DTADDRESS_WRAP || value > D3DTADDRESS_CLAMP) return D3DERR_INVALIDCALL;
        if (args->State == D3DDDITSS_ADDRESSU) state->address_u = (BYTE)((state->address_u & 0xf0) | value);
        else state->address_v = (BYTE)((state->address_v & 0xf0) | value);
        break;
    case D3DDDITSS_ADDRESSW:
        if (device->abi < APP_RUNOS_ADDON_WDDM_VOLUME_ABI)
            return value == D3DTADDRESS_WRAP ? S_OK : D3DERR_NOTAVAILABLE;
        if (value < D3DTADDRESS_WRAP || value > D3DTADDRESS_CLAMP) return D3DERR_INVALIDCALL;
        state->address_v = (BYTE)((state->address_v & ~(3u << 4)) |
            (value == D3DTADDRESS_WRAP ? 0 : value << 4));
        break;
    case D3DDDITSS_SRGBTEXTURE:
        if (value && device->abi < APP_RUNOS_ADDON_WDDM_FORMAT_ABI) return D3DERR_NOTAVAILABLE;
        state->address_v = (BYTE)((state->address_v & ~APP_RUNOS_BOARD_SRGB_READ) |
            (value ? APP_RUNOS_BOARD_SRGB_READ : 0));
        break;
    case D3DDDITSS_MAXANISOTROPY:
        if (!value || value > (mip ? 2u : 1u)) return D3DERR_NOTAVAILABLE;
        state->mag_filter = (BYTE)((state->mag_filter & 15) | ((value - 1) << 4));
        break;
    case D3DDDITSS_MIPFILTER:
        if (value > D3DTEXF_LINEAR || (value && !mip)) return D3DERR_NOTAVAILABLE;
        state->min_filter = (BYTE)((state->min_filter & 15) | (value << 4));
        break;
    case D3DDDITSS_MAXMIPLEVEL:
        if (value > 15 || (value && !mip)) return D3DERR_NOTAVAILABLE;
        state->address_u = (BYTE)((state->address_u & 15) | (value << 4));
        break;
    case D3DDDITSS_BORDERCOLOR:
    case D3DDDITSS_MIPMAPLODBIAS:
    case D3DDDITSS_ELEMENTINDEX:
    case D3DDDITSS_DMAPOFFSET:
        return !value ? S_OK : D3DERR_NOTAVAILABLE;
    case D3DDDITSS_MINFILTER:
    case D3DDDITSS_MAGFILTER:
        if (!value || value > (UINT)(mip ? D3DTEXF_ANISOTROPIC : D3DTEXF_LINEAR)) return D3DERR_INVALIDCALL;
        if (args->State == D3DDDITSS_MINFILTER) state->min_filter = (BYTE)((state->min_filter & 0xf0) | value);
        else state->mag_filter = (BYTE)((state->mag_filter & 0xf0) | value);
        break;
    default:
        return app_runos_addon_wddm_fixed_stage(device, args);
    }
    return S_OK;
}
