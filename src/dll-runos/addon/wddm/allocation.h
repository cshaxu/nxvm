static NTSTATUS dll_runos_addon_wddm_standard(HANDLE context,
    DXGKARG_GETSTANDARDALLOCATIONDRIVERDATA *args)
{
    dll_runos_addon_wddm_surface surface = {0};
    UNREFERENCED_PARAMETER(context);
    args->ResourcePrivateDriverDataSize = 0;
    if (!args->pAllocationPrivateDriverData) {
        args->AllocationPrivateDriverDataSize = sizeof(surface);
        return STATUS_SUCCESS;
    }
    if (args->AllocationPrivateDriverDataSize < sizeof(surface)) return STATUS_BUFFER_TOO_SMALL;
    switch (args->StandardAllocationType) {
    case D3DKMDT_STANDARDALLOCATION_SHAREDPRIMARYSURFACE: {
        const D3DKMDT_SHAREDPRIMARYSURFACEDATA *primary = args->pCreateSharedPrimarySurfaceData;
        if (primary->VidPnSourceId) return STATUS_INVALID_PARAMETER;
        surface.width = primary->Width;
        surface.height = primary->Height;
        surface.format = primary->Format;
        surface.refresh = primary->RefreshRate;
        break;
    }
    case D3DKMDT_STANDARDALLOCATION_SHADOWSURFACE: {
        D3DKMDT_SHADOWSURFACEDATA *shadow = args->pCreateShadowSurfaceData;
        surface.width = shadow->Width;
        surface.height = shadow->Height;
        surface.format = shadow->Format;
        shadow->Pitch = dll_runos_addon_wddm_pitch(surface.width, surface.format);
        break;
    }
    case D3DKMDT_STANDARDALLOCATION_STAGINGSURFACE: {
        D3DKMDT_STAGINGSURFACEDATA *staging = args->pCreateStagingSurfaceData;
        surface.width = staging->Width;
        surface.height = staging->Height;
        surface.format = D3DDDIFMT_X8R8G8B8;
        staging->Pitch = surface.width * 4u;
        break;
    }
    default:
        return STATUS_NOT_SUPPORTED;
    }
    RtlCopyMemory(args->pAllocationPrivateDriverData, &surface, sizeof(surface));
    return STATUS_SUCCESS;
}

static NTSTATUS dll_runos_addon_wddm_allocate(HANDLE context, DXGKARG_CREATEALLOCATION *args)
{
    const dll_runos_addon_wddm_adapter *adapter = context;
    DXGK_ALLOCATIONINFO *info = args->pAllocationInfo;
    dll_runos_addon_wddm_surface data, *surface;
    UINT bytes;
    if (args->NumAllocations != 1 || info->PrivateDriverDataSize != sizeof(data))
        return STATUS_NOT_SUPPORTED;
    RtlCopyMemory(&data, info->pPrivateDriverData, sizeof(data));
    if (data.format == D3DDDIFMT_R5G6B5) {
        if (adapter->draw_revision < DLL_RUNOS_BOARD_RGB565_REVISION || data.shared)
            return STATUS_NOT_SUPPORTED;
    } else if (!dll_runos_addon_wddm_texture_format(data.format) &&
        (!dll_runos_addon_wddm_depth_format(data.format) || data.shared)) return STATUS_NOT_SUPPORTED;
    if (dll_runos_addon_wddm_compressed(data.format) && (data.shared ||
        adapter->draw_revision < DLL_RUNOS_BOARD_BC_REVISION ||
        !dll_runos_addon_wddm_aligned(data.width | data.height, data.format))) return STATUS_NOT_SUPPORTED;
    if (data.format == D3DDDIFMT_V16U16 && adapter->draw_revision < DLL_RUNOS_BOARD_RG16_REVISION)
        return STATUS_NOT_SUPPORTED;
    if ((dll_runos_addon_wddm_signed_format(data.format) ||
        data.format == D3DDDIFMT_DXT2 || data.format == D3DDDIFMT_DXT4) &&
        (data.shared || adapter->draw_revision < DLL_RUNOS_BOARD_FORMAT_REVISION)) return STATUS_NOT_SUPPORTED;
    if (data.format == D3DDDIFMT_L8 && (data.shared || adapter->draw_revision < DLL_RUNOS_BOARD_LUMA_REVISION))
        return STATUS_NOT_SUPPORTED;
    if (data.format == D3DDDIFMT_D24S8 && adapter->draw_revision < DLL_RUNOS_BOARD_STENCIL_REVISION)
        return STATUS_NOT_SUPPORTED;
    if (!data.width || !data.height || data.width > adapter->capacity / 4u / data.height)
        return STATUS_INVALID_PARAMETER;
    if (data.extra_levels || data.cube || data.volume_depth) {
        UINT revision = data.volume_depth ? DLL_RUNOS_BOARD_VOLUME_REVISION :
            data.cube ? DLL_RUNOS_BOARD_CUBE_REVISION : DLL_RUNOS_BOARD_MIP_REVISION;
        if (adapter->draw_revision < revision || data.shared ||
            !dll_runos_addon_wddm_texture_format(data.format)) return STATUS_NOT_SUPPORTED;
        bytes = dll_runos_board_texture_bytes(data.width, data.height, data.volume_depth, data.cube,
            dll_runos_addon_wddm_encoding(data.format), 1u + data.extra_levels);
        if (!bytes || bytes > adapter->capacity) return STATUS_INVALID_PARAMETER;
    } else {
        bytes = dll_runos_addon_wddm_pitch(data.width, data.format) *
            dll_runos_addon_wddm_units(data.height, data.format);
    }
    surface = ExAllocatePoolWithTag(NonPagedPool, sizeof(data), 'SBVR');
    if (!surface) return STATUS_INSUFFICIENT_RESOURCES;
    *surface = data;
    info->hAllocation = surface;
    info->Size = ROUND_TO_PAGES(bytes);
    info->PitchAlignedSize = 0;
    info->Alignment = PAGE_SIZE;
    info->PreferredSegment.Value = 0;
    info->PreferredSegment.SegmentId0 = 1;
    info->SupportedReadSegmentSet = 1;
    info->SupportedWriteSegmentSet = 1;
    info->EvictionSegmentSet = 0;
    info->MaximumRenamingListLength = 0;
    /* Shared textures stay on the GPU. Readback locks a local copy. */
    info->Flags.CpuVisible = !data.shared;
    info->AllocationPriority = D3DDDI_ALLOCATIONPRIORITY_NORMAL;
    return STATUS_SUCCESS;
}

static NTSTATUS dll_runos_addon_wddm_free(HANDLE context, const DXGKARG_DESTROYALLOCATION *args)
{
    UINT i;
    UNREFERENCED_PARAMETER(context);
    for (i = 0; i < args->NumAllocations; ++i)
        ExFreePoolWithTag(args->pAllocationList[i], 'SBVR');
    return STATUS_SUCCESS;
}

static NTSTATUS dll_runos_addon_wddm_describe(HANDLE context, DXGKARG_DESCRIBEALLOCATION *args)
{
    const dll_runos_addon_wddm_surface *surface = args->hAllocation;
    UNREFERENCED_PARAMETER(context);
    args->Width = surface->width;
    args->Height = surface->height;
    args->Format = surface->format;
    args->RefreshRate = surface->refresh;
    args->MultisampleMethod.NumSamples = 1;
    args->MultisampleMethod.NumQualityLevels = 0;
    args->PrivateDriverFormatAttribute = 0;
    return STATUS_SUCCESS;
}
