/* VESA DMT active size, total samples and nominal pixel clock. */
typedef struct app_runos_addon_wddm_timing {
    ULONG width, height, columns, rows, hz;
} app_runos_addon_wddm_timing;

static const app_runos_addon_wddm_timing app_runos_addon_wddm_timings[] = {
    {640,480,800,525,25175000}, {800,600,1056,628,40000000},
    {1024,768,1344,806,65000000}, {1280,1024,1688,1066,108000000},
    {1920,1080,2200,1125,148500000}
};

static void app_runos_addon_wddm_signal(D3DKMDT_VIDEO_SIGNAL_INFO *signal,
    const app_runos_addon_wddm_timing *mode)
{
    signal->VideoStandard = D3DKMDT_VSS_OTHER;
    signal->TotalSize.cx = mode->columns;
    signal->TotalSize.cy = mode->rows;
    signal->ActiveSize.cx = mode->width;
    signal->ActiveSize.cy = mode->height;
    signal->HSyncFreq.Numerator = signal->VSyncFreq.Numerator = mode->hz;
    signal->HSyncFreq.Denominator = mode->columns;
    signal->VSyncFreq.Denominator = mode->columns * mode->rows;
    signal->PixelRate = mode->hz;
    signal->ScanLineOrdering = D3DDDI_VSSLO_PROGRESSIVE;
}

/* Enumerate both ends of a VidPN against the same snapshot. Keep the
 * active size available while Windows validates the next one. */
typedef struct app_runos_addon_wddm_modes {
    app_runos_addon_wddm_timing items[RTL_NUMBER_OF(app_runos_addon_wddm_timings) + 2];
    ULONG count, preferred, viewport, format_count, current;
} app_runos_addon_wddm_modes;

static const D3DDDIFORMAT app_runos_addon_wddm_scanout_formats[] = {
    D3DDDIFMT_A8R8G8B8, D3DDDIFMT_X8R8G8B8, D3DDDIFMT_R5G6B5
};

enum { APP_RUNOS_ADDON_WDDM_BLANK_ROWS = 45 };

static NTSTATUS app_runos_addon_wddm_scanline(HANDLE context, DXGKARG_GETSCANLINE *args)
{
    app_runos_addon_wddm_adapter *adapter = context;
    ULONG mode = adapter->mode, width = mode & 4095, height = (mode >> 12) & 4095;
    ULONG rows = height + APP_RUNOS_ADDON_WDDM_BLANK_ROWS;
    ULONG remaining, line, i;
    if (args->VidPnTargetId != 1) return STATUS_INVALID_PARAMETER;
    remaining = READ_REGISTER_ULONG(adapter->control + APP_RUNOS_BOARD_FRAME_REMAINING);
    if (!height || !remaining || remaining > 65536u) return STATUS_NOT_SUPPORTED;
    for (i = 0; i < RTL_NUMBER_OF(app_runos_addon_wddm_timings); ++i) {
        const app_runos_addon_wddm_timing *timing = app_runos_addon_wddm_timings + i;
        if (timing->width == width && timing->height == height) {
            rows = timing->rows;
            break;
        }
    }
    /* The vertical interrupt marks the beginning of blanking. */
    line = ((65536u - remaining) * rows) >> 16;
    args->InVerticalBlank = line < rows - height;
    args->ScanLine = args->InVerticalBlank ? 0 : line - (rows - height);
    return STATUS_SUCCESS;
}

static ULONG app_runos_addon_wddm_offer(app_runos_addon_wddm_modes *list, ULONG w, ULONG h)
{
    ULONG i;
    app_runos_addon_wddm_timing *item;
    for (i = 0; i < list->count; ++i)
        if (list->items[i].width == w && list->items[i].height == h) return i;
    item = &list->items[list->count++];
    item->width = w;
    item->height = h;
    /* Virtual 60 Hz signal, using the blanking interval of 1080p. */
    item->columns = w + 280;
    item->rows = h + APP_RUNOS_ADDON_WDDM_BLANK_ROWS;
    item->hz = item->columns * item->rows * 60;
    return i;
}

static void app_runos_addon_wddm_snapshot(app_runos_addon_wddm_adapter *adapter,
    app_runos_addon_wddm_modes *list)
{
    ULONG hint = READ_PORT_ULONG(adapter->ports + 3);
    ULONG width = hint & 0xffff, height = (hint >> 16) & 0x3fff;
    ULONG current = adapter->mode, i;
    list->current = (current & 4095) | (((current >> 12) & 4095) << 16);
    list->viewport = (hint & 0x80000000u) ? hint & 0x3fffffffu : 0;
    list->count = RTL_NUMBER_OF(app_runos_addon_wddm_timings);
    list->format_count = RTL_NUMBER_OF(app_runos_addon_wddm_scanout_formats);
    if (adapter->draw_revision < APP_RUNOS_BOARD_RGB565_REVISION) --list->format_count;
    list->preferred = 0;
    RtlCopyMemory(list->items, app_runos_addon_wddm_timings, sizeof(app_runos_addon_wddm_timings));
    if (current) app_runos_addon_wddm_offer(list, current & 4095, (current >> 12) & 4095);
    if (hint & 0x80000000u) {
        /* Keep the reverse transition in the VidPN after a commit makes
         * the current size equal to the requested size. */
        ULONG first = adapter->monitor_current, second = adapter->monitor_target;
        ULONG other = list->viewport == second ? first : list->viewport == first ? second : 0;
        if (other && (!current || list->current == list->viewport))
            app_runos_addon_wddm_offer(list, max(other & 65535u, 640u), max(other >> 16, 480u));
        list->preferred = app_runos_addon_wddm_offer(list, max(width, 640u), max(height, 480u));
    } else {
        if (!hint) {
            width = 1024;
            height = 768;
        }
        for (i = 0; i < RTL_NUMBER_OF(app_runos_addon_wddm_timings); ++i)
            if (app_runos_addon_wddm_timings[i].width <= width && app_runos_addon_wddm_timings[i].height <= height) list->preferred = i;
    }
}

static BOOLEAN app_runos_addon_wddm_reuse_monitor(app_runos_addon_wddm_adapter *adapter)
{
    ULONG hint = READ_PORT_ULONG(adapter->ports + 3);
    ULONG size = hint & 0x3fffffffu;
    if ((hint & 0x80000000u) && size &&
        (size == adapter->monitor_current || size == adapter->monitor_target))
        return app_runos_addon_winnt_notify(size) != 0;
    adapter->monitor_current = adapter->monitor_target = 0;
    return FALSE;
}

static NTSTATUS app_runos_addon_wddm_monitor(HANDLE context, const DXGKARG_RECOMMENDMONITORMODES *args)
{
    app_runos_addon_wddm_adapter *adapter = context;
    const DXGK_MONITORSOURCEMODESET_INTERFACE *api = args->pMonitorSourceModeSetInterface;
    D3DKMDT_HMONITORSOURCEMODESET set = args->hMonitorSourceModeSet;
    ULONG i;
    app_runos_addon_wddm_modes table;
    const app_runos_addon_wddm_modes *list = &table;
    adapter->monitor_current = adapter->monitor_target = 0;
    app_runos_addon_wddm_snapshot(adapter, &table);
    for (i = 0; i < list->count; ++i) {
        D3DKMDT_MONITOR_SOURCE_MODE *item;
        NTSTATUS status = api->pfnCreateNewModeInfo(set, &item);
        if (!NT_SUCCESS(status)) return status;
        app_runos_addon_wddm_signal(&item->VideoSignalInfo, list->items + i);
        item->ColorBasis = D3DKMDT_CB_SRGB;
        item->ColorCoeffDynamicRanges.FirstChannel = 8;
        item->ColorCoeffDynamicRanges.SecondChannel = 8;
        item->ColorCoeffDynamicRanges.ThirdChannel = 8;
        item->ColorCoeffDynamicRanges.FourthChannel = 0;
        item->Origin = D3DKMDT_MCO_DRIVER;
        item->Preference = i == list->preferred ? D3DKMDT_MP_PREFERRED : D3DKMDT_MP_NOTPREFERRED;
        status = api->pfnAddMode(set, item);
        if (NT_SUCCESS(status)) continue;
        api->pfnReleaseModeInfo(set, item);
        if (status != STATUS_GRAPHICS_MODE_ALREADY_IN_MODESET) return status;
    }
    /* Publish only a size accepted by this monitor enumeration. */
    adapter->monitor_current = table.current;
    adapter->monitor_target = table.viewport;
    app_runos_addon_winnt_notify(table.viewport);
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_supported(HANDLE context, DXGKARG_ISSUPPORTEDVIDPN *args)
{
    app_runos_addon_wddm_adapter *adapter = context;
    const DXGK_VIDPN_INTERFACE *api;
    const DXGK_VIDPNTOPOLOGY_INTERFACE *paths;
    D3DKMDT_HVIDPNTOPOLOGY topology;
    const D3DKMDT_VIDPN_PRESENT_PATH *path;
    SIZE_T count;
    NTSTATUS status;
    args->IsVidPnSupported = !args->hDesiredVidPn;
    if (args->IsVidPnSupported) return STATUS_SUCCESS;
    status = adapter->kernel.DxgkCbQueryVidPnInterface(args->hDesiredVidPn, DXGK_VIDPN_INTERFACE_VERSION_V1, &api);
    if (!NT_SUCCESS(status)) return status;
    status = api->pfnGetTopology(args->hDesiredVidPn, &topology, &paths);
    if (!NT_SUCCESS(status)) return status;
    status = paths->pfnGetNumPaths(topology, &count);
    if (!NT_SUCCESS(status)) return status;
    if (count != 1) {
        args->IsVidPnSupported = count == 0;
        return STATUS_SUCCESS;
    }
    status = paths->pfnAcquireFirstPathInfo(topology, &path);
    if (!NT_SUCCESS(status)) return status;
    args->IsVidPnSupported = path->VidPnSourceId == 0 && path->VidPnTargetId == 1;
    return paths->pfnReleasePathInfo(topology, path);
}

static NTSTATUS app_runos_addon_wddm_source_set(const DXGK_VIDPN_INTERFACE *api,
    D3DKMDT_HVIDPN plan, const D3DKMDT_2DREGION *limit, const app_runos_addon_wddm_modes *list)
{
    D3DKMDT_HVIDPNSOURCEMODESET set;
    const DXGK_VIDPNSOURCEMODESET_INTERFACE *ops;
    ULONG i;
    NTSTATUS status = api->pfnCreateNewSourceModeSet(plan, 0, &set, &ops);
    if (!NT_SUCCESS(status)) return status;
    for (i = 0; i < list->count * list->format_count; ++i) {
        const app_runos_addon_wddm_timing *mode = &list->items[i / list->format_count];
        D3DDDIFORMAT format = app_runos_addon_wddm_scanout_formats[i % list->format_count];
        D3DKMDT_VIDPN_SOURCE_MODE *item;
        if (limit && (limit->cx != mode->width || limit->cy != mode->height)) continue;
        status = ops->pfnCreateNewModeInfo(set, &item);
        if (!NT_SUCCESS(status)) break;
        item->Type = D3DKMDT_RMT_GRAPHICS;
        item->Format.Graphics.PrimSurfSize.cx = mode->width;
        item->Format.Graphics.PrimSurfSize.cy = mode->height;
        item->Format.Graphics.VisibleRegionSize = item->Format.Graphics.PrimSurfSize;
        item->Format.Graphics.Stride = app_runos_addon_wddm_pitch(mode->width, format);
        item->Format.Graphics.PixelFormat = format;
        item->Format.Graphics.ColorBasis = D3DKMDT_CB_SRGB;
        item->Format.Graphics.PixelValueAccessMode = D3DKMDT_PVAM_DIRECT;
        status = ops->pfnAddMode(set, item);
        if (!NT_SUCCESS(status)) {
            ops->pfnReleaseModeInfo(set, item);
            break;
        }
    }
    if (NT_SUCCESS(status)) status = api->pfnAssignSourceModeSet(plan, 0, set);
    if (!NT_SUCCESS(status)) api->pfnReleaseSourceModeSet(plan, set);
    return status;
}

static NTSTATUS app_runos_addon_wddm_pinned_source(const DXGK_VIDPN_INTERFACE *api,
    D3DKMDT_HVIDPN plan, D3DKMDT_GRAPHICS_RENDERING_FORMAT *source)
{
    D3DKMDT_HVIDPNSOURCEMODESET set;
    const DXGK_VIDPNSOURCEMODESET_INTERFACE *ops;
    const D3DKMDT_VIDPN_SOURCE_MODE *item = NULL;
    NTSTATUS status = api->pfnAcquireSourceModeSet(plan, 0, &set, &ops);
    if (!NT_SUCCESS(status)) return status;
    status = ops->pfnAcquirePinnedModeInfo(set, &item);
    if (NT_SUCCESS(status) && item) {
        *source = item->Format.Graphics;
        ops->pfnReleaseModeInfo(set, item);
    }
    api->pfnReleaseSourceModeSet(plan, set);
    return status;
}

static NTSTATUS app_runos_addon_wddm_target_set(const DXGK_VIDPN_INTERFACE *api,
    D3DKMDT_HVIDPN plan, const D3DKMDT_2DREGION *limit, const app_runos_addon_wddm_modes *list)
{
    D3DKMDT_HVIDPNTARGETMODESET set;
    const DXGK_VIDPNTARGETMODESET_INTERFACE *ops;
    ULONG i;
    NTSTATUS status = api->pfnCreateNewTargetModeSet(plan, 1, &set, &ops);
    if (!NT_SUCCESS(status)) return status;
    for (i = 0; i < list->count; ++i) {
        D3DKMDT_VIDPN_TARGET_MODE *item;
        if (limit && (limit->cx != list->items[i].width || limit->cy != list->items[i].height)) continue;
        status = ops->pfnCreateNewModeInfo(set, &item);
        if (!NT_SUCCESS(status)) break;
        app_runos_addon_wddm_signal(&item->VideoSignalInfo, list->items + i);
        item->Preference = i == list->preferred ? D3DKMDT_MP_PREFERRED : D3DKMDT_MP_NOTPREFERRED;
        status = ops->pfnAddMode(set, item);
        if (!NT_SUCCESS(status)) {
            ops->pfnReleaseModeInfo(set, item);
            break;
        }
    }
    if (NT_SUCCESS(status)) status = api->pfnAssignTargetModeSet(plan, 1, set);
    if (!NT_SUCCESS(status)) api->pfnReleaseTargetModeSet(plan, set);
    return status;
}

static NTSTATUS app_runos_addon_wddm_pinned_target(const DXGK_VIDPN_INTERFACE *api,
    D3DKMDT_HVIDPN plan, D3DKMDT_2DREGION *size)
{
    D3DKMDT_HVIDPNTARGETMODESET set;
    const DXGK_VIDPNTARGETMODESET_INTERFACE *ops;
    const D3DKMDT_VIDPN_TARGET_MODE *item = NULL;
    NTSTATUS status = api->pfnAcquireTargetModeSet(plan, 1, &set, &ops);
    if (!NT_SUCCESS(status)) return status;
    status = ops->pfnAcquirePinnedModeInfo(set, &item);
    if (NT_SUCCESS(status) && item) {
        *size = item->VideoSignalInfo.ActiveSize;
        ops->pfnReleaseModeInfo(set, item);
    }
    api->pfnReleaseTargetModeSet(plan, set);
    return status;
}

static NTSTATUS app_runos_addon_wddm_path(const DXGK_VIDPN_INTERFACE *api,
    D3DKMDT_HVIDPN plan, D3DKMDT_ENUMCOFUNCMODALITY_PIVOT_TYPE pivot)
{
    const DXGK_VIDPNTOPOLOGY_INTERFACE *paths;
    D3DKMDT_HVIDPNTOPOLOGY topology;
    const D3DKMDT_VIDPN_PRESENT_PATH *current;
    D3DKMDT_VIDPN_PRESENT_PATH path;
    D3DKMDT_VIDPN_PRESENT_PATH_TRANSFORMATION *transform = &path.ContentTransformation;
    BOOLEAN changed = FALSE;
    NTSTATUS status = api->pfnGetTopology(plan, &topology, &paths);
    if (!NT_SUCCESS(status)) return status;
    status = paths->pfnAcquireFirstPathInfo(topology, &current);
    if (status == STATUS_GRAPHICS_DATASET_IS_EMPTY) return STATUS_SUCCESS;
    if (!NT_SUCCESS(status)) return status;
    path = *current;
    status = paths->pfnReleasePathInfo(topology, current);
    if (!NT_SUCCESS(status)) return status;

    /* The scanout has neither a scaler nor a rotator. Do not change
     * the pivot that Windows is using to constrain this enumeration. */
    if (pivot != D3DKMDT_EPT_SCALING && transform->Scaling == D3DKMDT_VPPS_UNPINNED) {
        RtlZeroMemory(&transform->ScalingSupport, sizeof(transform->ScalingSupport));
        transform->ScalingSupport.Identity = 1;
        changed = TRUE;
    }
    if (pivot != D3DKMDT_EPT_ROTATION && transform->Rotation == D3DKMDT_VPPR_UNPINNED) {
        RtlZeroMemory(&transform->RotationSupport, sizeof(transform->RotationSupport));
        transform->RotationSupport.Identity = 1;
        changed = TRUE;
    }
    return changed ? paths->pfnUpdatePathSupportInfo(topology, &path) : STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_check_gamma(const D3DKMDT_GAMMA_RAMP *ramp)
{
    switch (ramp->Type) {
    case D3DDDI_GAMMARAMP_UNINITIALIZED:
        return STATUS_SUCCESS;
    case D3DDDI_GAMMARAMP_DEFAULT:
        if (ramp->DataSize || ramp->Data.pRaw) return STATUS_GRAPHICS_INVALID_GAMMA_RAMP;
        return STATUS_SUCCESS;
    case D3DDDI_GAMMARAMP_RGB256x3x16:
        if (ramp->DataSize != sizeof(*ramp->Data.pRgb256x3x16) || !ramp->Data.pRgb256x3x16)
            return STATUS_GRAPHICS_INVALID_GAMMA_RAMP;
        return STATUS_SUCCESS;
    default:
        return STATUS_GRAPHICS_GAMMA_RAMP_NOT_SUPPORTED;
    }
}

/* Only publish complete tables. The path owns the input until release. */
static void app_runos_addon_wddm_gamma(app_runos_addon_wddm_adapter *adapter,
    const D3DKMDT_GAMMA_RAMP *ramp)
{
    const D3DDDI_GAMMA_RAMP_RGB256x3x16 *rgb;
    ULONG i;
    C_ASSERT(RTL_NUMBER_OF(rgb->Red) == APP_RUNOS_BOARD_GAMMA_ENTRIES);
    if (ramp->Type == D3DDDI_GAMMARAMP_UNINITIALIZED) return;
    if (ramp->Type == D3DDDI_GAMMARAMP_DEFAULT) {
        WRITE_REGISTER_ULONG(adapter->control + APP_RUNOS_BOARD_GAMMA_ENABLE, 0);
        return;
    }
    rgb = ramp->Data.pRgb256x3x16;
    for (i = 0; i < APP_RUNOS_BOARD_GAMMA_ENTRIES; ++i) {
        ULONG color = ((rgb->Red[i] & 0xff00u) << 8) | (rgb->Green[i] & 0xff00u) | (rgb->Blue[i] >> 8);
        WRITE_REGISTER_ULONG(adapter->control + APP_RUNOS_BOARD_GAMMA_TABLE + i, color);
    }
    WRITE_REGISTER_ULONG(adapter->control + APP_RUNOS_BOARD_GAMMA_ENABLE, 1);
}

static NTSTATUS app_runos_addon_wddm_update(HANDLE context,
    const DXGKARG_UPDATEACTIVEVIDPNPRESENTPATH *args)
{
    const D3DKMDT_VIDPN_PRESENT_PATH *path = &args->VidPnPresentPathInfo;
    app_runos_addon_wddm_adapter *adapter = context;
    NTSTATUS status;
    if (path->VidPnSourceId || path->VidPnTargetId != 1 ||
        path->ContentTransformation.Scaling != D3DKMDT_VPPS_IDENTITY ||
        path->ContentTransformation.Rotation != D3DKMDT_VPPR_IDENTITY)
        return STATUS_GRAPHICS_INVALID_VIDPN;
    if (adapter->draw_revision < APP_RUNOS_BOARD_GAMMA_REVISION) return STATUS_SUCCESS;
    status = app_runos_addon_wddm_check_gamma(&path->GammaRamp);
    if (NT_SUCCESS(status)) app_runos_addon_wddm_gamma(adapter, &path->GammaRamp);
    return status;
}

#if DXGKDDI_INTERFACE_VERSION >= DXGKDDI_INTERFACE_VERSION_WIN7
/* CCD must choose a native target. There is no hardware scaling,
 * rotation, cloning or format conversion on this one scanout. */
static NTSTATUS app_runos_addon_wddm_capability(HANDLE context,
    DXGKARG_QUERYVIDPNHWCAPABILITY *args)
{
    UNREFERENCED_PARAMETER(context);
    if (args->SourceId || args->TargetId != 1) return STATUS_GRAPHICS_INVALID_VIDPN;
    RtlZeroMemory(&args->VidPnHWCaps, sizeof(args->VidPnHWCaps));
    return STATUS_SUCCESS;
}
#endif

static NTSTATUS app_runos_addon_wddm_enum(HANDLE context, const DXGKARG_ENUMVIDPNCOFUNCMODALITY *args)
{
    app_runos_addon_wddm_adapter *adapter = context;
    D3DKMDT_HVIDPN plan = args->hConstrainingVidPn;
    app_runos_addon_wddm_modes table;
    const DXGK_VIDPN_INTERFACE *api;
    D3DKMDT_GRAPHICS_RENDERING_FORMAT source = {0};
    D3DKMDT_2DREGION target = {0};
    NTSTATUS status = adapter->kernel.DxgkCbQueryVidPnInterface(plan, DXGK_VIDPN_INTERFACE_VERSION_V1, &api);
    if (!NT_SUCCESS(status)) return status;
    status = app_runos_addon_wddm_pinned_source(api, plan, &source);
    if (!NT_SUCCESS(status)) return status;
    status = app_runos_addon_wddm_pinned_target(api, plan, &target);
    if (!NT_SUCCESS(status)) return status;
    app_runos_addon_wddm_snapshot(adapter, &table);
    if (!source.VisibleRegionSize.cx && args->EnumPivotType != D3DKMDT_EPT_VIDPNSOURCE) {
        status = app_runos_addon_wddm_source_set(api, plan, target.cx ? &target : NULL, &table);
        if (!NT_SUCCESS(status)) return status;
    }
    if (!target.cx && args->EnumPivotType != D3DKMDT_EPT_VIDPNTARGET) {
        status = app_runos_addon_wddm_target_set(api, plan,
            source.VisibleRegionSize.cx ? &source.VisibleRegionSize : NULL, &table);
        if (!NT_SUCCESS(status)) return status;
    }
    return app_runos_addon_wddm_path(api, plan, args->EnumPivotType);
}

/* Port pitch and origin are in pixels. VidPN stride and queued flips use bytes. */
static ULONG app_runos_addon_wddm_row_pixels(ULONG mode)
{
    ULONG width = mode & 4095;
    if ((mode >> 24) == 16) return app_runos_addon_wddm_pitch(width, D3DDDIFMT_R5G6B5) / 2;
    return width;
}

static void app_runos_addon_wddm_program(app_runos_addon_wddm_adapter *adapter, ULONG mode, ULONG origin)
{
    ULONG pitch = app_runos_addon_wddm_row_pixels(mode);
    WRITE_PORT_ULONG(adapter->ports, mode);
    if (pitch != (mode & 4095)) WRITE_PORT_ULONG(adapter->ports + 1, pitch);
    if (mode && origin) WRITE_PORT_ULONG(adapter->ports + 2, origin);
}

static NTSTATUS app_runos_addon_wddm_set_mode(app_runos_addon_wddm_adapter *adapter, ULONG mode)
{
    app_runos_addon_wddm_program(adapter, mode, 0);
    if (READ_PORT_ULONG(adapter->ports) != mode) return STATUS_GRAPHICS_INVALID_VIDPN;
    adapter->mode = mode;
    adapter->origin = 0;
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_commit_path(app_runos_addon_wddm_adapter *adapter,
    const DXGK_VIDPN_INTERFACE *api, D3DKMDT_HVIDPN plan, ULONG mode)
{
    const DXGK_VIDPNTOPOLOGY_INTERFACE *paths;
    D3DKMDT_HVIDPNTOPOLOGY topology;
    const D3DKMDT_VIDPN_PRESENT_PATH *path;
    NTSTATUS status, released;
    if (adapter->draw_revision < APP_RUNOS_BOARD_GAMMA_REVISION)
        return app_runos_addon_wddm_set_mode(adapter, mode);
    status = api->pfnGetTopology(plan, &topology, &paths);
    if (!NT_SUCCESS(status)) return status;
    status = paths->pfnAcquirePathInfo(topology, 0, 1, &path);
    if (!NT_SUCCESS(status)) return status;
    status = app_runos_addon_wddm_check_gamma(&path->GammaRamp);
    if (NT_SUCCESS(status)) status = app_runos_addon_wddm_set_mode(adapter, mode);
    if (NT_SUCCESS(status)) app_runos_addon_wddm_gamma(adapter, &path->GammaRamp);
    released = paths->pfnReleasePathInfo(topology, path);
    return NT_SUCCESS(status) ? released : status;
}

static ULONG app_runos_addon_wddm_scanout_mode(const D3DKMDT_GRAPHICS_RENDERING_FORMAT *source)
{
    ULONG depth = 8u * app_runos_addon_wddm_block_bytes(source->PixelFormat);
    return (depth << 24) | (source->VisibleRegionSize.cy << 12) | source->VisibleRegionSize.cx;
}

static NTSTATUS app_runos_addon_wddm_commit(HANDLE context, const DXGKARG_COMMITVIDPN *args)
{
    app_runos_addon_wddm_adapter *adapter = context;
    const DXGK_VIDPN_INTERFACE *api;
    D3DKMDT_GRAPHICS_RENDERING_FORMAT source = {0};
    D3DKMDT_2DREGION target = {0};
    NTSTATUS status;
    ULONG mode;
    if (args->Flags.PathPoweredOff) {
        WRITE_PORT_ULONG(adapter->ports, 0);
        return STATUS_SUCCESS;
    }
    status = adapter->kernel.DxgkCbQueryVidPnInterface(args->hFunctionalVidPn, DXGK_VIDPN_INTERFACE_VERSION_V1, &api);
    if (!NT_SUCCESS(status)) return status;
    status = app_runos_addon_wddm_pinned_source(api, args->hFunctionalVidPn, &source);
    if (!NT_SUCCESS(status)) return status;
    if (!source.VisibleRegionSize.cx) {
        adapter->mode = 0;
        WRITE_PORT_ULONG(adapter->ports, 0);
        return STATUS_SUCCESS;
    }
    status = app_runos_addon_wddm_pinned_target(api, args->hFunctionalVidPn, &target);
    if (!NT_SUCCESS(status)) return status;
    if (source.VisibleRegionSize.cx != target.cx || source.VisibleRegionSize.cy != target.cy)
        return STATUS_GRAPHICS_INVALID_VIDPN;
    mode = app_runos_addon_wddm_scanout_mode(&source);
    return app_runos_addon_wddm_commit_path(adapter, api, args->hFunctionalVidPn, mode);
}

static NTSTATUS app_runos_addon_wddm_address(HANDLE context, const DXGKARG_SETVIDPNSOURCEADDRESS *args)
{
    app_runos_addon_wddm_adapter *adapter = context;
    ULONG mode = adapter->mode;
    ULONG shift = (mode >> 24) == 16 ? 1u : 2u;
    ULONG origin, capacity = adapter->capacity >> shift;
    ULONG pixels = app_runos_addon_wddm_row_pixels(mode) * ((mode >> 12) & 4095);
    if (args->VidPnSourceId || args->PrimarySegment != 1 ||
        args->PrimaryAddress.HighPart || (args->PrimaryAddress.LowPart & 3)) return STATUS_INVALID_PARAMETER;
    origin = args->PrimaryAddress.LowPart >> shift;
    if (origin >= capacity || pixels > capacity - origin)
        return STATUS_INVALID_PARAMETER;
    /* A hidden source has no hardware mode. Publish its new page
     * together with the mode when visibility returns. */
    if (READ_PORT_ULONG(adapter->ports)) {
        if (args->Flags.FlipOnNextVSync) {
            WRITE_REGISTER_ULONG(adapter->control + APP_RUNOS_BOARD_NEXT_SCANOUT, args->PrimaryAddress.LowPart);
        } else {
            WRITE_PORT_ULONG(adapter->ports + 2, origin);
            if (READ_PORT_ULONG(adapter->ports + 2) != origin) return STATUS_INVALID_PARAMETER;
        }
    }
    adapter->origin = origin;
    return STATUS_SUCCESS;
}

static NTSTATUS app_runos_addon_wddm_visibility(HANDLE context, const DXGKARG_SETVIDPNSOURCEVISIBILITY *args)
{
    app_runos_addon_wddm_adapter *adapter = context;
    if (args->VidPnSourceId != 0 && args->VidPnSourceId != D3DDDI_ID_ALL) return STATUS_INVALID_PARAMETER;
    /* Reprogramming an already visible mode cancels the pending vblank
     * flip. The saved origin can already name that future page. */
    if (args->Visible && READ_PORT_ULONG(adapter->ports) == adapter->mode) return STATUS_SUCCESS;
    app_runos_addon_wddm_program(adapter, args->Visible ? adapter->mode : 0, adapter->origin);
    return STATUS_SUCCESS;
}

/* No separate cursor plane or palette on the true-color scanout.
 * Windows draws the pointer. Hiding a hardware pointer needs no write. */
static NTSTATUS app_runos_addon_wddm_position(HANDLE context, const DXGKARG_SETPOINTERPOSITION *args)
{
    const app_runos_addon_wddm_adapter *adapter = context;
    if (args->VidPnSourceId) return STATUS_INVALID_PARAMETER;
    return adapter->mode && args->Flags.Visible ? STATUS_NOT_SUPPORTED : STATUS_SUCCESS;
}
