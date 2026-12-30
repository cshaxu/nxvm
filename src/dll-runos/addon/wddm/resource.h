/* One linear allocation per resource. The runtime owns the allocation
 * handle, the UMD keeps only its geometry and the returned kernel ID. */
typedef struct dll_runos_addon_wddm_resource {
    HANDLE runtime;
    D3DKMT_HANDLE allocation;
    UINT width, height, levels, faces, volume_depth, pages;
    const D3DDDI_SURFACEINFO *system;
    D3DDDIFORMAT format;
    BYTE *data;
    BOOL dynamic_texture, primary, autogen;
} dll_runos_addon_wddm_resource;

/* A fullscreen chain has one equal-sized allocation per page. A texture
 * instead packs every face and level into its single allocation. */
enum { DLL_RUNOS_ADDON_WDDM_PAGES = 1 + D3DPRESENT_BACK_BUFFERS_MAX_EX };

static dll_runos_addon_wddm_resource *dll_runos_addon_wddm_page(HANDLE handle, UINT index)
{
    dll_runos_addon_wddm_resource *resource = handle;
    if (!index) return resource;
    return resource && index < resource->pages ? resource + index : NULL;
}

static dll_runos_addon_wddm_resource *dll_runos_addon_wddm_subresource(HANDLE handle, UINT *index)
{
    dll_runos_addon_wddm_resource *resource = handle;
    UINT page = *index;
    if (resource->pages <= 1) return resource;
    *index = 0;
    return dll_runos_addon_wddm_page(handle, page);
}

typedef struct dll_runos_addon_wddm_stream {
    const BYTE *data;
    const dll_runos_addon_wddm_resource *buffer;
    UINT available, stride;
} dll_runos_addon_wddm_stream;

typedef struct dll_runos_addon_wddm_layout_data {
    D3DDDIVERTEXELEMENT fields[DLL_RUNOS_ADDON_WDDM_VERTEX_INPUTS + 1];
    dll_runos_addon_wddm_program_data *screen;
} dll_runos_addon_wddm_layout_data;

typedef struct dll_runos_addon_wddm_client {
    HANDLE runtime;
    D3DDDI_DEVICECALLBACKS callbacks;
    D3DDDICB_CREATECONTEXT context;
    UINT draws, used, allocations;
    UINT copy_operation;
    UINT last_offset, last_width;
    dll_runos_addon_wddm_resource *target, *depth, *texture[DLL_RUNOS_BOARD_SAMPLERS];
    FLOAT depth_bias, slope_bias;
    BOOL depth_enabled;
    BYTE abi, alpha_source, alpha_destination, alpha_operation;
    dll_runos_board_stencil stencil;
    dll_runos_board_texture sampler[DLL_RUNOS_BOARD_SAMPLERS];
    dll_runos_addon_wddm_program_data *vertex, *pixel;
    BYTE stage[DLL_RUNOS_ADDON_WDDM_STAGES][D3DDDITSS_ALPHAARG2 + 1];
    const dll_runos_addon_wddm_layout_data *declaration;
    dll_runos_addon_wddm_stream stream[DLL_RUNOS_ADDON_WDDM_STREAMS];
    const BYTE *indices;
    const dll_runos_addon_wddm_resource *index_buffer;
    UINT index_size;
    UINT vs_bool;
    INT vs_int[DLL_RUNOS_ADDON_WDDM_INTS][4];
    UINT vs_constants[DLL_RUNOS_ADDON_WDDM_VS_CONSTANTS][4];
    UINT ps_constants[DLL_RUNOS_ADDON_WDDM_PS_CONSTANTS][4];
    UINT fog_rgb, blend_factor;
    dll_runos_board_draw_state state;
} dll_runos_addon_wddm_client;

static HRESULT APIENTRY dll_runos_addon_wddm_flush(HANDLE handle);

static dll_runos_addon_wddm_resource *dll_runos_addon_wddm_view(HANDLE runtime,
    const dll_runos_addon_wddm_surface *data, const D3DDDI_SURFACEINFO *system, UINT pages)
{
    UINT levels = data->extra_levels + 1u, faces = data->cube ? DLL_RUNOS_BOARD_CUBE_FACES : 1;
    UINT bytes = system ? faces * levels * sizeof(*system) : 0;
    dll_runos_addon_wddm_resource *resource = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*resource) * pages + bytes);
    if (!resource) return NULL;
    resource->runtime = runtime;
    resource->pages = pages;
    resource->width = data->width;
    resource->height = data->height;
    resource->format = data->format;
    resource->levels = levels;
    resource->faces = faces;
    resource->volume_depth = data->volume_depth;
    if (system) {
        __movsb((BYTE *)(resource + 1), (const BYTE *)system, bytes);
        resource->system = (const D3DDDI_SURFACEINFO *)(resource + 1);
        resource->data = (BYTE *)system->pSysMem;
    }
    return resource;
}

static HRESULT APIENTRY dll_runos_addon_wddm_open_resource(HANDLE handle, D3DDDIARG_OPENRESOURCE *args)
{
    const D3DDDI_OPENALLOCATIONINFO *info = args->pOpenAllocationInfo;
    const dll_runos_addon_wddm_surface *data;
    dll_runos_addon_wddm_resource *resource;
    UNREFERENCED_PARAMETER(handle);
    if (args->NumAllocations != 1 || info->PrivateDriverDataSize != sizeof(*data))
        return D3DERR_NOTAVAILABLE;
    data = info->pPrivateDriverData;
    if (!dll_runos_addon_wddm_surface_format(data->format) || data->extra_levels || data->cube || data->volume_depth)
        return D3DERR_NOTAVAILABLE;
    resource = dll_runos_addon_wddm_view(args->hResource, data, NULL, 1);
    if (!resource) return E_OUTOFMEMORY;
    /* The runtime identifies a fullscreen shared primary on this open.
     * Neither flag changes the backing allocation or selects scanout. */
    resource->primary = args->Flags.Fullscreen;
    if (args->Flags.AlphaOverride) resource->format = D3DDDIFMT_X8R8G8B8;
    resource->allocation = info->hAllocation;
    args->hResource = resource;
    return S_OK;
}

/* Draw resolves indices and copies vertices into the submission. No GPU
 * address or outstanding fence ever refers back to either buffer. */
static HRESULT dll_runos_addon_wddm_create_buffer(D3DDDIARG_CREATERESOURCE *args)
{
    const D3DDDI_SURFACEINFO *surface = args->pSurfList;
    dll_runos_addon_wddm_resource *buffer;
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
    buffer->levels = buffer->faces = 1;
    buffer->format = args->Format;
    buffer->data = surface->pSysMem ? (BYTE *)surface->pSysMem : (BYTE *)(buffer + 1);
    args->hResource = buffer;
    return S_OK;
}

/* All mip levels share one allocation. The runtime owns system texels,
 * but its per-level descriptor list is valid only during creation. */
static HRESULT dll_runos_addon_wddm_levels(const D3DDDIARG_CREATERESOURCE *args, BYTE abi, UINT levels)
{
    const D3DDDI_SURFACEINFO *top = args->pSurfList;
    UINT depth = args->Flags.Volume ? top->Depth : 0;
    UINT i;
    if (!top->Width || !top->Height) return D3DERR_INVALIDCALL;
    if (args->Flags.Volume && (abi < DLL_RUNOS_ADDON_WDDM_VOLUME_ABI || !depth ||
        top->Width > DLL_RUNOS_BOARD_VOLUME_LIMIT || top->Height > DLL_RUNOS_BOARD_VOLUME_LIMIT ||
        depth > DLL_RUNOS_BOARD_VOLUME_LIMIT)) return D3DERR_NOTAVAILABLE;
    if (args->Flags.CubeMap && (abi < DLL_RUNOS_ADDON_WDDM_CUBE_ABI || top->Width != top->Height))
        return D3DERR_NOTAVAILABLE;
    if (levels > 1 && (abi < DLL_RUNOS_ADDON_WDDM_MIP_ABI ||
        levels > dll_runos_addon_wddm_level_count(top->Width | depth, top->Height) || levels > 16))
        return D3DERR_NOTAVAILABLE;
    for (i = 0; i < args->SurfCount; ++i) {
        const D3DDDI_SURFACEINFO *s = top + i;
        UINT level = i % levels;
        if ((depth && s->Depth != dll_runos_addon_wddm_extent(depth, level)) ||
            s->Width != dll_runos_addon_wddm_extent(top->Width, level) ||
            s->Height != dll_runos_addon_wddm_extent(top->Height, level)) return D3DERR_INVALIDCALL;
        if (args->Pool == D3DDDIPOOL_SYSTEMMEM) {
            UINT columns = dll_runos_addon_wddm_units(s->Width, args->Format);
            UINT rows = dll_runos_addon_wddm_units(s->Height, args->Format);
            if (!s->pSysMem || s->SysMemPitch > MAXDWORD / rows ||
                columns > s->SysMemPitch / dll_runos_addon_wddm_block_bytes(args->Format)) return D3DERR_INVALIDCALL;
            if (depth && (s->SysMemSlicePitch < rows * s->SysMemPitch ||
                s->SysMemSlicePitch > MAXDWORD / s->Depth)) return D3DERR_INVALIDCALL;
        } else if (s->pSysMem) return D3DERR_NOTAVAILABLE;
    }
    return S_OK;
}

static BOOL dll_runos_addon_wddm_surface_supported(const D3DDDIARG_CREATERESOURCE *args, BYTE abi)
{
    const D3DDDI_RESOURCEFLAGS flags = args->Flags;
    BOOL compressed = dll_runos_addon_wddm_compressed(args->Format);
    BOOL vector = dll_runos_addon_wddm_signed_format(args->Format);
    if (flags.AutogenMipmap)
        return abi >= DLL_RUNOS_ADDON_WDDM_OUTPUT_ABI && (flags.Texture || flags.CubeMap) &&
            !flags.Volume && !flags.ZBuffer && !flags.SharedResource && !flags.Primary &&
            !(flags.CubeMap && flags.RenderTarget) && args->Pool != D3DDDIPOOL_SYSTEMMEM &&
            dll_runos_addon_wddm_surface_format(args->Format);
    if (abi < DLL_RUNOS_ADDON_WDDM_FORMAT_ABI &&
        (vector || args->Format == D3DDDIFMT_DXT2 || args->Format == D3DDDIFMT_DXT4)) return FALSE;
    if (args->Format == D3DDDIFMT_V16U16 && abi < DLL_RUNOS_ADDON_WDDM_RG16_ABI) return FALSE;
    if (flags.CubeMap && vector && args->Format != D3DDDIFMT_Q8W8V8U8) return FALSE;
    if (flags.Volume && (flags.CubeMap || flags.ZBuffer || compressed || vector)) return FALSE;
    if (flags.ZBuffer)
        return args->Pool != D3DDDIPOOL_SYSTEMMEM && !flags.SharedResource && !flags.Texture && !flags.CubeMap &&
            !flags.Primary && !flags.RenderTarget && dll_runos_addon_wddm_depth_format(args->Format) &&
            (args->Format != D3DDDIFMT_D24S8 || abi >= DLL_RUNOS_ADDON_WDDM_STENCIL_ABI);
    if (compressed && (abi < DLL_RUNOS_ADDON_WDDM_BC_ABI ||
        !dll_runos_addon_wddm_aligned(args->pSurfList->Width | args->pSurfList->Height, args->Format)))
        return FALSE;
    if (args->Format == D3DDDIFMT_L8 && abi < DLL_RUNOS_ADDON_WDDM_LUMA_ABI) return FALSE;
    if (args->Pool == D3DDDIPOOL_SYSTEMMEM && (flags.SharedResource || flags.Primary || flags.RenderTarget))
        return FALSE;
    if (args->Format == D3DDDIFMT_R5G6B5)
        return abi >= DLL_RUNOS_ADDON_WDDM_RGB565_ABI && args->SurfCount == 1 &&
            !flags.SharedResource && !flags.RenderTarget && !flags.Texture && !flags.CubeMap &&
            !flags.Volume && !flags.DecodeRenderTarget && !flags.VideoProcessRenderTarget;
    if ((args->SurfCount > 1 && !flags.Primary) || flags.Volume ||
        compressed || vector || args->Format == D3DDDIFMT_L8)
        return (flags.Texture || flags.CubeMap || flags.Volume) && !flags.SharedResource && !flags.Primary && !flags.RenderTarget &&
            dll_runos_addon_wddm_texture_format(args->Format);
    return dll_runos_addon_wddm_surface_format(args->Format);
}

static void dll_runos_addon_wddm_handles(const dll_runos_addon_wddm_resource *resource,
    UINT count, D3DKMT_HANDLE *handles)
{
    UINT i;
    for (i = 0; i < count; ++i) handles[i] = resource[i].allocation;
}

static HRESULT dll_runos_addon_wddm_release_pages(dll_runos_addon_wddm_client *device,
    const dll_runos_addon_wddm_resource *resource, UINT count)
{
    D3DKMT_HANDLE handles[DLL_RUNOS_ADDON_WDDM_PAGES];
    D3DDDICB_DEALLOCATE request = {resource->runtime};
    if (!resource->runtime) {
        dll_runos_addon_wddm_handles(resource, count, handles);
        request.NumAllocations = count;
        request.HandleList = handles;
    }
    return device->callbacks.pfnDeallocateCb(device->runtime, &request);
}

static HRESULT dll_runos_addon_wddm_allocate_pages(dll_runos_addon_wddm_client *device,
    dll_runos_addon_wddm_resource *resource, const D3DDDIARG_CREATERESOURCE *args,
    dll_runos_addon_wddm_surface *data)
{
    UINT i;
    resource->primary = args->Flags.Primary;
    if (resource->primary && !args->Flags.MatchGdiPrimary) data->refresh = args->RefreshRate;
    for (i = 0; i < resource->pages; ++i) {
        D3DDDI_ALLOCATIONINFO info = {0};
        D3DDDICB_ALLOCATE request = {0};
        HRESULT hr;
        info.pPrivateDriverData = data;
        info.PrivateDriverDataSize = sizeof(*data);
        info.Flags.Primary = args->Flags.Primary;
        if (resource->primary) info.VidPnSourceId = args->VidPnSourceId;
        request.hResource = resource->runtime;
        request.NumAllocations = 1;
        request.pAllocationInfo = &info;
        hr = device->callbacks.pfnAllocateCb(device->runtime, &request);
        if (FAILED(hr)) {
            if (i) dll_runos_addon_wddm_release_pages(device, resource, i);
            return hr;
        }
        if (i) {
            resource[i] = *resource;
            resource[i].pages = 1;
        }
        resource[i].allocation = info.hAllocation;
    }
    return S_OK;
}

static HRESULT APIENTRY dll_runos_addon_wddm_create_resource(HANDLE handle, D3DDDIARG_CREATERESOURCE *args)
{
    dll_runos_addon_wddm_client *device = handle;
    dll_runos_addon_wddm_resource *resource;
    dll_runos_addon_wddm_surface data = {0};
    UINT pages = args->Flags.Primary ? args->SurfCount : 1;
    UINT faces = args->Flags.CubeMap ? DLL_RUNOS_BOARD_CUBE_FACES : 1;
    UINT levels = pages > 1 ? 1 : args->SurfCount / faces;
    BOOL texture = args->Flags.Texture || args->Flags.CubeMap || args->Flags.Volume;
    HRESULT hr;
    if (args->Flags.SharedResource && !args->hResource) return D3DERR_INVALIDCALL;
    /* CreateResource reserves mip counts, sample type and refresh
     * outside their respective resource classes. */
    if (pages > 1 && (pages > DLL_RUNOS_ADDON_WDDM_PAGES || texture || args->Flags.SharedResource ||
        !args->Flags.RenderTarget || args->Flags.VertexBuffer || args->Flags.IndexBuffer))
        return D3DERR_NOTAVAILABLE;
    if (!levels || args->SurfCount != faces * levels * pages || (!args->Flags.Volume && args->pSurfList->Depth > 1) ||
        (args->Flags.AutogenMipmap && levels != 1) || (texture && args->MipLevels > levels) ||
        ((args->Flags.RenderTarget || args->Flags.DecodeRenderTarget || args->Flags.VideoProcessRenderTarget) &&
            args->MultisampleType != D3DDDIMULTISAMPLE_NONE))
        return D3DERR_NOTAVAILABLE;
    if (args->SurfCount > pages && (!texture || args->MipLevels != levels)) return D3DERR_NOTAVAILABLE;
    if (args->Flags.VertexBuffer || args->Flags.IndexBuffer)
        return texture ? D3DERR_NOTAVAILABLE : dll_runos_addon_wddm_create_buffer(args);
    if (!dll_runos_addon_wddm_surface_supported(args, device->abi)) return D3DERR_NOTAVAILABLE;
    hr = dll_runos_addon_wddm_levels(args, device->abi, levels);
    if (FAILED(hr)) return hr;
    data.width = args->pSurfList->Width;
    data.height = args->pSurfList->Height;
    data.format = args->Format;
    data.shared = args->Flags.SharedResource;
    data.cube = args->Flags.CubeMap;
    if (args->Flags.Volume) data.volume_depth = (USHORT)args->pSurfList->Depth;
    data.extra_levels = (USHORT)(levels - 1);
    resource = dll_runos_addon_wddm_view(pages > 1 ? NULL : args->hResource, &data,
        args->Pool == D3DDDIPOOL_SYSTEMMEM ? args->pSurfList : NULL, pages);
    if (!resource) return E_OUTOFMEMORY;
    if (resource->system) {
        args->hResource = resource;
        return S_OK;
    }
    resource->dynamic_texture = args->Flags.Dynamic && texture;
    resource->autogen = args->Flags.AutogenMipmap;
    hr = dll_runos_addon_wddm_allocate_pages(device, resource, args, &data);
    if (FAILED(hr)) {
        HeapFree(GetProcessHeap(), 0, resource);
        return hr;
    }
    args->hResource = resource;
    return S_OK;
}

/* Only the top level is visible to D3D9. The host generates the linear
 * chain when the draw binds this allocation, after all top-level writes. */
static HRESULT APIENTRY dll_runos_addon_wddm_generate_mips(HANDLE handle,
    const D3DDDIARG_GENERATEMIPSUBLEVELS *args)
{
    const dll_runos_addon_wddm_resource *resource = args->hResource;
    UNREFERENCED_PARAMETER(handle);
    if (!resource->autogen) return D3DERR_INVALIDCALL;
    return args->Filter == D3DDDITEXF_LINEAR ? S_OK : D3DERR_NOTAVAILABLE;
}

static HRESULT APIENTRY dll_runos_addon_wddm_priority(HANDLE handle,
    const D3DDDIARG_SETPRIORITY *args)
{
    dll_runos_addon_wddm_client *device = handle;
    const dll_runos_addon_wddm_resource *resource = args->hResource;
    D3DKMT_HANDLE handles[DLL_RUNOS_ADDON_WDDM_PAGES];
    UINT priorities[DLL_RUNOS_ADDON_WDDM_PAGES], i;
    D3DDDICB_SETPRIORITY request = {NULL, resource->pages, handles, priorities};
    if (resource->data) return E_INVALIDARG;
    dll_runos_addon_wddm_handles(resource, resource->pages, handles);
    for (i = 0; i < resource->pages; ++i) priorities[i] = args->Priority;
    return device->callbacks.pfnSetPriorityCb(device->runtime, &request);
}

static HRESULT APIENTRY dll_runos_addon_wddm_residency(HANDLE handle,
    const D3DDDIARG_QUERYRESOURCERESIDENCY *args)
{
    dll_runos_addon_wddm_client *device = handle;
    HRESULT result = S_OK;
    UINT i;
    for (i = 0; i < args->NumResources; ++i) {
        const dll_runos_addon_wddm_resource *resource = args->pHandleList[i];
        D3DKMT_HANDLE handles[DLL_RUNOS_ADDON_WDDM_PAGES];
        D3DDDI_RESIDENCYSTATUS status[DLL_RUNOS_ADDON_WDDM_PAGES];
        D3DDDICB_QUERYRESIDENCY request = {resource->runtime, 0, NULL, status};
        UINT j;
        HRESULT hr;
        /* CPU vertex/index data has no VidMm allocation. */
        if (resource->data) return E_INVALIDARG;
        if (!resource->runtime) {
            dll_runos_addon_wddm_handles(resource, resource->pages, handles);
            request.NumAllocations = resource->pages;
            request.HandleList = handles;
        }
        hr = device->callbacks.pfnQueryResidencyCb(device->runtime, &request);
        if (FAILED(hr)) return hr;
        for (j = 0; j < resource->pages; ++j) {
            if (status[j] == D3DDDI_RESIDENCYSTATUS_NOTRESIDENT) return S_NOT_RESIDENT;
            if (status[j] == D3DDDI_RESIDENCYSTATUS_RESIDENTINSHAREDMEMORY)
                result = S_RESIDENT_IN_SHARED_MEMORY;
        }
    }
    return result;
}

static HRESULT APIENTRY dll_runos_addon_wddm_destroy_resource(HANDLE handle, HANDLE value)
{
    dll_runos_addon_wddm_client *device = handle;
    dll_runos_addon_wddm_resource *resource = value;
    UINT i;
    HRESULT hr = dll_runos_addon_wddm_flush(device);
    if (FAILED(hr)) return hr;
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
    hr = dll_runos_addon_wddm_release_pages(device, resource, resource->pages);
    if (FAILED(hr)) return hr;
    for (i = 0; i < resource->pages; ++i)
        if (device->target == resource + i) device->target = NULL;
    if (device->depth == resource) device->depth = NULL;
    for (i = 0; i < ARRAYSIZE(device->texture); ++i)
        if (device->texture[i] == resource) device->texture[i] = NULL;
    HeapFree(GetProcessHeap(), 0, resource);
    return S_OK;
}

/* DDI rectangles are pixels. Lock and upload address whole storage blocks. */
static BOOL dll_runos_addon_wddm_region_valid(const dll_runos_addon_wddm_resource *surface, UINT index, const RECT *r)
{
    UINT width, height, level;
    if (index >= surface->faces * surface->levels || !dll_runos_addon_wddm_valid_rect(r)) return FALSE;
    level = index % surface->levels;
    width = dll_runos_addon_wddm_extent(surface->width, level);
    height = dll_runos_addon_wddm_extent(surface->height, level);
    if ((UINT)r->right > width || (UINT)r->bottom > height) return FALSE;
    if (!r->left && !r->top && (UINT)r->right == width && (UINT)r->bottom == height) return TRUE;
    return dll_runos_addon_wddm_aligned(r->left | r->top | r->right | r->bottom, surface->format);
}

static BOOL dll_runos_addon_wddm_box_valid(const dll_runos_addon_wddm_resource *surface, UINT level,
    const D3DDDIBOX *box)
{
    return surface->volume_depth && level < surface->levels &&
        box->Left < box->Right && box->Right <= dll_runos_addon_wddm_extent(surface->width, level) &&
        box->Top < box->Bottom && box->Bottom <= dll_runos_addon_wddm_extent(surface->height, level) &&
        box->Front < box->Back && box->Back <= dll_runos_addon_wddm_extent(surface->volume_depth, level);
}

static HRESULT APIENTRY dll_runos_addon_wddm_lock(HANDLE handle, D3DDDIARG_LOCK *args)
{
    dll_runos_addon_wddm_client *device = handle;
    D3DDDICB_LOCK request = {0};
    HRESULT hr;
    UINT index = args->SubResourceIndex, level;
    dll_runos_addon_wddm_resource *resource = dll_runos_addon_wddm_subresource(args->hResource, &index);
    if (!resource || index >= resource->faces * resource->levels || dll_runos_addon_wddm_depth_format(resource->format) ||
        (args->Flags.BoxValid && !dll_runos_addon_wddm_box_valid(resource, index, &args->Box)) ||
        (resource->volume_depth && args->Flags.AreaValid))
        return D3DERR_INVALIDCALL;
    if (resource->system) return args->Flags.NotifyOnly ? S_OK : D3DERR_INVALIDCALL;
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
    if (args->Flags.AreaValid && !dll_runos_addon_wddm_region_valid(resource, index, &args->Area))
        return D3DERR_INVALIDCALL;
    level = index % resource->levels;
    request.hAllocation = resource->allocation;
    request.Flags.LockEntire = 1;
    if (args->Flags.Discard) {
        if (level || !resource->dynamic_texture || args->Flags.ReadOnly ||
            (args->Flags.BoxValid && (args->Box.Left || args->Box.Top || args->Box.Front ||
            args->Box.Right != resource->width || args->Box.Bottom != resource->height ||
            args->Box.Back != resource->volume_depth)) ||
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
    hr = dll_runos_addon_wddm_flush(device);
    if (FAILED(hr)) return hr;
    hr = device->callbacks.pfnLockCb(device->runtime, &request);
    if (FAILED(hr)) return hr;
    resource->allocation = request.hAllocation;
    args->Pitch = dll_runos_addon_wddm_pitch(dll_runos_addon_wddm_extent(resource->width, level), resource->format);
    args->SlicePitch = dll_runos_addon_wddm_units(dll_runos_addon_wddm_extent(resource->height, level),
        resource->format) * args->Pitch;
    args->pSurfData = (BYTE *)request.pData + (resource->volume_depth ?
        dll_runos_addon_wddm_volume_offset(resource->width, resource->height, resource->volume_depth,
            resource->format, index) :
        dll_runos_addon_wddm_subresource_offset(resource->width, resource->height, resource->format,
            resource->levels, index));
    if (args->Flags.BoxValid)
        args->pSurfData = (BYTE *)args->pSurfData + args->Box.Front * args->SlicePitch +
            dll_runos_addon_wddm_byte_offset(args->Box.Left, args->Box.Top, args->Pitch, resource->format);
    if (args->Flags.AreaValid)
        args->pSurfData = (BYTE *)args->pSurfData +
            dll_runos_addon_wddm_byte_offset(args->Area.left, args->Area.top, args->Pitch, resource->format);
    return S_OK;
}

static HRESULT APIENTRY dll_runos_addon_wddm_unlock(HANDLE handle, const D3DDDIARG_UNLOCK *args)
{
    dll_runos_addon_wddm_client *device = handle;
    UINT index = args->SubResourceIndex;
    dll_runos_addon_wddm_resource *resource = dll_runos_addon_wddm_subresource(args->hResource, &index);
    D3DDDICB_UNLOCK request = {1, NULL};
    if (!resource || index >= resource->faces * resource->levels) return D3DERR_INVALIDCALL;
    request.phAllocations = &resource->allocation;
    if (resource->data) return S_OK;
    if (args->Flags.Value) return D3DERR_INVALIDCALL;
    { HRESULT hr = dll_runos_addon_wddm_flush(device); if (FAILED(hr)) return hr; }
    return device->callbacks.pfnUnlockCb(device->runtime, &request);
}
