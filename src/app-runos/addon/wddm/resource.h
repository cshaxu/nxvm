/* One linear allocation per resource. The runtime owns the allocation
 * handle, the UMD keeps only its geometry and the returned kernel ID. */
typedef struct app_runos_addon_wddm_resource {
    HANDLE runtime;
    D3DKMT_HANDLE allocation;
    UINT width, height, system_pitch;
    D3DDDIFORMAT format;
    BYTE *data;
    BOOL dynamic_texture, primary;
} app_runos_addon_wddm_resource;

typedef struct app_runos_addon_wddm_stream {
    const BYTE *data;
    const app_runos_addon_wddm_resource *buffer;
    UINT available, stride;
} app_runos_addon_wddm_stream;

typedef struct app_runos_addon_wddm_client {
    HANDLE runtime;
    D3DDDI_DEVICECALLBACKS callbacks;
    D3DDDICB_CREATECONTEXT context;
    app_runos_addon_wddm_resource *target, *depth, *texture[APP_RUNOS_BOARD_SAMPLERS];
    FLOAT depth_bias, slope_bias;
    BOOL depth_enabled;
    BYTE abi;
    app_runos_board_stencil stencil;
    app_runos_board_texture sampler[APP_RUNOS_BOARD_SAMPLERS];
    app_runos_addon_wddm_program_data *vertex, *pixel;
    BYTE stage[APP_RUNOS_ADDON_WDDM_STAGES][D3DDDITSS_ALPHAARG2 + 1];
    const D3DDDIVERTEXELEMENT *declaration;
    app_runos_addon_wddm_stream stream[APP_RUNOS_ADDON_WDDM_STREAMS];
    const BYTE *indices;
    const app_runos_addon_wddm_resource *index_buffer;
    UINT index_size;
    UINT vs_bool;
    INT vs_int[APP_RUNOS_ADDON_WDDM_INTS][4];
    UINT vs_constants[APP_RUNOS_ADDON_WDDM_VS_CONSTANTS][4];
    UINT ps_constants[APP_RUNOS_ADDON_WDDM_PS_CONSTANTS][4];
    UINT fog_rgb;
    app_runos_board_draw_state state;
} app_runos_addon_wddm_client;

static app_runos_addon_wddm_resource *app_runos_addon_wddm_view(HANDLE runtime,
    const app_runos_addon_wddm_surface *data)
{
    app_runos_addon_wddm_resource *resource = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*resource));
    if (!resource) return NULL;
    resource->runtime = runtime;
    resource->width = data->width;
    resource->height = data->height;
    resource->format = data->format;
    return resource;
}

static HRESULT APIENTRY app_runos_addon_wddm_open_resource(HANDLE handle, D3DDDIARG_OPENRESOURCE *args)
{
    const D3DDDI_OPENALLOCATIONINFO *info = args->pOpenAllocationInfo;
    const app_runos_addon_wddm_surface *data;
    app_runos_addon_wddm_resource *resource;
    UNREFERENCED_PARAMETER(handle);
    if (args->NumAllocations != 1 || info->PrivateDriverDataSize != sizeof(*data))
        return D3DERR_NOTAVAILABLE;
    data = info->pPrivateDriverData;
    if (!app_runos_addon_wddm_surface_format(data->format)) return D3DERR_NOTAVAILABLE;
    resource = app_runos_addon_wddm_view(args->hResource, data);
    if (!resource) return E_OUTOFMEMORY;
    /* AlphaOverride belongs to this open, not to the shared allocation. */
    if (args->Flags.AlphaOverride) resource->format = D3DDDIFMT_X8R8G8B8;
    resource->allocation = info->hAllocation;
    args->hResource = resource;
    return S_OK;
}

/* Draw resolves indices and copies vertices into the submission. No GPU
 * address or outstanding fence ever refers back to either buffer. */
static HRESULT app_runos_addon_wddm_create_buffer(D3DDDIARG_CREATERESOURCE *args)
{
    const D3DDDI_SURFACEINFO *surface = args->pSurfList;
    app_runos_addon_wddm_resource *buffer;
    UINT bytes = surface->Width;
    if (args->Flags.VertexBuffer == args->Flags.IndexBuffer) return D3DERR_INVALIDCALL;
    if (args->Flags.VertexBuffer ? args->Format != D3DDDIFMT_VERTEXDATA :
        args->Format != D3DDDIFMT_INDEX16 && args->Format != D3DDDIFMT_INDEX32)
        return D3DERR_NOTAVAILABLE;
    if (args->Flags.SharedResource || !bytes || bytes > MAXDWORD - sizeof(*buffer))
        return D3DERR_NOTAVAILABLE;
    buffer = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY,
        sizeof(*buffer) + (surface->pSysMem ? 0 : bytes));
    if (!buffer) return E_OUTOFMEMORY;
    buffer->width = bytes;
    buffer->format = args->Format;
    buffer->data = surface->pSysMem ? (BYTE *)surface->pSysMem : (BYTE *)(buffer + 1);
    args->hResource = buffer;
    return S_OK;
}

/* System textures are borrowed upload sources. The runtime retains the
 * bytes and row padding. No VidMm allocation or implicit shadow copy. */
static HRESULT app_runos_addon_wddm_system_texture(D3DDDIARG_CREATERESOURCE *args)
{
    const D3DDDI_SURFACEINFO *s = args->pSurfList;
    app_runos_addon_wddm_surface data = {s->Width, s->Height, args->Format};
    app_runos_addon_wddm_resource *view;
    UINT columns = app_runos_addon_wddm_units(s->Width, args->Format);
    UINT rows = app_runos_addon_wddm_units(s->Height, args->Format);
    if (!args->Flags.Texture || args->Flags.SharedResource || args->Flags.RenderTarget ||
        args->Flags.Primary || args->Flags.ZBuffer || !app_runos_addon_wddm_texture_format(args->Format))
        return D3DERR_NOTAVAILABLE;
    if (!s->pSysMem || !columns || !rows || s->SysMemPitch > MAXDWORD / rows ||
        columns > s->SysMemPitch / app_runos_addon_wddm_block_bytes(args->Format)) return D3DERR_INVALIDCALL;
    view = app_runos_addon_wddm_view(args->hResource, &data);
    if (!view) return E_OUTOFMEMORY;
    view->data = (BYTE *)s->pSysMem;
    view->system_pitch = s->SysMemPitch;
    args->hResource = view;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_create_resource(HANDLE handle, D3DDDIARG_CREATERESOURCE *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_addon_wddm_resource *resource;
    app_runos_addon_wddm_surface data = {0};
    D3DDDI_ALLOCATIONINFO info = {0};
    D3DDDICB_ALLOCATE request = {0};
    HRESULT hr;
    if (args->Flags.SharedResource && !args->hResource) return D3DERR_INVALIDCALL;
    /* CreateResource reserves mip counts, sample type and refresh
     * outside their respective resource classes. */
    if (args->SurfCount != 1 || args->pSurfList->Depth > 1 ||
        ((args->Flags.Texture || args->Flags.CubeMap || args->Flags.Volume) && args->MipLevels > 1) ||
        ((args->Flags.RenderTarget || args->Flags.DecodeRenderTarget || args->Flags.VideoProcessRenderTarget) &&
            args->MultisampleType != D3DDDIMULTISAMPLE_NONE))
        return D3DERR_NOTAVAILABLE;
    if (args->Flags.VertexBuffer || args->Flags.IndexBuffer) return app_runos_addon_wddm_create_buffer(args);
    if (args->Format == D3DDDIFMT_L8 || app_runos_addon_wddm_compressed(args->Format)) {
        UINT required = args->Format == D3DDDIFMT_L8 ? APP_RUNOS_ADDON_WDDM_LUMA_ABI : APP_RUNOS_ADDON_WDDM_BC_ABI;
        if (device->abi < required || !args->Flags.Texture || args->Flags.Volume || args->Flags.CubeMap ||
            args->Flags.SharedResource || args->Flags.Primary || args->Flags.RenderTarget ||
            !app_runos_addon_wddm_aligned(args->pSurfList->Width | args->pSurfList->Height, args->Format))
            return D3DERR_NOTAVAILABLE;
    }
    if (args->Pool == D3DDDIPOOL_SYSTEMMEM) return app_runos_addon_wddm_system_texture(args);
    if (args->pSurfList->pSysMem) return D3DERR_NOTAVAILABLE;
    if (args->Flags.ZBuffer) {
        if (!app_runos_addon_wddm_depth_format(args->Format) ||
            (args->Format == D3DDDIFMT_D24S8 && device->abi < APP_RUNOS_ADDON_WDDM_STENCIL_ABI) ||
            args->Flags.SharedResource || args->Flags.Texture ||
            args->Flags.Primary || args->Flags.RenderTarget) return D3DERR_NOTAVAILABLE;
    } else if (!app_runos_addon_wddm_texture_format(args->Format))
        return D3DERR_NOTAVAILABLE;
    data.width = args->pSurfList->Width;
    data.height = args->pSurfList->Height;
    data.format = args->Format;
    data.shared = args->Flags.SharedResource;
    resource = app_runos_addon_wddm_view(args->hResource, &data);
    if (!resource) return E_OUTOFMEMORY;
    resource->dynamic_texture = args->Flags.Dynamic && args->Flags.Texture;
    info.pPrivateDriverData = &data;
    info.PrivateDriverDataSize = sizeof(data);
    resource->primary = args->Flags.Primary;
    info.Flags.Primary = args->Flags.Primary;
    if (args->Flags.Primary) {
        if (!args->Flags.MatchGdiPrimary) data.refresh = args->RefreshRate;
        info.VidPnSourceId = args->VidPnSourceId;
    }
    request.hResource = args->hResource;
    request.NumAllocations = 1;
    request.pAllocationInfo = &info;
    hr = device->callbacks.pfnAllocateCb(device->runtime, &request);
    if (FAILED(hr)) {
        HeapFree(GetProcessHeap(), 0, resource);
        return hr;
    }
    resource->allocation = info.hAllocation;
    args->hResource = resource;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_priority(HANDLE handle,
    const D3DDDIARG_SETPRIORITY *args)
{
    app_runos_addon_wddm_client *device = handle;
    const app_runos_addon_wddm_resource *resource = args->hResource;
    D3DDDICB_SETPRIORITY request = {NULL, 1, &resource->allocation, &args->Priority};
    if (resource->data) return E_INVALIDARG;
    return device->callbacks.pfnSetPriorityCb(device->runtime, &request);
}

static HRESULT APIENTRY app_runos_addon_wddm_residency(HANDLE handle,
    const D3DDDIARG_QUERYRESOURCERESIDENCY *args)
{
    app_runos_addon_wddm_client *device = handle;
    HRESULT result = S_OK;
    UINT i;
    for (i = 0; i < args->NumResources; ++i) {
        const app_runos_addon_wddm_resource *resource = args->pHandleList[i];
        D3DDDI_RESIDENCYSTATUS status;
        D3DDDICB_QUERYRESIDENCY request = {resource->runtime, 0, NULL, &status};
        HRESULT hr;
        /* CPU vertex/index data has no VidMm allocation. */
        if (resource->data) return E_INVALIDARG;
        if (!resource->runtime) {
            request.NumAllocations = 1;
            request.HandleList = &resource->allocation;
        }
        hr = device->callbacks.pfnQueryResidencyCb(device->runtime, &request);
        if (FAILED(hr)) return hr;
        if (status == D3DDDI_RESIDENCYSTATUS_NOTRESIDENT) return S_NOT_RESIDENT;
        if (status == D3DDDI_RESIDENCYSTATUS_RESIDENTINSHAREDMEMORY)
            result = S_RESIDENT_IN_SHARED_MEMORY;
    }
    return result;
}

static HRESULT APIENTRY app_runos_addon_wddm_destroy_resource(HANDLE handle, HANDLE value)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_addon_wddm_resource *resource = value;
    D3DDDICB_DEALLOCATE request = {0};
    UINT i;
    HRESULT hr;
    if (resource->data) {
        for (i = 0; i < ARRAYSIZE(device->stream); ++i)
            if (device->stream[i].buffer == resource)
                SecureZeroMemory(&device->stream[i], sizeof(device->stream[i]));
        if (device->index_buffer == resource) {
            device->index_buffer = NULL;
            device->indices = NULL;
        }
        HeapFree(GetProcessHeap(), 0, resource);
        return S_OK;
    }
    request.hResource = resource->runtime;
    if (!resource->runtime) {
        request.NumAllocations = 1;
        request.HandleList = &resource->allocation;
    }
    hr = device->callbacks.pfnDeallocateCb(device->runtime, &request);
    if (FAILED(hr)) return hr;
    if (device->target == resource) device->target = NULL;
    if (device->depth == resource) device->depth = NULL;
    for (i = 0; i < ARRAYSIZE(device->texture); ++i)
        if (device->texture[i] == resource) device->texture[i] = NULL;
    HeapFree(GetProcessHeap(), 0, resource);
    return S_OK;
}

/* DDI rectangles are pixels. Lock and upload address whole storage blocks. */
static BOOL app_runos_addon_wddm_region_valid(const app_runos_addon_wddm_resource *surface, const RECT *r)
{
    return app_runos_addon_wddm_valid_rect(r) &&
        (UINT)r->right <= surface->width && (UINT)r->bottom <= surface->height &&
        app_runos_addon_wddm_aligned(r->left | r->top | r->right | r->bottom, surface->format);
}

static HRESULT APIENTRY app_runos_addon_wddm_lock(HANDLE handle, D3DDDIARG_LOCK *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_addon_wddm_resource *resource = args->hResource;
    D3DDDICB_LOCK request = {0};
    HRESULT hr;
    if (args->SubResourceIndex || args->Flags.BoxValid || app_runos_addon_wddm_depth_format(resource->format))
        return D3DERR_INVALIDCALL;
    if (resource->system_pitch) return args->Flags.NotifyOnly ? S_OK : D3DERR_INVALIDCALL;
    if (resource->data) {
        UINT offset = args->Flags.RangeValid ? args->Range.Offset : 0;
        if (args->Flags.AreaValid || offset >= resource->width ||
            (args->Flags.RangeValid && args->Range.Size > resource->width - offset))
            return D3DERR_INVALIDCALL;
        args->pSurfData = resource->data + offset;
        return S_OK;
    }
    if (args->Flags.RangeValid || args->Flags.NotifyOnly || args->Flags.NoOverwrite)
        return D3DERR_INVALIDCALL;
    if (args->Flags.AreaValid && !app_runos_addon_wddm_region_valid(resource, &args->Area))
        return D3DERR_INVALIDCALL;
    request.hAllocation = resource->allocation;
    request.Flags.LockEntire = 1;
    if (args->Flags.Discard) {
        if (!resource->dynamic_texture || args->Flags.ReadOnly ||
            (args->Flags.AreaValid && (args->Area.left || args->Area.top ||
            (UINT)args->Area.right != resource->width || (UINT)args->Area.bottom != resource->height)))
            return D3DERR_INVALIDCALL;
        /* Each draw submits immediately. No pending command references
         * the old instance, so VidMm can reuse it or return a new one. */
        request.Flags.Discard = 1;
        request.Flags.NoExistingReference = 1;
    }
    request.Flags.ReadOnly = args->Flags.ReadOnly;
    request.Flags.WriteOnly = args->Flags.WriteOnly;
    request.Flags.DonotWait = args->Flags.DoNotWait;
    hr = device->callbacks.pfnLockCb(device->runtime, &request);
    if (FAILED(hr)) return hr;
    resource->allocation = request.hAllocation;
    args->Pitch = app_runos_addon_wddm_pitch(resource->width, resource->format);
    args->SlicePitch = app_runos_addon_wddm_units(resource->height, resource->format) * args->Pitch;
    args->pSurfData = request.pData;
    if (args->Flags.AreaValid)
        args->pSurfData = (BYTE *)request.pData +
            app_runos_addon_wddm_byte_offset(args->Area.left, args->Area.top, args->Pitch, resource->format);
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_unlock(HANDLE handle, const D3DDDIARG_UNLOCK *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_addon_wddm_resource *resource = args->hResource;
    D3DDDICB_UNLOCK request = {1, &resource->allocation};
    if (args->SubResourceIndex) return D3DERR_INVALIDCALL;
    if (resource->data) return S_OK;
    if (args->Flags.Value) return D3DERR_INVALIDCALL;
    return device->callbacks.pfnUnlockCb(device->runtime, &request);
}
