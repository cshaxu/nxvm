/* One linear allocation per resource. The runtime owns the allocation
 * handle, the UMD keeps only its geometry and the returned kernel ID. */
typedef struct app_runos_addon_wddm_resource {
    HANDLE runtime;
    D3DKMT_HANDLE allocation;
    UINT width, height;
    BYTE *vertices;
} app_runos_addon_wddm_resource;

/* Serialized with each draw, in D3D9 enumeration order. */
typedef struct app_runos_addon_wddm_state {
    BYTE source, destination, operation, write_mask;
    BYTE cull, clip, blend, reserved;
    BYTE address_u, address_v, min_filter, mag_filter;
    RECT scissor;
    D3DDDIARG_VIEWPORTINFO viewport;
    D3DDDIARG_ZRANGE depth;
    UINT padding[3];
} app_runos_addon_wddm_state;

typedef struct app_runos_addon_wddm_client {
    HANDLE runtime;
    const D3DDDI_DEVICECALLBACKS *callbacks;
    D3DDDICB_CREATECONTEXT context;
    app_runos_addon_wddm_resource *target, *texture;
    app_runos_addon_wddm_program_data *vertex, *pixel;
    const D3DDDIVERTEXELEMENT *declaration;
    const BYTE *stream;
    const app_runos_addon_wddm_resource *buffer;
    UINT available;
    UINT stride;
    const BYTE *indices;
    UINT index_size;
    UINT constants[2][32][4];
    app_runos_addon_wddm_state state;
} app_runos_addon_wddm_client;

static app_runos_addon_wddm_resource *app_runos_addon_wddm_view(HANDLE runtime,
    const app_runos_addon_wddm_surface *data)
{
    app_runos_addon_wddm_resource *resource = HeapAlloc(GetProcessHeap(), 0, sizeof(*resource));
    if (!resource) return NULL;
    resource->runtime = runtime;
    resource->width = data->width;
    resource->height = data->height;
    resource->vertices = NULL;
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
    if (data->format != D3DDDIFMT_A8R8G8B8 && data->format != D3DDDIFMT_X8R8G8B8)
        return D3DERR_NOTAVAILABLE;
    resource = app_runos_addon_wddm_view(args->hResource, data);
    if (!resource) return E_OUTOFMEMORY;
    resource->allocation = info->hAllocation;
    args->hResource = resource;
    return S_OK;
}

/* Draw copies the referenced vertices into the submission. No GPU
 * address or outstanding fence ever refers back to this storage. */
static HRESULT app_runos_addon_wddm_create_vertices(D3DDDIARG_CREATERESOURCE *args)
{
    const D3DDDI_SURFACEINFO *surface = args->pSurfList;
    app_runos_addon_wddm_resource *buffer;
    UINT bytes = surface->Width;
    if (args->Format != D3DDDIFMT_VERTEXDATA || args->Flags.SharedResource ||
        !bytes || bytes > MAXDWORD - sizeof(*buffer)) return D3DERR_NOTAVAILABLE;
    buffer = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY,
        sizeof(*buffer) + (surface->pSysMem ? 0 : bytes));
    if (!buffer) return E_OUTOFMEMORY;
    buffer->width = bytes;
    buffer->vertices = surface->pSysMem ? (BYTE *)surface->pSysMem : (BYTE *)(buffer + 1);
    args->hResource = buffer;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_create_resource(HANDLE handle, D3DDDIARG_CREATERESOURCE *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_addon_wddm_resource *resource;
    app_runos_addon_wddm_surface data;
    D3DDDI_ALLOCATIONINFO info = {0};
    D3DDDICB_ALLOCATE request = {0};
    HRESULT hr;
    if (args->SurfCount != 1 || args->MipLevels > 1 ||
        args->MultisampleType != D3DDDIMULTISAMPLE_NONE || args->pSurfList->Depth > 1)
        return D3DERR_NOTAVAILABLE;
    if (args->Flags.VertexBuffer) return app_runos_addon_wddm_create_vertices(args);
    if (args->Pool == D3DDDIPOOL_SYSTEMMEM || args->pSurfList->pSysMem ||
        (args->Format != D3DDDIFMT_A8R8G8B8 && args->Format != D3DDDIFMT_X8R8G8B8))
        return D3DERR_NOTAVAILABLE;
    data.width = args->pSurfList->Width;
    data.height = args->pSurfList->Height;
    data.format = args->Format;
    data.refresh = args->RefreshRate;
    resource = app_runos_addon_wddm_view(args->hResource, &data);
    if (!resource) return E_OUTOFMEMORY;
    info.pPrivateDriverData = &data;
    info.PrivateDriverDataSize = sizeof(data);
    info.Flags.Primary = args->Flags.Primary;
    info.VidPnSourceId = args->VidPnSourceId;
    request.hResource = args->hResource;
    request.NumAllocations = 1;
    request.pAllocationInfo = &info;
    hr = device->callbacks->pfnAllocateCb(device->runtime, &request);
    if (FAILED(hr)) {
        HeapFree(GetProcessHeap(), 0, resource);
        return hr;
    }
    resource->allocation = info.hAllocation;
    args->hResource = resource;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_destroy_resource(HANDLE handle, HANDLE value)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_addon_wddm_resource *resource = value;
    D3DDDICB_DEALLOCATE request = {0};
    HRESULT hr;
    if (resource->vertices) {
        if (device->buffer == resource) {
            device->buffer = NULL;
            device->stream = NULL;
        }
        HeapFree(GetProcessHeap(), 0, resource);
        return S_OK;
    }
    request.hResource = resource->runtime;
    if (!resource->runtime) {
        request.NumAllocations = 1;
        request.HandleList = &resource->allocation;
    }
    hr = device->callbacks->pfnDeallocateCb(device->runtime, &request);
    if (FAILED(hr)) return hr;
    if (device->target == resource) device->target = NULL;
    if (device->texture == resource) device->texture = NULL;
    HeapFree(GetProcessHeap(), 0, resource);
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_lock(HANDLE handle, D3DDDIARG_LOCK *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_addon_wddm_resource *resource = args->hResource;
    D3DDDICB_LOCK request = {0};
    HRESULT hr;
    if (args->SubResourceIndex || args->Flags.BoxValid) return D3DERR_INVALIDCALL;
    if (resource->vertices) {
        UINT offset = args->Flags.RangeValid ? args->Range.Offset : 0;
        if (args->Flags.AreaValid || offset >= resource->width ||
            (args->Flags.RangeValid && args->Range.Size > resource->width - offset))
            return D3DERR_INVALIDCALL;
        args->pSurfData = resource->vertices + offset;
        return S_OK;
    }
    if (args->Flags.RangeValid || args->Flags.NotifyOnly || args->Flags.Discard)
        return D3DERR_INVALIDCALL;
    if (args->Flags.AreaValid && (args->Area.left < 0 || args->Area.top < 0 ||
        args->Area.right <= args->Area.left || args->Area.bottom <= args->Area.top ||
        (UINT)args->Area.right > resource->width || (UINT)args->Area.bottom > resource->height))
        return D3DERR_INVALIDCALL;
    request.hAllocation = resource->allocation;
    request.Flags.LockEntire = 1;
    request.Flags.ReadOnly = args->Flags.ReadOnly;
    request.Flags.WriteOnly = args->Flags.WriteOnly;
    request.Flags.DonotWait = args->Flags.DoNotWait;
    hr = device->callbacks->pfnLockCb(device->runtime, &request);
    if (FAILED(hr)) return hr;
    args->Pitch = resource->width * 4;
    args->SlicePitch = resource->height * args->Pitch;
    args->pSurfData = request.pData;
    if (args->Flags.AreaValid)
        args->pSurfData = (BYTE *)request.pData + args->Area.top * args->Pitch + args->Area.left * 4u;
    return S_OK;
}

static HRESULT APIENTRY app_runos_addon_wddm_unlock(HANDLE handle, const D3DDDIARG_UNLOCK *args)
{
    app_runos_addon_wddm_client *device = handle;
    app_runos_addon_wddm_resource *resource = args->hResource;
    D3DDDICB_UNLOCK request = {1, &resource->allocation};
    if (args->SubResourceIndex) return D3DERR_INVALIDCALL;
    if (resource->vertices) return S_OK;
    if (args->Flags.Value) return D3DERR_INVALIDCALL;
    return device->callbacks->pfnUnlockCb(device->runtime, &request);
}
